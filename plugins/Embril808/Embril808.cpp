// Embril 808 Lab — 808 bass instrument (DSP side).
// Signal path per voice: body oscillator (+ pitch punch, tail bend, glide) + sub + click -> filter -> amp env
// Then (mono): split at "Keep Sub Clean" -> distort the upper band 4x oversampled -> tone -> parallel mix -> + clean sub
// Then (stereo): low cut, 3-band EQ, compressor, width on harmonics only (lows stay mono), reverb on the top, clipper.
#include "DistrhoPlugin.hpp"
#include "Params808.hpp"
#include <cmath>
#include <cstring>
#include <algorithm>

START_NAMESPACE_DISTRHO
using namespace e8;

static constexpr float kPi = 3.14159265358979f, kTwoPi = 6.28318530717959f;
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float db2lin(float d) { return std::pow(10.f, d / 20.f); }

// ------------------------------------------------------------------ small DSP blocks
struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    inline float run(float x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float)y; }
    void reset() { z1 = z2 = 0; }
    void set(int type, double sr, double f, double q, double gainDb = 0) {
        f = std::min(f, sr * 0.49);
        const double A = std::pow(10.0, gainDb / 40), w = 2 * M_PI * f / sr, cs = std::cos(w), sn = std::sin(w), al = sn / (2 * q);
        double B0, B1, B2, A0, A1, A2;
        switch (type) {
        case 0: B0 = (1 - cs) / 2; B1 = 1 - cs; B2 = B0; A0 = 1 + al; A1 = -2 * cs; A2 = 1 - al; break;        // LP
        case 1: B0 = (1 + cs) / 2; B1 = -(1 + cs); B2 = B0; A0 = 1 + al; A1 = -2 * cs; A2 = 1 - al; break;     // HP
        case 2: B0 = 1 + al * A; B1 = -2 * cs; B2 = 1 - al * A; A0 = 1 + al / A; A1 = -2 * cs; A2 = 1 - al / A; break; // peak
        case 3: { const double s = 2 * std::sqrt(A) * al;                                                       // low shelf
            B0 = A * ((A + 1) - (A - 1) * cs + s); B1 = 2 * A * ((A - 1) - (A + 1) * cs); B2 = A * ((A + 1) - (A - 1) * cs - s);
            A0 = (A + 1) + (A - 1) * cs + s; A1 = -2 * ((A - 1) + (A + 1) * cs); A2 = (A + 1) + (A - 1) * cs - s; break; }
        default: { const double s = 2 * std::sqrt(A) * al;                                                     // high shelf
            B0 = A * ((A + 1) + (A - 1) * cs + s); B1 = -2 * A * ((A - 1) + (A + 1) * cs); B2 = A * ((A + 1) + (A - 1) * cs - s);
            A0 = (A + 1) - (A - 1) * cs + s; A1 = 2 * ((A - 1) - (A + 1) * cs); A2 = (A + 1) - (A - 1) * cs - s; break; }
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
};

struct Rng { uint32_t s = 0x2545F491u; inline float bi() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (2.0f / 16777216.0f) - 1.f; } };

static inline float polyblep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
    return 0.f;
}

