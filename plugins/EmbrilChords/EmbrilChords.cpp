// Embril Chords — chord-generating instrument plugin (DSP side).
#include "DistrhoPlugin.hpp"
#include "Params.hpp"
#include "Synth.hpp"

START_NAMESPACE_DISTRHO

using namespace ec;

static constexpr int kMaxInst = 16;
static constexpr int kMaxEvents = 1024;

struct ChordInst {
    bool active = false, sustained = false;
    int trigger = -1, id = 0;
    int notes[24]; int n = 0;
    int bass = -1;
    float vel = 1;
    // arp
    int seq[48]; int seqN = 0; int pos = 0; int dir = 1;
    uint64_t on[2] = {0, 0};      // chord notes currently sounding (for MIDI out / release)
    void setOn(int nn, bool b) { if (nn < 0 || nn > 127) return; uint64_t m = 1ull << (nn & 63); if (b) on[nn >> 6] |= m; else on[nn >> 6] &= ~m; }
    bool isOn(int nn) const { return (on[nn >> 6] >> (nn & 63)) & 1ull; }
};

enum EvType : uint8_t { EvOn, EvOff, EvArp };
struct Ev { double t; int note; float vel; int inst; uint8_t type; };

class EmbrilChords : public Plugin
{
public:
    EmbrilChords() : Plugin(kParamCount, 0, 0)
    {
        for (uint32_t i = 0; i < kParamCount; ++i) fP[i] = kParams[i].def;
        syncSynth();
        fSynth.setSampleRate((float)getSampleRate());
        fRng.s = 0x9e3779b9u;
    }

protected:
    const char* getLabel() const override { return "EmbrilChords"; }
    const char* getDescription() const override { return "Chord-generating synth: one key plays a whole chord, with tons of chord types, scales, voicings, strum, arp and harp modes."; }
    const char* getMaker() const override { return "Embril"; }
    const char* getHomePage() const override { return "https://embril.co"; }
    const char* getLicense() const override { return "Proprietary"; }
    uint32_t getVersion() const override { return d_version(1, 0, 0); }
    int64_t getUniqueId() const override { return d_cconst('E', 'm', 'C', 'h'); }

    void initParameter(uint32_t index, Parameter& param) override
    {
        const ParamSpec& s = kParams[index];
        param.name = s.name; param.symbol = s.symbol; param.unit = s.unit;
        param.ranges.min = s.min; param.ranges.max = s.max; param.ranges.def = s.def;
        param.hints = (s.flags & F_OUT) ? kParameterIsOutput : kParameterIsAutomatable;
        if (s.flags & F_INT) param.hints |= kParameterIsInteger;
        if (s.flags & F_BOOL) param.hints |= kParameterIsBoolean | kParameterIsInteger;
        if (s.flags & F_LOG) param.hints |= kParameterIsLogarithmic;
        if (s.flags & F_OUT) param.hints |= kParameterIsHidden;

        const char* const* labels = s.labels; int n = s.nLabels;
        // big lists get their names from the theory tables
        if (index == pScale || index == pChordType || index == pChordSize) {
            n = index == pScale ? kNumScales : index == pChordType ? kNumChords : kNumSizes;
            ParameterEnumerationValue* vals = new ParameterEnumerationValue[n];
            for (int i = 0; i < n; ++i) {
                vals[i].value = i;
                vals[i].label = index == pScale ? kScales[i].name : index == pChordType ? kChords[i].label : kSizes[i].name;
            }
            param.enumValues.count = (uint8_t)n; param.enumValues.restrictedMode = true; param.enumValues.values = vals;
            return;
        }
        if (labels && n > 0) {
            ParameterEnumerationValue* vals = new ParameterEnumerationValue[n];
            for (int i = 0; i < n; ++i) { vals[i].value = (float)(s.min + i); vals[i].label = labels[i]; }
            param.enumValues.count = (uint8_t)n; param.enumValues.restrictedMode = true; param.enumValues.values = vals;
        }
    }

    float getParameterValue(uint32_t index) const override { return fP[index]; }

