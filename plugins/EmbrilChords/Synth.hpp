// Embril Chords — built-in poly synth, bass voice and FX chain.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include <algorithm>

namespace ec {

static constexpr int kVoices = 48;
static constexpr float kTwoPi = 6.28318530718f;

struct Rng {
    uint32_t s = 0x12345678u;
    inline uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    inline float uni() { return (next() >> 8) * (1.0f / 16777216.0f); }      // 0..1
    inline float bi() { return uni() * 2.f - 1.f; }                           // -1..1
};

inline float polyblep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
    return 0.f;
}
inline float osc(int wave, float t, float dt) {
    switch (wave) {
    case 0: return 2.f * t - 1.f - polyblep(t, dt);                                   // saw
    case 1: { float t2 = t + 0.5f; if (t2 >= 1.f) t2 -= 1.f;                          // square
              return (t < 0.5f ? 1.f : -1.f) + polyblep(t, dt) - polyblep(t2, dt); }
    case 2: return 1.f - 4.f * std::fabs(t - 0.5f);                                   // triangle
    case 3: return std::sin(kTwoPi * t);                                              // sine
    default: { float t2 = t + 0.75f; if (t2 >= 1.f) t2 -= 1.f;                        // pulse 25%
               return (t < 0.25f ? 1.f : -1.f) + polyblep(t, dt) - polyblep(t2, dt) - 0.5f; }
    }
}
inline float fastTanh(float x) { if (x > 3.f) return 1.f; if (x < -3.f) return -1.f; const float x2 = x * x; return x * (27.f + x2) / (27.f + 9.f * x2); }

struct SynthParams {
    int engine = 0, wave1 = 0, wave2 = 0, osc2Semi = 0;
    float detune = 9, oscMix = .5f, sub = .15f, noise = 0;
    float cutoff = 2400, reso = .18f, envAmt = .35f, keyTrack = .4f;
    float att = 12, dec = 600, sus = .7f, rel = 450;
    float fatt = 5, fdec = 500, fsus = .3f, frel = 500;
    float fmRatio = 1, fmIndex = 2.5f, fmDecay = 700;
    float vibrato = 0, wobble = .12f, drive = .1f;
    float bassLevel = .55f, bassTone = .25f;
    float chorus = .35f, delayBeats = .75f, delayFB = .35f, delayMix = .12f, revSize = .6f, revMix = .22f, volume = -6;
};

struct Voice {
    bool active = false, releasing = false;
    int note = 0, owner = -1;
    float vel = 0, gain = 0, pan = 0.5f;
    float t1 = 0, t2 = 0, tSub = 0, tMod = 0;
    float dt1 = 0, dt2 = 0, dtSub = 0, dtMod = 0;
    float amp = 0; int ampStage = 0;
    float fenv = 0; int fStage = 0;
    float fmEnv = 1;
    float s1a = 0, s1b = 0, s2a = 0, s2b = 0;     // two SVF stages
    float g = 0, k = 2, a1 = 0, a2 = 0, a3 = 0;  // SVF coefs
    float drift = 0;
    uint32_t age = 0;
};

struct Comb { std::vector<float> b; int i = 0; float store = 0;
    inline float tick(float x, float fb, float damp) { float y = b[i]; store = y * (1.f - damp) + store * damp; b[i] = x + store * fb; if (++i >= (int)b.size()) i = 0; return y; } };
struct Allpass { std::vector<float> b; int i = 0;
    inline float tick(float x) { float y = b[i]; b[i] = x + y * 0.5f; if (++i >= (int)b.size()) i = 0; return y - x; } };

class Synth {
public:
    SynthParams p;
    Voice v[kVoices];
    float sr = 48000;
    float bend = 0, modWheel = 0;
    double bpm = 120;
    Rng rng;