// 4x oversampler: 45-tap Kaiser lowpass (padded to 48) => exactly 11 samples of latency for up + down.
struct Oversampler4 {
    static constexpr int L = 4, T = 12, N = 48, NR = 45;
    float h[N] = {0}, ph[L][T];
    float hist[T] = {0}; int hp = 0;
    float dh[N] = {0}; int dp = 0;
    Oversampler4() {
        const double beta = 7.5, mid = (NR - 1) / 2.0, fc = 0.5 / L * 0.92;
        auto I0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 25; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
        double sum = 0;
        for (int i = 0; i < NR; i++) {
            const double m = i - mid, sinc = m == 0 ? 2 * fc : std::sin(2 * M_PI * fc * m) / (M_PI * m);
            const double w = I0(beta * std::sqrt(1 - std::pow(2.0 * i / (NR - 1) - 1, 2))) / I0(beta);
            h[i] = (float)(sinc * w); sum += h[i];
        }
        for (int i = 0; i < NR; i++) h[i] = (float)(h[i] / sum);     // unity DC gain (decimator)
        for (int p = 0; p < L; p++) for (int j = 0; j < T; j++) ph[p][j] = h[p + j * L] * L;   // interpolator
    }
    void reset() { std::memset(hist, 0, sizeof(hist)); std::memset(dh, 0, sizeof(dh)); hp = dp = 0; }
    template <class F> inline float process(float x, F&& fn) {
        hist[hp] = x; float out = 0;
        for (int p = 0; p < L; p++) {
            float acc = 0; int k = hp;
            for (int j = 0; j < T; j++) { acc += ph[p][j] * hist[k]; k = k ? k - 1 : T - 1; }
            dh[dp] = fn(acc); dp = (dp + 1) % N;
            if (p == 0) {   // decimate on phase 0 so the total latency is exactly 11 input samples
                float y = 0; int k = (dp + N - 1) % N;
                for (int i = 0; i < N; i++) { y += h[i] * dh[k]; k = k ? k - 1 : N - 1; }
                out = y;
            }
        }
        hp = (hp + 1) % T;
        return out;
    }
};

struct DelayLine {
    float buf[4096] = {0}; int w = 0;
    inline void push(float x) { buf[w] = x; w = (w + 1) & 4095; }
    inline float tap(float d) const { float r = (float)w - 1.f - d; while (r < 0) r += 4096.f; const int i0 = (int)r; const float fr = r - i0; return buf[i0 & 4095] * (1 - fr) + buf[(i0 + 1) & 4095] * fr; }
    void reset() { std::memset(buf, 0, sizeof(buf)); w = 0; }
};

struct Comb { float buf[3000] = {0}; int n = 1000, i = 0; float st = 0;
    inline float run(float x, float fb, float damp) { const float y = buf[i]; st = y * (1 - damp) + st * damp; buf[i] = x + st * fb; if (++i >= n) i = 0; return y; } };
struct Allp { float buf[1200] = {0}; int n = 500, i = 0;
    inline float run(float x) { const float y = buf[i]; buf[i] = x + y * 0.5f; if (++i >= n) i = 0; return y - x; } };

// ------------------------------------------------------------------ voice
struct Voice {
    bool active = false, gate = false;
    int note = 36; float vel = 1;
    double phase = 0, phase2 = 0, subPh = 0;
    float pitch = 36, glideFrom = 36, glideTo = 36, glideT = 1;
    float tTrig = 0;           // seconds since (re)trigger, drives punch/tail
    float amp = 0; int stage = 0; float stageT = 0;
    float fenv = 0;
    float clickT = 10;          // seconds since click start
    float clickPh = 0;
    double s1 = 0, s2 = 0;      // SVF state
    float lastOut = 0;
    uint32_t age = 0;
};

class Embril808 : public Plugin
{
public:
    Embril808() : Plugin(kParamCount, 0, 0)
    {
        for (uint32_t i = 0; i < kParamCount; ++i) fP[i] = kParams[i].def;
        sampleRateChanged(getSampleRate());
    }

protected:
    const char* getLabel() const override { return "Embril808"; }
    const char* getDescription() const override { return "808 bass instrument with glide, punch, tail bend, 11 distortion types and a clean-sub keeper."; }
    const char* getMaker() const override { return "Embril"; }
    const char* getHomePage() const override { return "https://embril.co"; }
    const char* getLicense() const override { return "Proprietary"; }
    uint32_t getVersion() const override { return d_version(1, 0, 0); }
    int64_t getUniqueId() const override { return d_cconst('E', '8', '0', '8'); }