    void setParameterValue(uint32_t index, float value) override
    {
        if (index >= kParamCount || (kParams[index].flags & F_OUT)) return;
        fP[index] = value;
        if (index == pChordType || index == pChordSize || index == pMode) fTypeOverride = -1;
        if (index == pHold && value < 0.5f) fPendingRelease = true;
        syncSynth();
    }

    void sampleRateChanged(double newSampleRate) override { fSynth.setSampleRate((float)newSampleRate); }

    void activate() override
    {
        fSynth.reset();
        for (auto& c : fInst) c = ChordInst();
        fNumEv = 0; fClock = 0; fPrevN = 0; fSustain = false;
    }

    void run(const float**, float** outputs, uint32_t frames, const MidiEvent* midi, uint32_t midiCount) override
    {
        const TimePosition& tp = getTimePosition();
        if (tp.bbt.valid && tp.bbt.beatsPerMinute > 20) fSynth.bpm = tp.bbt.beatsPerMinute;
        fSynth.prepareBlock();

        float* L = outputs[0]; float* R = outputs[1];
        uint32_t mi = 0;
        if (fPendingRelease) { fPendingRelease = false; fFrame = 0; releaseAll(0); }
        for (uint32_t i = 0; i < frames; ++i) {
            fFrame = i;
            while (mi < midiCount && midi[mi].frame <= i) handleMidi(midi[mi++]);
            if (fNumEv && fClock >= fNextEv) runEvents();
            fSynth.render(L[i], R[i]);
            fClock += 1.0;
        }
        while (mi < midiCount) { fFrame = frames - 1; handleMidi(midi[mi++]); }
        publishDisplay();
    }

private:
    float fP[kParamCount];
    Synth fSynth;
    Rng fRng;
    ChordInst fInst[kMaxInst];
    Ev fEv[kMaxEvents]; int fNumEv = 0; double fNextEv = 0;
    double fClock = 0; uint32_t fFrame = 0;
    int fNextId = 1;
    int fPrev[24]; int fPrevN = 0;
    int fTypeOverride = -1;
    bool fSustain = false;
    bool fPendingRelease = false;
    bool fAltStrum = false;
    int fDispRoot = -1, fDispType = -1, fDispBass = -1, fDispInst = -1; int fDispNotes[24]; int fDispN = 0;

    int pi(Param p) const { return (int)std::lround(fP[p]); }

    void syncSynth()
    {
        SynthParams& s = fSynth.p;
        s.engine = pi(pEngine); s.wave1 = pi(pWave1); s.wave2 = pi(pWave2); s.osc2Semi = pi(pOsc2Semi);
        s.detune = fP[pDetune]; s.oscMix = fP[pOscMix] / 100.f; s.sub = fP[pSub] / 100.f; s.noise = fP[pNoise] / 100.f;
        s.cutoff = fP[pCutoff]; s.reso = fP[pReso] / 100.f; s.envAmt = fP[pEnvAmt] / 100.f; s.keyTrack = fP[pKeyTrack] / 100.f;
        s.att = fP[pAttack]; s.dec = fP[pDecay]; s.sus = fP[pSustain] / 100.f; s.rel = fP[pRelease];
        s.fatt = fP[pFAttack]; s.fdec = fP[pFDecay]; s.fsus = fP[pFSustain] / 100.f; s.frel = fP[pFRelease];
        s.fmRatio = fP[pFMRatio]; s.fmIndex = fP[pFMIndex]; s.fmDecay = fP[pFMDecay];
        s.vibrato = fP[pVibrato]; s.wobble = fP[pWobble] / 100.f; s.drive = fP[pDrive] / 100.f;
        s.bassLevel = fP[pBassLevel] / 100.f; s.bassTone = fP[pBassTone] / 100.f;
        s.chorus = fP[pChorus] / 100.f; s.delayBeats = kDelayBeats[clampi(pi(pDelayTime), 0, 5)];
        s.delayFB = fP[pDelayFB] / 100.f; s.delayMix = fP[pDelayMix] / 100.f;
        s.revSize = fP[pReverbSize] / 100.f; s.revMix = fP[pReverbMix] / 100.f; s.volume = fP[pVolume];
        fSynth.velSens = fP[pVelSens] / 100.f;
    }