    void setSampleRate(float rate) {
        sr = rate;
        const float s = sr / 44100.f;
        static const int combT[8] = {1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617};
        static const int apT[4] = {556, 441, 341, 225};
        for (int c = 0; c < 2; ++c) {
            for (int i = 0; i < 8; ++i) { comb[c][i].b.assign((size_t)((combT[i] + c * 23) * s) + 1, 0.f); comb[c][i].i = 0; comb[c][i].store = 0; }
            for (int i = 0; i < 4; ++i) { ap[c][i].b.assign((size_t)((apT[i] + c * 23) * s) + 1, 0.f); ap[c][i].i = 0; }
            dly[c].assign((size_t)(sr * 4.f) + 4, 0.f);
            cho[c].assign((size_t)(sr * 0.05f) + 4, 0.f);
        }
        dlyPos = choPos = 0;
        reset();
    }
    void reset() {
        for (auto& x : v) x = Voice();
        bassActive = false; bassAmp = 0; bassOwner = -1;
        for (int c = 0; c < 2; ++c) { std::fill(dly[c].begin(), dly[c].end(), 0.f); std::fill(cho[c].begin(), cho[c].end(), 0.f);
            for (auto& cb : comb[c]) { std::fill(cb.b.begin(), cb.b.end(), 0.f); cb.store = 0; } for (auto& a : ap[c]) std::fill(a.b.begin(), a.b.end(), 0.f); }
        dlyLP[0] = dlyLP[1] = 0;
    }

    // ---------------- notes ----------------
    void noteOn(int note, float vel, int owner) {
        if (note < 0 || note > 127) return;
        Voice* best = nullptr;
        for (auto& x : v) if (x.active && x.note == note && x.owner == owner) { best = &x; break; }  // retrigger same
        if (!best) for (auto& x : v) if (!x.active) { best = &x; break; }
        if (!best) { uint32_t oldest = 0; for (auto& x : v) if (x.releasing && x.age >= oldest) { oldest = x.age; best = &x; } }
        if (!best) { uint32_t oldest = 0; for (auto& x : v) if (x.age >= oldest) { oldest = x.age; best = &x; } }
        Voice& w = *best;
        const bool wasActive = w.active;
        w.active = true; w.releasing = false; w.note = note; w.owner = owner; w.vel = vel; w.age = 0;
        w.ampStage = 0; w.fStage = 0; w.fmEnv = 1.f;
        if (!wasActive) { w.amp = 0; w.fenv = 0; w.s1a = w.s1b = w.s2a = w.s2b = 0; w.t1 = rng.uni(); w.t2 = rng.uni(); w.tSub = 0; w.tMod = 0; }
        w.pan = 0.5f + 0.22f * std::sin(note * 1.7f);
        w.drift = rng.bi() * 3.f;
        for (auto& x : v) if (x.active) x.age++;
    }
    void noteOff(int note, int owner) {
        for (auto& x : v) if (x.active && !x.releasing && x.note == note && x.owner == owner) { x.releasing = true; x.ampStage = 3; x.fStage = 3; }
    }
    void releaseOwner(int owner) {
        for (auto& x : v) if (x.active && !x.releasing && x.owner == owner) { x.releasing = true; x.ampStage = 3; x.fStage = 3; }
        if (bassActive && bassOwner == owner) bassReleasing = true;
    }
    void allOff() { for (auto& x : v) if (x.active) { x.releasing = true; x.ampStage = 3; x.fStage = 3; } bassReleasing = true; }

    void bassOn(int note, float vel, int owner) {
        if (note < 0 || note > 127) return;
        if (!bassActive) { bassPh = 0; bassCur = (float)note; bassAmp = 0; }
        bassActive = true; bassReleasing = false; bassNote = note; bassVel = vel; bassOwner = owner;
    }
    void bassOff(int owner) { if (bassActive && bassOwner == owner) bassReleasing = true; }