    void initParameter(uint32_t index, Parameter& p) override
    {
        const ParamSpec& s = kParams[index];
        p.name = s.name; p.symbol = s.symbol; p.unit = s.unit;
        p.ranges.min = s.min; p.ranges.max = s.max; p.ranges.def = s.def;
        p.hints = (s.flags & F_OUT) ? (kParameterIsOutput | kParameterIsHidden) : kParameterIsAutomatable;
        if (s.flags & F_INT) p.hints |= kParameterIsInteger;
        if (s.flags & F_BOOL) p.hints |= kParameterIsBoolean | kParameterIsInteger;
        if (s.flags & F_LOG) p.hints |= kParameterIsLogarithmic;
        if (s.labels && s.nLabels) {
            ParameterEnumerationValue* v = new ParameterEnumerationValue[s.nLabels];
            for (int i = 0; i < s.nLabels; ++i) { v[i].value = s.min + i; v[i].label = s.labels[i]; }
            p.enumValues.count = (uint8_t)s.nLabels; p.enumValues.restrictedMode = true; p.enumValues.values = v;
        }
    }
    float getParameterValue(uint32_t i) const override { return fP[i]; }
    void setParameterValue(uint32_t i, float v) override { if (i < kParamCount && !(kParams[i].flags & F_OUT)) { fP[i] = v; fDirty = true; } }

    void sampleRateChanged(double sr) override
    {
        fSr = (float)sr;
        const int combT[4] = {1116, 1277, 1422, 1557}, apT[2] = {556, 341};
        for (int c = 0; c < 2; ++c) {
            for (int i = 0; i < 4; ++i) { fComb[c][i].n = std::min(2999, (int)((combT[i] + 23 * c) * sr / 44100.0)); }
            for (int i = 0; i < 2; ++i) { fAp[c][i].n = std::min(1199, (int)((apT[i] + 23 * c) * sr / 44100.0)); }
        }
        fDirty = true;
    }

    void activate() override
    {
        for (auto& v : fV) v = Voice();
        fOS.reset(); fStack = 0; fBend = 0; fCompEnv = 0; fWidthPh = 0; fLevel = 0;
        for (int k = 0; k < 2; ++k) { fSubLP[k].reset(); fDryHP[k].reset(); fWetHP[k].reset(); }
        fDelayDry.reset(); fWide.reset();
        for (auto* bl : {&fLowCut1[0], &fLowCut1[1], &fLowCut2[0], &fLowCut2[1], &fEqL[0], &fEqL[1], &fEqM[0], &fEqM[1], &fEqH[0], &fEqH[1], &fTone, &fDcBlock, &fWideHP, &fRevHP}) bl->reset();
        fDirty = true;
    }