    // ---------------- MIDI out helpers ----------------
    void midiOut(uint8_t status, uint8_t d1, uint8_t d2)
    {
        MidiEvent e; e.frame = fFrame; e.size = 3; e.data[0] = status; e.data[1] = d1; e.data[2] = d2; e.data[3] = 0; e.dataExt = nullptr;
        writeMidiEvent(e);
    }
    void playNote(ChordInst& c, int note, float vel)
    {
        if (note < 0 || note > 127) return;
        if (c.isOn(note)) { fSynth.noteOff(note, c.id); midiOut(0x80, (uint8_t)note, 0); }
        fSynth.noteOn(note, vel, c.id); c.setOn(note, true);
        midiOut(0x90, (uint8_t)note, (uint8_t)clampi((int)(vel * 127.f), 1, 127));
    }
    void stopNote(ChordInst& c, int note)
    {
        if (note < 0 || note > 127 || !c.isOn(note)) return;
        fSynth.noteOff(note, c.id); c.setOn(note, false);
        midiOut(0x80, (uint8_t)note, 0);
    }

    // ---------------- event queue ----------------
    void addEv(double t, uint8_t type, int note, float vel, int inst)
    {
        if (fNumEv >= kMaxEvents) return;
        fEv[fNumEv++] = {t, note, vel, inst, type};
        if (fNumEv == 1 || t < fNextEv) fNextEv = t;
    }
    void runEvents()
    {
        // fire everything due, in time order
        for (;;) {
            int best = -1;
            for (int i = 0; i < fNumEv; ++i) if (fEv[i].t <= fClock && (best < 0 || fEv[i].t < fEv[best].t)) best = i;
            if (best < 0) break;
            const Ev e = fEv[best];
            fEv[best] = fEv[--fNumEv];
            ChordInst& c = fInst[e.inst];
            if (!c.active) continue;
            if (e.type == EvOn) playNote(c, e.note, e.vel);
            else if (e.type == EvOff) stopNote(c, e.note);
            else if (e.type == EvArp) arpStep(e.inst);
        }
        fNextEv = 1e300;
        for (int i = 0; i < fNumEv; ++i) if (fEv[i].t < fNextEv) fNextEv = fEv[i].t;
    }
    void dropEvents(int inst)
    {
        for (int i = 0; i < fNumEv;) { if (fEv[i].inst == inst) fEv[i] = fEv[--fNumEv]; else ++i; }
        fNextEv = 1e300;
        for (int i = 0; i < fNumEv; ++i) if (fEv[i].t < fNextEv) fNextEv = fEv[i].t;
    }