    // ---------------- render ----------------
    // Called once per block before rendering.
    void prepareBlock() {
        attInc = 1000.f / (std::max(p.att, 1.f) * sr);
        decK = 1.f - std::exp(-1000.f / (std::max(p.dec, 1.f) * 0.25f * sr));
        relK = 1.f - std::exp(-1000.f / (std::max(p.rel, 1.f) * 0.25f * sr));
        fattInc = 1000.f / (std::max(p.fatt, 1.f) * sr);
        fdecK = 1.f - std::exp(-1000.f / (std::max(p.fdec, 1.f) * 0.25f * sr));
        frelK = 1.f - std::exp(-1000.f / (std::max(p.frel, 1.f) * 0.25f * sr));
        fmK = std::exp(-1000.f / (std::max(p.fmDecay, 1.f) * 0.3f * sr));
        const float bpmv = (float)(bpm > 20 && bpm < 400 ? bpm : 120);
        dlySamples = std::min((float)dly[0].size() - 2.f, p.delayBeats * 60.f / bpmv * sr);
        volGain = std::pow(10.f, p.volume / 20.f);
    }

    void render(float& outL, float& outR) {
        // control-rate updates
        if (ctl-- <= 0) { ctl = 15; control(); }
        float l = 0, r = 0;
        const float n1 = (1.f - p.oscMix), n2 = p.oscMix;
        for (auto& w : v) {
            if (!w.active) continue;
            // envelopes
            switch (w.ampStage) {
            case 0: w.amp += attInc; if (w.amp >= 1.f) { w.amp = 1.f; w.ampStage = 1; } break;
            case 1: w.amp += (p.sus - w.amp) * decK; break;
            case 3: w.amp -= w.amp * relK; if (w.amp < 0.0002f) { w.active = false; continue; } break;
            }
            switch (w.fStage) {
            case 0: w.fenv += fattInc; if (w.fenv >= 1.f) { w.fenv = 1.f; w.fStage = 1; } break;
            case 1: w.fenv += (p.fsus - w.fenv) * fdecK; break;
            case 3: w.fenv -= w.fenv * frelK; break;
            }
            float s;
            if (p.engine == 1) {           // FM keys
                w.fmEnv *= fmK;
                const float idx = p.fmIndex * w.fmEnv * (0.35f + 0.65f * w.vel);
                s = std::sin(kTwoPi * w.t1 + idx * std::sin(kTwoPi * w.tMod));
                s += 0.18f * std::sin(kTwoPi * w.t2) * w.fmEnv;               // bell tine
                s += p.sub * 0.6f * std::sin(kTwoPi * w.tSub);
                w.tMod += w.dtMod; if (w.tMod >= 1.f) w.tMod -= 1.f;
            } else if (p.engine == 2) {    // Organ (drawbars 16' 8' 4' 2 2/3' 2')
                const float t = w.t1;
                s = 0.55f * std::sin(kTwoPi * w.tSub) + std::sin(kTwoPi * t) + 0.55f * std::sin(kTwoPi * 2.f * t)
                  + 0.35f * std::sin(kTwoPi * 3.f * t) + 0.3f * std::sin(kTwoPi * 4.f * t);
                s *= 0.45f;
                s += n2 * 0.4f * osc(p.wave2, w.t2, w.dt2);
            } else {                        // Analog
                s = n1 * osc(p.wave1, w.t1, w.dt1) + n2 * osc(p.wave2, w.t2, w.dt2);
                s += p.sub * osc(1, w.tSub, w.dtSub) * 0.7f;
            }
            if (p.noise > 0) s += p.noise * rng.bi() * 0.5f;
            w.t1 += w.dt1; if (w.t1 >= 1.f) w.t1 -= 1.f;
            w.t2 += w.dt2; if (w.t2 >= 1.f) w.t2 -= 1.f;
            w.tSub += w.dtSub; if (w.tSub >= 1.f) w.tSub -= 1.f;
            // 24 dB ladder-ish: two TPT state-variable lowpass stages
            {
                float v3 = s - w.s1b, v1 = w.a1 * w.s1a + w.a2 * v3, v2 = w.s1b + w.a2 * w.s1a + w.a3 * v3;
                w.s1a = 2 * v1 - w.s1a; w.s1b = 2 * v2 - w.s1b; s = v2;
                v3 = s - w.s2b; v1 = w.a1 * w.s2a + w.a2 * v3; v2 = w.s2b + w.a2 * w.s2a + w.a3 * v3;
                w.s2a = 2 * v1 - w.s2a; w.s2b = 2 * v2 - w.s2b; s = v2;
            }
            s *= w.amp * w.gain;
            l += s * (1.f - w.pan); r += s * w.pan;
        }
        // bass voice
        if (bassActive) {
            if (!bassReleasing) bassAmp += (1.f - bassAmp) * 0.004f; else { bassAmp -= bassAmp * 0.0009f * (48000.f / sr); if (bassAmp < 0.0002f) bassActive = false; }
            bassCur += ((float)bassNote - bassCur) * 0.004f;
            const float f = 440.f * std::pow(2.f, (bassCur - 69.f + bend) / 12.f);
            const float dt = f / sr;
            bassPh += dt; if (bassPh >= 1.f) bassPh -= 1.f;
            float b = (1.f - p.bassTone) * std::sin(kTwoPi * bassPh) + p.bassTone * osc(0, bassPh, dt);
            const float c = 1.f - std::exp(-kTwoPi * (180.f + p.bassTone * 1600.f) / sr);
            bassLP += (b - bassLP) * c;
            const float bs = bassLP * bassAmp * p.bassLevel * (0.6f + 0.4f * bassVel) * 0.55f;
            l += bs; r += bs;
        }
        // drive
        if (p.drive > 0.001f) { const float d = 1.f + p.drive * 5.f; l = fastTanh(l * d) / fastTanh(d) ; r = fastTanh(r * d) / fastTanh(d); }
        // chorus
        if (p.chorus > 0.001f) {
            cho[0][choPos] = l; cho[1][choPos] = r;
            const int N = (int)cho[0].size();
            float out[2];
            for (int c = 0; c < 2; ++c) {
                const float lfo = std::sin(choPh * kTwoPi + c * 1.5708f);
                const float d = (0.0075f + 0.0035f * lfo) * sr;
                float rp = choPos - d; while (rp < 0) rp += N;
                const int i0 = (int)rp; const float fr = rp - i0; const int i1 = (i0 + 1) % N;
                out[c] = cho[c][i0] * (1.f - fr) + cho[c][i1] * fr;
            }
            choPh += 0.45f / sr; if (choPh >= 1.f) choPh -= 1.f;
            if (++choPos >= N) choPos = 0;
            const float m = p.chorus * 0.5f;
            l = l * (1.f - m * 0.5f) + out[0] * m; r = r * (1.f - m * 0.5f) + out[1] * m;
        }
        // ping-pong delay
        if (p.delayMix > 0.001f) {
            const int N = (int)dly[0].size();
            float rp = dlyPos - dlySamples; while (rp < 0) rp += N;
            const int i0 = (int)rp; const float fr = rp - i0; const int i1 = (i0 + 1) % N;
            const float dl = dly[0][i0] * (1.f - fr) + dly[0][i1] * fr;
            const float dr = dly[1][i0] * (1.f - fr) + dly[1][i1] * fr;
            dlyLP[0] += (dl - dlyLP[0]) * 0.35f; dlyLP[1] += (dr - dlyLP[1]) * 0.35f;
            dly[0][dlyPos] = (l + r) * 0.5f + dlyLP[1] * p.delayFB;
            dly[1][dlyPos] = dlyLP[0] * p.delayFB;
            if (++dlyPos >= N) dlyPos = 0;
            l += dl * p.delayMix; r += dr * p.delayMix;
        }
        // reverb (Freeverb)
        if (p.revMix > 0.001f) {
            const float in = (l + r) * 0.015f;
            const float fb = 0.70f + p.revSize * 0.28f, damp = 0.35f;
            float o[2];
            for (int c = 0; c < 2; ++c) {
                float acc = 0; for (auto& cb : comb[c]) acc += cb.tick(in, fb, damp);
                for (auto& a : ap[c]) acc = a.tick(acc);
                o[c] = acc;
            }
            const float w = p.revMix * 3.f;
            l = l * (1.f - p.revMix * 0.5f) + o[0] * w; r = r * (1.f - p.revMix * 0.5f) + o[1] * w;
        }
        outL = fastTanh(l * volGain); outR = fastTanh(r * volGain);
    }

private:
    int ctl = 0;
    float attInc = 0, decK = 0, relK = 0, fattInc = 0, fdecK = 0, frelK = 0, fmK = 0, volGain = 1, dlySamples = 1000;
    float vibPh = 0, wobPh = 0, wobCur = 0, wobTarget = 0; int wobCount = 0;
    // bass
    bool bassActive = false, bassReleasing = false; int bassNote = 36, bassOwner = -1; float bassVel = 1, bassAmp = 0, bassPh = 0, bassCur = 36, bassLP = 0;
    // fx
    std::vector<float> dly[2], cho[2]; int dlyPos = 0, choPos = 0; float choPh = 0, dlyLP[2] = {0, 0};
    Comb comb[2][8]; Allpass ap[2][4];