    void run(const float**, float** outputs, uint32_t frames, const MidiEvent* midi, uint32_t midiCount) override
    {
        if (fDirty) updateCoefs();
        float* outL = outputs[0]; float* outR = outputs[1];
        uint32_t mi = 0; float peak = 0;
        const int mode = ip(pGlideMode);
        for (uint32_t i = 0; i < frames; ++i) {
            while (mi < midiCount && midi[mi].frame <= i) handleMidi(midi[mi++]);
            // ---------- voices
            float mono = 0;
            if (mode == 3) { for (auto& v : fV) if (v.active) mono += renderVoice(v); }
            else if (fV[0].active) mono = renderVoice(fV[0]);
            // ---------- drive (mono): distort the full signal 4x oversampled, then (Keep Sub Clean)
            // swap everything under the split for the clean, undistorted low end (LR4 crossover, phase-matched)
            const float pre = fPreGain, bias = fBiasAmt; const int type = fDriveType;
            float wet = fOS.process(mono, [&](float x) { return shape(type, x * pre + bias) - fBiasOut; }) * fPostGain;
            wet = fDcBlock.run(fTone.run(wet));
            fDelayDry.push(mono);
            const float dry = fDelayDry.tap(11.f);      // 11 samples = oversampler latency
            float sig;
            if (fKeepSub > 0) {
                const float sub = fSubLP[1].run(fSubLP[0].run(dry));
                const float dryHi = fDryHP[1].run(fDryHP[0].run(dry));
                const float wetHi = fWetHP[1].run(fWetHP[0].run(wet));
                sig = sub + dryHi * (1.f - fMix) + wetHi * fMix;
            } else sig = dry * (1.f - fMix) + wet * fMix;
            // ---------- fx (stereo)
            float l = fLowCut2[0].run(fLowCut1[0].run(sig));
            l = fEqH[0].run(fEqM[0].run(fEqL[0].run(l)));
            // compressor (peak-ish detector, program-dependent release)
            if (fCompAmt > 0.001f) {
                const float a = std::fabs(l), coef = a > fCompEnv ? fCompAtk : fCompRel;
                fCompEnv = coef * fCompEnv + (1 - coef) * a;
                const float lev = 20.f * std::log10(fCompEnv + 1e-9f), over = lev - fCompThr;
                const float gr = over > 0 ? over * (1.f - 1.f / fCompRatio) : 0.f;
                l *= db2lin(-gr + fCompMakeup);
            }
            float r = l;
            // width: only the content above 150 Hz goes stereo (chorused copy), the lows stay mono
            if (fWidthAmt > 0.001f) {
                const float h = fWideHP.run(l);
                fWide.push(h);
                fWidthPh += 0.35f / fSr; if (fWidthPh >= 1.f) fWidthPh -= 1.f;
                const float dly = fSr * (0.009f + 0.004f * std::sin(kTwoPi * fWidthPh));
                const float ch = fWide.tap(dly);
                l = l + (h - ch) * 0.5f * fWidthAmt;
                r = r + (ch - h) * 0.5f * fWidthAmt;
            }
            // reverb on the top end only
            if (fRevMix > 0.001f) {
                const float in = fRevHP.run((l + r) * 0.5f) * 0.02f;
                float o[2];
                for (int c = 0; c < 2; ++c) { float acc = 0; for (auto& cb : fComb[c]) acc += cb.run(in, fRevFb, 0.35f); for (auto& ap : fAp[c]) acc = ap.run(acc); o[c] = acc; }
                l += o[0] * fRevMix * 2.5f; r += o[1] * fRevMix * 2.5f;
            }
            l *= fVol; r *= fVol;
            if (fClip) { l = softClip(l); r = softClip(r); }
            outL[i] = l; outR[i] = r;
            const float pk = std::max(std::fabs(l), std::fabs(r)); if (pk > peak) peak = pk;
        }
        while (mi < midiCount) handleMidi(midi[mi++]);
        // outputs for the UI
        fLevel = std::max(peak, fLevel * 0.85f);
        fP[pOutLevel] = 20.f * std::log10(fLevel + 1e-6f);
        const Voice& v0 = fV[0];
        bool any = false; float pit = -1;
        if (mode == 3) { for (auto& v : fV) if (v.active && v.gate) { any = true; pit = v.pitch; } }
        else if (v0.active) { any = v0.gate; pit = v0.pitch; }
        fP[pOutPitch] = any ? pit + fPitchOffset : (fV[0].active ? fV[0].pitch + fPitchOffset : -1);
        fP[pOutGate] = any ? 1.f : 0.f;
    }

private:
    float fP[kParamCount];
    float fSr = 48000; bool fDirty = true;
    Voice fV[8];
    int fHeld[16]; int fStack = 0;     // held notes (mono modes)
    float fBend = 0, fLastPitch = -1; Rng fRng;
    // derived
    float fPitchOffset = 0, fAtkInc = 1, fDecK = 0, fRelK = 0, fHoldS = 0, fSus = 0;
    float fFdecK = 0, fCut = 20000, fReso = 0, fFenvAmt = 0;
    float fPunchTau = 0.03f, fTailTime = 1.5f;
    float fPreGain = 1, fPostGain = 1, fBiasAmt = 0, fBiasOut = 0, fMix = 1, fKeepSub = 0; int fDriveType = 0;
    float fCompAmt = 0, fCompThr = 0, fCompRatio = 1, fCompAtk = 0, fCompRel = 0, fCompMakeup = 0, fCompEnv = 0;
    float fWidthAmt = 0, fWidthPh = 0, fRevMix = 0, fRevFb = 0.8f, fVol = 1, fLevel = 0; bool fClip = true;
    Oversampler4 fOS; Biquad fSubLP[2], fDryHP[2], fWetHP[2], fTone, fDcBlock, fLowCut1[2], fLowCut2[2], fEqL[2], fEqM[2], fEqH[2], fWideHP, fRevHP;
    DelayLine fDelayDry, fWide;
    Comb fComb[2][4]; Allp fAp[2][2];