    // ---------------- chord building ----------------
    // Returns note count; fills absolute notes, root, chord type index (or -1)
    int buildChord(int trig, int* notes, int& root, int& typeIdx, int& bassPc)
    {
        const int mode = pi(pMode), key = pi(pKey), scale = pi(pScale);
        int iv[12]; int n = 0; root = trig; typeIdx = -1;
        const int sizeIdx = fTypeOverride >= 0 && mode != 0 ? fTypeOverride : pi(pChordSize);
        const int typeIdxFree = fTypeOverride >= 0 && mode == 0 ? fTypeOverride : pi(pChordType);
        static const int whiteIdx[12] = {0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6};

        auto freeChord = [&](int r) { const ChordDef& d = kChords[clampi(typeIdxFree, 0, kNumChords - 1)]; root = r; typeIdx = clampi(typeIdxFree, 0, kNumChords - 1); n = d.n; for (int i = 0; i < n; ++i) iv[i] = d.iv[i]; };

        if (mode == 0) {
            freeChord(trig);
        } else if (mode == 1) {                       // In Key: snap to scale, diatonic chord
            const ScaleDef& s = kScales[clampi(scale, 0, kNumScales - 1)];
            const int rel = trig - key; const int oct = rel >= 0 ? rel / 12 : -((-rel + 11) / 12); const int pc = rel - oct * 12;
            int deg = 0; for (int i = 0; i < s.n; ++i) if (s.st[i] <= pc) deg = i;
            int rootOff; n = buildDiatonic(scale, deg, sizeIdx, iv, rootOff);
            root = key + oct * 12 + rootOff;
            typeIdx = matchChord(iv, n);
        } else {                                      // Degrees: white keys = I..VII
            const int pc = ((trig % 12) + 12) % 12;
            if (whiteIdx[pc] < 0) freeChord(trig);
            else {
                int rootOff; n = buildDiatonic(scale, whiteIdx[pc], sizeIdx, iv, rootOff);
                root = (trig / 12) * 12 + key + rootOff;
                if (root - trig > 6) root -= 12;
                typeIdx = matchChord(iv, n);
            }
        }
        root += pi(pOctave) * 12;
        bassPc = ((root % 12) + 12) % 12;
        for (int i = 0; i < n; ++i) notes[i] = root + iv[i];
        n = applyVoicing(notes, n, pi(pVoicing));

        if (fP[pSmooth] > 0.5f && fPrevN > 0) {
            const float pc = centerOf(fPrev, fPrevN);
            int best[24]; int bestN = n; float bestCost = 1e9f;
            for (int w = -8; w <= 8; ++w) {
                int cand[24]; for (int i = 0; i < n; ++i) cand[i] = notes[i];
                walk(cand, n, w);
                float cost = std::fabs(centerOf(cand, n) - pc) * 1.0f;
                for (int i = 0; i < n; ++i) { int dmin = 99; for (int j = 0; j < fPrevN; ++j) dmin = std::min(dmin, std::abs(cand[i] - fPrev[j])); cost += dmin * 0.35f; }
                cost += (cand[n - 1] - cand[0]) * 0.05f;
                const float c = centerOf(cand, n);
                if (c < 40 || c > 88) cost += 50;
                if (cost < bestCost) { bestCost = cost; for (int i = 0; i < n; ++i) best[i] = cand[i]; }
            }
            for (int i = 0; i < bestN; ++i) notes[i] = best[i];
        } else {
            walk(notes, n, pi(pInversion));
        }
        for (int i = 0; i < n; ++i) notes[i] = clampi(notes[i], 0, 127);
        n = dedupe(notes, n);
        fPrevN = n; for (int i = 0; i < n; ++i) fPrev[i] = notes[i];
        return n;
    }

    int bassNoteFor(int bassPc, const int* notes, int)
    {
        auto inRange = [](int pc, int lo) { int x = lo + ((pc - lo) % 12 + 12) % 12; return x; };
        switch (pi(pBassMode)) {
        case 1: return inRange(bassPc, 36);
        case 2: return inRange(bassPc, 24);
        case 3: return inRange(bassPc + 7, 36);
        case 4: return clampi(notes[0] - 12, 0, 127);
        case 5: return inRange(notes[0] % 12, 36);
        default: return -1;
        }
    }