    void control() {
        const float cr = 16.f / sr;
        vibPh += 5.3f * cr; if (vibPh >= 1.f) vibPh -= 1.f;
        wobPh += 0.55f * cr; if (wobPh >= 1.f) wobPh -= 1.f;
        if (--wobCount <= 0) { wobCount = (int)(sr / 16.f * 0.3f); wobTarget = rng.bi(); }
        wobCur += (wobTarget - wobCur) * 0.02f;
        const float vibCents = (p.vibrato + modWheel * 40.f) * std::sin(kTwoPi * vibPh);
        const float wobCents = p.wobble * (14.f * std::sin(kTwoPi * wobPh) + 10.f * wobCur);
        const float glob = bend + (vibCents + wobCents) / 100.f;
        const float res = std::min(p.reso, 0.985f);
        for (auto& w : v) {
            if (!w.active) continue;
            const float semis = w.note - 69.f + glob + w.drift * (p.wobble * 0.5f) / 100.f;
            const float f = 440.f * std::pow(2.f, semis / 12.f);
            w.dt1 = std::min(f / sr, 0.45f);
            w.dt2 = std::min(f * std::pow(2.f, (p.osc2Semi + p.detune / 100.f) / 12.f) / sr, 0.45f);
            w.dtSub = w.dt1 * 0.5f;
            if (p.engine == 1) { w.dt2 = std::min(w.dt1 * 4.0f, 0.45f); w.dtMod = std::min(w.dt1 * p.fmRatio, 0.45f); w.dt1 = std::min(f * std::pow(2.f, -p.detune / 2400.f) / sr, 0.45f); }
            float fc = p.cutoff * std::pow(2.f, p.envAmt * w.fenv * 6.f + p.keyTrack * (w.note - 60) / 12.f);
            fc = std::fmax(30.f, std::fmin(fc, sr * 0.45f));
            w.g = std::tan(3.14159265f * fc / sr);
            w.k = 2.f - 1.6f * res;
            w.a1 = 1.f / (1.f + w.g * (w.g + w.k)); w.a2 = w.g * w.a1; w.a3 = w.g * w.a2;
            w.gain = 0.16f * ((1.f - velSens) * 0.85f + velSens * w.vel);
        }
    }
public:
    float velSens = 0.7f;
};

} // namespace ec