    int ip(Param p) const { return (int)std::lround(fP[p]); }

    void updateCoefs()
    {
        fDirty = false;
        const float sr = fSr;
        fPitchOffset = ip(pOctave) * 12.f + ip(pTune) + fP[pFine] / 100.f;
        fAtkInc = 1.f / std::max(1.f, fP[pAttack] * 0.001f * sr);
        fHoldS = fP[pHold] * 0.001f;
        fDecK = 1.f - std::exp(-1.f / (fP[pDecay] * 0.001f * 0.3f * sr));
        fRelK = 1.f - std::exp(-1.f / (fP[pRelease] * 0.001f * 0.3f * sr));
        fSus = fP[pSustain] / 100.f;
        fFdecK = std::exp(-1.f / (fP[pFiltDecay] * 0.001f * 0.3f * sr));
        fCut = fP[pCutoff]; fReso = fP[pReso] / 100.f; fFenvAmt = fP[pFiltEnv] / 100.f;
        fPunchTau = fP[pPunchTime] * 0.001f; fTailTime = fP[pTailTime] * 0.001f;
        // drive
        fDriveType = ip(pDriveType);
        const float drv = fP[pDrive] / 100.f;
        fPreGain = db2lin(drv * 36.f);
        fBiasAmt = fP[pBias] / 100.f * 0.6f;
        fBiasOut = shape(fDriveType, fBiasAmt);
        // loudness match: linear region gains 'pre', saturated curves sit near +-1 -> keep the wet about as loud as the dry
        fPostGain = 0.95f / std::min(fPreGain, 1.9f);
        fMix = fP[pDriveMix] / 100.f;
        fKeepSub = fP[pKeepSub];
        if (fKeepSub > 0) for (int k = 0; k < 2; ++k) { fSubLP[k].set(0, sr, fKeepSub, 0.7071); fDryHP[k].set(1, sr, fKeepSub, 0.7071); fWetHP[k].set(1, sr, fKeepSub, 0.7071); }
        fTone.set(0, sr, fP[pDriveTone], 0.7071);
        fDcBlock.set(1, sr, 12.0, 0.7071);
        // fx
        for (int c = 0; c < 2; ++c) {
            fLowCut1[c].set(1, sr, fP[pLowCut], 0.5412); fLowCut2[c].set(1, sr, fP[pLowCut], 1.3066);
            fEqL[c].set(3, sr, 60, 0.7, fP[pEqLow]); fEqM[c].set(2, sr, fP[pEqMidFreq], 0.9, fP[pEqMid]); fEqH[c].set(4, sr, 5000, 0.7, fP[pEqHigh]);
        }
        fCompAmt = fP[pComp] / 100.f;
        fCompThr = -4.f - fCompAmt * 22.f; fCompRatio = 1.5f + fCompAmt * 6.f; fCompMakeup = fCompAmt * 9.f;
        fCompAtk = std::exp(-1.f / (0.004f * sr)); fCompRel = std::exp(-1.f / (0.12f * sr));
        fWidthAmt = fP[pWidth] / 100.f; fWideHP.set(1, sr, 150, 0.7071);
        fRevMix = fP[pReverb] / 100.f; fRevFb = 0.72f + fP[pRevSize] / 100.f * 0.26f; fRevHP.set(1, sr, 250, 0.7071);
        fVol = db2lin(fP[pVolume]); fClip = fP[pClipper] > 0.5f;
    }

    static inline float softClip(float x) { const float a = std::fabs(x); if (a < 0.8f) return x; const float y = 0.8f + 0.2f * std::tanh((a - 0.8f) / 0.2f); return x < 0 ? -y : y; }