    // ---------------- performance ----------------
    void noteOnTrigger(int trig, int velMidi)
    {
        if (fP[pTypeKeys] > 0.5f && trig < pi(pSplitNote)) {
            fTypeOverride = pi(pMode) == 0 ? kTypeKeyChords[trig % 12] : kTypeKeySizes[trig % 12];
            return;
        }
        if (fP[pHold] > 0.5f) releaseAll(0);
        for (int i = 0; i < kMaxInst; ++i) if (fInst[i].active && fInst[i].trigger == trig) releaseInst(i);

        int slot = -1;
        for (int i = 0; i < kMaxInst; ++i) if (!fInst[i].active) { slot = i; break; }
        if (slot < 0) { slot = 0; releaseInst(0); }
        ChordInst& c = fInst[slot];
        c = ChordInst(); c.active = true; c.trigger = trig; c.id = fNextId++;
        const float vs = fP[pVelSens] / 100.f;
        c.vel = (1.f - vs) * 0.8f + vs * (velMidi / 127.f);

        int root, typeIdx, bassPc;
        c.n = buildChord(trig, c.notes, root, typeIdx, bassPc);
        if (c.n <= 0) { c.active = false; return; }
        c.bass = bassNoteFor(bassPc, c.notes, c.n);

        fDispRoot = ((root % 12) + 12) % 12; fDispType = typeIdx; fDispBass = c.bass; fDispInst = slot;
        fDispN = c.n; for (int i = 0; i < c.n; ++i) fDispNotes[i] = c.notes[i];

        if (c.bass >= 0) { fSynth.bassOn(c.bass, c.vel, c.id); midiOut(0x91, (uint8_t)c.bass, (uint8_t)clampi((int)(c.vel * 127), 1, 127)); }

        const double ms = getSampleRate() / 1000.0;
        const float hum = fP[pHumanize] / 100.f;
        const float strum = fP[pStrumTime];
        auto humT = [&]() { return hum > 0 ? fRng.uni() * hum * 18.0 * ms : 0.0; };
        auto humV = [&](float v) { return std::fmin(1.f, std::fmax(0.05f, v * (1.f + (hum > 0 ? fRng.bi() * hum * 0.25f : 0.f)))); };

        int order[24]; for (int i = 0; i < c.n; ++i) order[i] = c.notes[i];
        switch (pi(pPlayMode)) {
        case 0: // Chord
            for (int i = 0; i < c.n; ++i) addEv(fClock + humT(), EvOn, order[i], humV(c.vel), slot);
            break;
        case 1: { // Strum
            int dir = pi(pStrumDir);
            if (dir == 2) { fAltStrum = !fAltStrum; dir = fAltStrum ? 0 : 1; }
            if (dir == 1) for (int i = 0; i < c.n / 2; ++i) std::swap(order[i], order[c.n - 1 - i]);
            if (dir == 3) for (int i = c.n - 1; i > 0; --i) std::swap(order[i], order[fRng.next() % (i + 1)]);
            for (int i = 0; i < c.n; ++i) addEv(fClock + i * strum * ms + humT(), EvOn, order[i], humV(c.vel * (1.f - 0.04f * i)), slot);
            break; }
        case 3: { // Harp: sweep up through the chord over 3 octaves
            int k = 0;
            for (int o = 0; o < 3 && k < 18; ++o)
                for (int i = 0; i < c.n && k < 18; ++i) {
                    const int nn = c.notes[i] + 12 * o; if (nn > 108) break;
                    addEv(fClock + k * strum * 0.6 * ms + humT(), EvOn, nn, humV(c.vel * (1.f - 0.025f * k)), slot); ++k;
                }
            break; }
        case 4: // Slop: loose, random timing and velocity
            for (int i = 0; i < c.n; ++i) addEv(fClock + fRng.uni() * strum * 1.6 * ms + humT(), EvOn, order[i], std::fmax(0.1f, c.vel * (0.7f + 0.45f * fRng.uni())), slot);
            break;
        case 2: { // Arp
            buildArpSeq(c);
            addEv(fClock, EvArp, 0, c.vel, slot);
            break; }
        }
    }

    void buildArpSeq(ChordInst& c)
    {
        int base[48]; int n = 0;
        const int octs = clampi(pi(pArpOctaves), 1, 3);
        for (int o = 0; o < octs; ++o) for (int i = 0; i < c.n && n < 48; ++i) base[n++] = c.notes[i] + 12 * o;
        sortNotes(base, n);
        int m = 0;
        switch (pi(pArpPattern)) {
        case 0: for (int i = 0; i < n; ++i) c.seq[m++] = base[i]; break;
        case 1: for (int i = n - 1; i >= 0; --i) c.seq[m++] = base[i]; break;
        case 2: for (int i = 0; i < n; ++i) c.seq[m++] = base[i]; for (int i = n - 2; i > 0 && m < 48; --i) c.seq[m++] = base[i]; break;
        case 3: for (int i = n - 1; i >= 0; --i) c.seq[m++] = base[i]; for (int i = 1; i < n - 1 && m < 48; ++i) c.seq[m++] = base[i]; break;
        case 4: for (int i = 0; i < n; ++i) c.seq[m++] = base[i]; break;   // random picks from this pool
        case 5: { int lo = 0, hi = n - 1; while (lo <= hi && m < 48) { c.seq[m++] = base[lo++]; if (lo <= hi) c.seq[m++] = base[hi--]; } break; }
        case 6: c.seq[m++] = base[0]; c.seq[m++] = -1; break;              // lowest note, then the rest as a stab
        }
        c.seqN = m; c.pos = 0;
    }