    // the 11 distortion curves
    static inline float shape(int type, float x)
    {
        switch (type) {
        case 0: return std::tanh(x);                                                         // Tube
        case 1: { const float a = std::fabs(x); const float y = 1.f - std::exp(-a * 1.2f); return x < 0 ? -y * 0.95f : y; }   // Tape
        case 2: { const float c = clampf(x, -3.f, 3.f); return c * (27.f + c * c) / (27.f + 9.f * c * c); }                  // Overdrive
        case 3: return clampf(x, -1.f, 1.f);                                                 // Hard clip
        case 4: { const float y = std::tanh(3.f * x); return clampf(y * 1.3f, -1.f, 1.f); }   // Fuzz
        case 5: return std::sin(clampf(x, -20.f, 20.f) * 1.5707963f);                        // Foldback (sine fold)
        case 6: { const float t = std::tanh(x); return 0.55f * t + 0.75f * (std::fabs(t) - 0.4f); }   // Rectify (octave-up grit)
        case 7: { const float t = clampf(x * 0.5f, -1.f, 1.f); const float q = 1.f / 12.f; return std::round(t / q) * q; }       // Bitcrush
        case 8: return x > 0 ? std::tanh(x) : std::max(-0.55f, x * 0.9f);                    // Diode (asymmetric)
        case 9: { const float y = std::tanh(4.f * x + 0.3f) - 0.291f; return clampf(y * 1.25f, -1.f, 1.f); }   // Rage
        default: return std::sin(clampf(x, -1.5707963f, 1.5707963f));                       // Warm sine
        }
    }

    float renderVoice(Voice& v)
    {
        const float dt = 1.f / fSr;
        // ---- pitch: glide + punch + tail bend + pitch bend
        if (v.glideT < 1.f) {
            const float gt = std::max(0.001f, fP[pGlideTime] * 0.001f);
            v.glideT = std::min(1.f, v.glideT + dt / gt);
            const float c = fP[pGlideCurve] / 100.f, t = v.glideT;
            const float shaped = (1.f - c) * t + c * (1.f - std::exp(-5.f * t)) / (1.f - std::exp(-5.f));
            v.pitch = v.glideFrom + (v.glideTo - v.glideFrom) * shaped;
        } else v.pitch = v.glideTo;
        if (&v == &fV[0]) fLastPitch = v.pitch;
        const float curve = 0.5f + fP[pPunchCurve] / 100.f * 1.5f;
        const float pe = std::pow(std::exp(-v.tTrig / std::max(0.002f, fPunchTau)), curve);
        float tb = v.tTrig / std::max(0.05f, fTailTime); tb = tb > 1.f ? 1.f : tb * tb * (3.f - 2.f * tb);
        const float semis = v.pitch + fPitchOffset + fP[pPunch] * pe + fP[pTailBend] * tb + fBend;
        const float freq = 440.f * std::pow(2.f, (semis - 69.f) / 12.f);
        const float inc = std::min(freq / fSr, 0.45f);
        v.tTrig += dt;
        // ---- body oscillator
        const float ph = (float)v.phase, shp = fP[pShape] / 100.f;
        float s;
        switch (ip(pWave)) {
        case 0: s = std::sin(kTwoPi * ph); break;
        case 1: { // classic 808: near-sine (filtered saw origin) with a touch of 2nd harmonic
            s = std::sin(kTwoPi * ph) + 0.06f * std::sin(2 * kTwoPi * ph) + 0.02f * std::sin(3 * kTwoPi * ph); break; }
        case 2: s = 1.f - 4.f * std::fabs(ph - 0.5f); s = s * 0.9f + std::sin(kTwoPi * ph) * 0.1f; break;
        case 3: { float t2 = ph + 0.5f; if (t2 >= 1.f) t2 -= 1.f; s = ((ph < 0.5f ? 1.f : -1.f) + polyblep(ph, inc) - polyblep(t2, inc)) * 0.7f; break; }
        case 4: s = (2.f * ph - 1.f - polyblep(ph, inc)) * 0.7f; break;
        case 5: s = std::sin(kTwoPi * ph) + 0.33f * std::sin(3 * kTwoPi * ph) + 0.12f * std::sin(5 * kTwoPi * ph); s *= 0.8f; break;
        case 6: s = std::sin(kTwoPi * ph + (0.6f + shp * 1.6f) * std::sin(2 * kTwoPi * ph)); break;
        default: { // reese: two detuned soft saws
            const float ph2 = (float)v.phase2, inc2 = inc * 1.007f;
            s = 0.4f * (2.f * ph - 1.f - polyblep(ph, inc)) + 0.4f * (2.f * ph2 - 1.f - polyblep(ph2, inc2));
            v.phase2 += inc2; if (v.phase2 >= 1.0) v.phase2 -= 1.0; break; }
        }
        if (shp > 0.001f && ip(pWave) != 6) { const float g = 1.f + shp * 5.f; s = std::tanh(s * g) / std::tanh(g); }
        v.phase += inc; if (v.phase >= 1.0) v.phase -= 1.0;
        // ---- sub (clean sine, same or -1 oct)
        if (fP[pSub] > 0.5f) {
            const float sinc = inc * (ip(pSubOct) ? 0.5f : 1.f);
            s += fP[pSub] / 100.f * std::sin(kTwoPi * (float)v.subPh);
            v.subPh += sinc; if (v.subPh >= 1.0) v.subPh -= 1.0;
        }
        // ---- filter (TPT SVF lowpass), key tracked envelope
        v.fenv *= fFdecK;
        const bool filt = fCut < 19000.f || std::fabs(fFenvAmt) > 0.01f || fReso > 0.01f;
        if (filt) {
            float fc = fCut * std::pow(2.f, fFenvAmt * v.fenv * 6.f);
            fc = clampf(fc, 25.f, fSr * 0.45f);
            const float g = std::tan(kPi * fc / fSr), k = 2.f - 1.9f * fReso;
            const float a1 = 1.f / (1.f + g * (g + k)), a2 = g * a1, a3 = g * a2;
            const float v3 = s - (float)v.s2, v1 = a1 * (float)v.s1 + a2 * v3, v2 = (float)v.s2 + a2 * (float)v.s1 + a3 * v3;
            v.s1 = 2 * v1 - v.s1; v.s2 = 2 * v2 - v.s2; s = v2;
        }
        // ---- click / transient layer
        float c = 0;
        if (v.clickT < 0.12f && ip(pClick) > 0) {
            const float t = v.clickT, tone = fP[pClickTone] / 100.f;
            switch (ip(pClick)) {
            case 1: c = (t < 0.004f ? fRng.bi() * (1.f - t / 0.004f) : 0.f) * 0.8f; break;                              // click
            case 2: { const float f = 90.f + 260.f * std::exp(-t * 60.f) * (0.5f + tone); v.clickPh += f / fSr; c = std::sin(kTwoPi * v.clickPh) * std::exp(-t * 55.f); break; }  // knock
            case 3: c = fRng.bi() * std::exp(-t * (90.f - tone * 50.f)) * 0.6f; break;                                // snap
            case 4: c = (t < 0.0012f ? 1.f : 0.f) * (tone > 0.5f ? 1.f : -1.f); break;                                // tick
            default: { const float f = 50.f + 70.f * std::exp(-t * 35.f); v.clickPh += f / fSr; c = std::sin(kTwoPi * v.clickPh) * std::exp(-t * 18.f); break; }  // thump
            }
            c *= fP[pClickLevel] / 100.f;
            v.clickT += dt;
        }
        // ---- amp envelope (attack, hold, exponential decay to sustain, release)
        switch (v.stage) {
        case 0: v.amp += fAtkInc; if (v.amp >= 1.f) { v.amp = 1.f; v.stage = 1; v.stageT = 0; } break;
        case 1: v.stageT += dt; if (v.stageT >= fHoldS) v.stage = 2; break;
        case 2: v.amp += (fSus - v.amp) * fDecK; if (v.amp < 0.0001f && fSus <= 0.f) { v.active = false; } break;
        case 3: v.amp -= v.amp * fRelK; if (v.amp < 0.0001f) v.active = false; break;
        }
        const float velg = 1.f - fP[pVelocity] / 100.f * (1.f - v.vel);
        const float out = (s * v.amp + c * std::min(1.f, v.amp * 4.f + 0.2f)) * velg * 0.8f;
        return out;
    }