    void arpStep(int slot)
    {
        ChordInst& c = fInst[slot];
        if (!c.active || c.seqN <= 0) return;
        const double bpm = fSynth.bpm > 20 ? fSynth.bpm : 120.0;
        const double stepLen = kArpRateBeats[clampi(pi(pArpRate), 0, 5)] * 60.0 / bpm * getSampleRate();
        const double gateLen = stepLen * (fP[pGate] / 100.0);
        const float hum = fP[pHumanize] / 100.f;
        const float v = std::fmin(1.f, c.vel * (1.f + (hum > 0 ? fRng.bi() * hum * 0.3f : 0.f)) * (c.pos == 0 ? 1.0f : 0.92f));
        int note = pi(pArpPattern) == 4 ? c.seq[fRng.next() % c.seqN] : c.seq[c.pos % c.seqN];
        if (note == -1) {   // stab: all upper notes
            for (int i = 1; i < c.n; ++i) { playNote(c, c.notes[i], v * 0.85f); addEv(fClock + gateLen, EvOff, c.notes[i], 0, slot); }
        } else {
            playNote(c, note, v);
            addEv(fClock + gateLen, EvOff, note, 0, slot);
        }
        c.pos = (c.pos + 1) % c.seqN;
        addEv(fClock + stepLen, EvArp, 0, 0, slot);
    }

    void releaseInst(int i)
    {
        ChordInst& c = fInst[i];
        if (!c.active) return;
        dropEvents(i);
        for (int nn = 0; nn < 128; ++nn) if (c.isOn(nn)) stopNote(c, nn);
        fSynth.releaseOwner(c.id);
        if (c.bass >= 0) midiOut(0x81, (uint8_t)c.bass, 0);
        c.active = false;
        if (fDispInst == i) { fDispInst = -1; }
    }
    void releaseAll(int) { for (int i = 0; i < kMaxInst; ++i) releaseInst(i); }

    void noteOffTrigger(int trig)
    {
        if (fP[pTypeKeys] > 0.5f && trig < pi(pSplitNote)) return;
        if (fP[pHold] > 0.5f) return;
        for (int i = 0; i < kMaxInst; ++i)
            if (fInst[i].active && fInst[i].trigger == trig) {
                if (fSustain) fInst[i].sustained = true; else releaseInst(i);
            }
    }

    void handleMidi(const MidiEvent& ev)
    {
        if (ev.size < 1 || ev.size > 4) return;
        const uint8_t st = ev.data[0] & 0xF0;
        const uint8_t d1 = ev.size > 1 ? ev.data[1] : 0, d2 = ev.size > 2 ? ev.data[2] : 0;
        if (st == 0x90 && d2 > 0) noteOnTrigger(d1, d2);
        else if (st == 0x80 || (st == 0x90 && d2 == 0)) noteOffTrigger(d1);
        else if (st == 0xE0) { const int b = (d2 << 7 | d1) - 8192; fSynth.bend = b / 8192.f * 2.f; midiOut(0xE0, d1, d2); }
        else if (st == 0xB0) {
            if (d1 == 1) fSynth.modWheel = d2 / 127.f;
            else if (d1 == 64) {
                fSustain = d2 >= 64;
                if (!fSustain) for (int i = 0; i < kMaxInst; ++i) if (fInst[i].active && fInst[i].sustained) releaseInst(i);
            }
            else if (d1 == 123 || d1 == 120) { releaseAll(0); fSynth.allOff(); }
            midiOut(0xB0, d1, d2);
        }
    }

    void publishDisplay()
    {
        bool any = false; for (auto& c : fInst) any |= c.active;
        if (!any || fDispInst < 0) {
            fP[pOutRoot] = -1; fP[pOutType] = -1; fP[pOutBass] = -1;
            for (int k = 0; k < 8; ++k) fP[pOutMask0 + k] = 0;
            return;
        }
        int mask[8] = {0};
        for (int i = 0; i < fDispN; ++i) { const int nn = fDispNotes[i] - 24; if (nn >= 0 && nn < 96) mask[nn / 12] |= 1 << (nn % 12); }
        fP[pOutRoot] = (float)fDispRoot; fP[pOutType] = (float)fDispType; fP[pOutBass] = (float)fDispBass;
        for (int k = 0; k < 8; ++k) fP[pOutMask0 + k] = (float)mask[k];
    }

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EmbrilChords)
};

Plugin* createPlugin() { return new EmbrilChords(); }

END_NAMESPACE_DISTRHO