    // ---------- note handling
    void trigger(Voice& v, int note, float vel, bool retrig, bool glide)
    {
        const float from = v.active ? v.pitch : fLastPitch;
        const bool canGlide = glide && (v.active || fLastPitch > 0.f);
        v.note = note; v.vel = vel; v.gate = true;
        v.glideTo = (float)note;
        if (canGlide && fP[pGlideTime] > 0.5f && std::fabs(from - note) > 0.01f) { v.glideFrom = from; v.glideT = 0; v.pitch = from; }
        else { v.glideFrom = (float)note; v.glideT = 1; v.pitch = (float)note; }
        if (retrig) {
            if (!v.active) { v.phase = 0; v.phase2 = 0.37; v.subPh = 0; v.s1 = v.s2 = 0; v.amp = 0; }
            v.active = true; v.stage = fP[pAttack] < 0.2f ? 1 : 0; if (v.stage == 1) v.amp = std::max(v.amp, 1.f);
            v.stageT = 0; v.tTrig = 0; v.clickT = 0; v.clickPh = 0; v.fenv = 1.f;
        }
    }
    void noteOn(int note, int velMidi)
    {
        const float vel = velMidi / 127.f;
        const int mode = ip(pGlideMode);
        if (mode == 3) {
            Voice* best = nullptr; uint32_t oldest = 0;
            for (auto& v : fV) if (!v.active) { best = &v; break; }
            if (!best) for (auto& v : fV) if (v.age >= oldest) { oldest = v.age; best = &v; }
            for (auto& v : fV) v.age++;
            best->age = 0; best->active = false;
            trigger(*best, note, vel, true, false);
            return;
        }
        // mono: keep a note stack for legato slides back to held notes
        for (int i = 0; i < fStack; ++i) if (fHeld[i] == note) { std::memmove(fHeld + i, fHeld + i + 1, (fStack - i - 1) * sizeof(int)); --fStack; break; }
        if (fStack < 16) fHeld[fStack++] = note;
        Voice& v = fV[0];
        const bool held = v.active && v.gate && fStack > 1;
        if (mode == 0) trigger(v, note, vel, !held, held);          // legato glide: slide only when overlapping, no retrigger
        else if (mode == 1) trigger(v, note, vel, true, true);       // always glide from the last pitch, retrigger
        else trigger(v, note, vel, true, false);                     // mono, no glide
    }
    void noteOff(int note)
    {
        const int mode = ip(pGlideMode);
        if (mode == 3) { for (auto& v : fV) if (v.active && v.gate && v.note == note) { v.gate = false; v.stage = 3; } return; }
        for (int i = 0; i < fStack; ++i) if (fHeld[i] == note) { std::memmove(fHeld + i, fHeld + i + 1, (fStack - i - 1) * sizeof(int)); --fStack; break; }
        Voice& v = fV[0];
        if (!v.active || v.note != note) return;
        if (fStack > 0) trigger(v, fHeld[fStack - 1], v.vel, false, mode != 2);   // back to the note still held (slides unless 'no glide')
        else { v.gate = false; v.stage = 3; }
    }
    void handleMidi(const MidiEvent& e)
    {
        if (e.size < 2) return;
        const uint8_t st = e.data[0] & 0xF0, d1 = e.data[1], d2 = e.size > 2 ? e.data[2] : 0;
        if (st == 0x90 && d2) noteOn(d1, d2);
        else if (st == 0x80 || (st == 0x90 && !d2)) noteOff(d1);
        else if (st == 0xE0) fBend = (((d2 << 7) | d1) - 8192) / 8192.f * fP[pBendRange];
        else if (st == 0xB0 && (d1 == 123 || d1 == 120)) { for (auto& v : fV) { v.gate = false; v.stage = 3; } fStack = 0; }
    }

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Embril808)
};

Plugin* createPlugin() { return new Embril808(); }

END_NAMESPACE_DISTRHO
