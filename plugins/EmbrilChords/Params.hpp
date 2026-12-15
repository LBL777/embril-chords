// Embril Chords — parameter list shared by DSP and UI.
#pragma once
#include "ChordTheory.hpp"

namespace ec {

enum Param : uint32_t {
    // chord engine
    pMode, pKey, pScale, pChordType, pChordSize, pVoicing, pInversion, pSmooth, pOctave,
    pBassMode, pBassLevel, pBassTone, pTypeKeys, pHold, pSplitNote,
    // performance
    pPlayMode, pStrumTime, pStrumDir, pArpRate, pArpPattern, pArpOctaves, pGate, pHumanize, pVelSens,
    // synth
    pEngine, pWave1, pWave2, pOsc2Semi, pDetune, pOscMix, pSub, pNoise,
    pCutoff, pReso, pEnvAmt, pKeyTrack,
    pAttack, pDecay, pSustain, pRelease,
    pFAttack, pFDecay, pFSustain, pFRelease,
    pFMRatio, pFMIndex, pFMDecay,
    pVibrato, pWobble, pDrive,
    // fx
    pChorus, pDelayTime, pDelayFB, pDelayMix, pReverbSize, pReverbMix, pVolume,
    // outputs (for the UI display)
    pOutRoot, pOutType, pOutBass, pOutMask0, pOutMask1, pOutMask2, pOutMask3, pOutMask4, pOutMask5, pOutMask6, pOutMask7,
    kParamCount
};

enum Flag : uint32_t { F_INT = 1, F_BOOL = 2, F_LOG = 4, F_OUT = 8 };

struct ParamSpec {
    const char* name; const char* symbol; const char* unit;
    float min, max, def; uint32_t flags;
    const char* const* labels; int nLabels;
};

#define EC_ENUM(arr, n) arr, n
static const char* const kOffOn[] = {"Off", "On"};

static const ParamSpec kParams[kParamCount] = {
    {"Chord Mode",   "mode",      "",   0, 2, 0, F_INT, EC_ENUM(kModes, 3)},
    {"Key",          "key",       "",   0, 11, 0, F_INT, EC_ENUM(kNoteNames, 12)},
    {"Scale",        "scale",     "",   0, kNumScales - 1, 0, F_INT, nullptr, 0},
    {"Chord Type",   "chordtype", "",   0, kNumChords - 1, 13, F_INT, nullptr, 0},
    {"Chord Size",   "chordsize", "",   0, kNumSizes - 1, 1, F_INT, nullptr, 0},
    {"Voicing",      "voicing",   "",   0, kNumVoicings - 1, 0, F_INT, EC_ENUM(kVoicings, kNumVoicings)},
    {"Inversion",    "inversion", "",  -6, 6, 0, F_INT, nullptr, 0},
    {"Smooth Voice Leading", "smooth", "", 0, 1, 1, F_BOOL, EC_ENUM(kOffOn, 2)},
    {"Octave",       "octave",    "",  -3, 3, 0, F_INT, nullptr, 0},
    {"Bass Mode",    "bassmode",  "",   0, 5, 1, F_INT, EC_ENUM(kBassModes, 6)},
    {"Bass Level",   "basslevel", "%",  0, 100, 55, 0, nullptr, 0},
    {"Bass Tone",    "basstone",  "%",  0, 100, 25, 0, nullptr, 0},
    {"Type Keys",    "typekeys",  "",   0, 1, 0, F_BOOL, EC_ENUM(kOffOn, 2)},
    {"Hold",         "hold",      "",   0, 1, 0, F_BOOL, EC_ENUM(kOffOn, 2)},
    {"Type Key Split","split",    "",  24, 72, 48, F_INT, nullptr, 0},

    {"Play Mode",    "playmode",  "",   0, 4, 0, F_INT, EC_ENUM(kPlayModes, 5)},
    {"Strum Time",   "strumtime", "ms", 2, 250, 35, F_LOG, nullptr, 0},
    {"Strum Direction","strumdir","",   0, 3, 0, F_INT, EC_ENUM(kStrumDirs, 4)},
    {"Arp Rate",     "arprate",   "",   0, 5, 3, F_INT, EC_ENUM(kArpRates, 6)},
    {"Arp Pattern",  "arppattern","",   0, 6, 0, F_INT, EC_ENUM(kArpPatterns, 7)},
    {"Arp Octaves",  "arpoct",    "",   1, 3, 1, F_INT, nullptr, 0},
    {"Gate",         "gate",      "%", 5, 100, 70, 0, nullptr, 0},
    {"Humanize",     "humanize",  "%", 0, 100, 10, 0, nullptr, 0},
    {"Velocity Sens","velsens",   "%", 0, 100, 70, 0, nullptr, 0},

    {"Engine",       "engine",    "",   0, 2, 0, F_INT, EC_ENUM(kEngines, 3)},
    {"Osc 1 Wave",   "wave1",     "",   0, 4, 0, F_INT, EC_ENUM(kWaves, 5)},
    {"Osc 2 Wave",   "wave2",     "",   0, 4, 0, F_INT, EC_ENUM(kWaves, 5)},
    {"Osc 2 Semi",   "osc2semi",  "st",-24, 24, 0, F_INT, nullptr, 0},
    {"Detune",       "detune",    "ct", 0, 50, 9, 0, nullptr, 0},
    {"Osc Mix",      "oscmix",    "%",  0, 100, 50, 0, nullptr, 0},
    {"Sub",          "sub",       "%",  0, 100, 15, 0, nullptr, 0},
    {"Noise",        "noise",     "%",  0, 100, 0, 0, nullptr, 0},
    {"Cutoff",       "cutoff",    "Hz", 40, 18000, 2400, F_LOG, nullptr, 0},
    {"Resonance",    "reso",      "%",  0, 100, 18, 0, nullptr, 0},
    {"Filter Env",   "envamt",    "%",-100, 100, 35, 0, nullptr, 0},
    {"Key Track",    "keytrack",  "%",  0, 100, 40, 0, nullptr, 0},
    {"Attack",       "attack",    "ms", 1, 5000, 12, F_LOG, nullptr, 0},
    {"Decay",        "decay",     "ms", 5, 8000, 600, F_LOG, nullptr, 0},
    {"Sustain",      "sustain",   "%",  0, 100, 70, 0, nullptr, 0},
    {"Release",      "release",   "ms", 5, 8000, 450, F_LOG, nullptr, 0},
    {"Filter Attack","fattack",   "ms", 1, 5000, 5, F_LOG, nullptr, 0},
    {"Filter Decay", "fdecay",    "ms", 5, 8000, 500, F_LOG, nullptr, 0},
    {"Filter Sustain","fsustain", "%",  0, 100, 30, 0, nullptr, 0},
    {"Filter Release","frelease", "ms", 5, 8000, 500, F_LOG, nullptr, 0},
    {"FM Ratio",     "fmratio",   "",   0.5f, 8, 1, 0, nullptr, 0},
    {"FM Amount",    "fmindex",   "",   0, 10, 2.5f, 0, nullptr, 0},
    {"FM Decay",     "fmdecay",   "ms", 20, 4000, 700, F_LOG, nullptr, 0},
    {"Vibrato",      "vibrato",   "ct", 0, 60, 0, 0, nullptr, 0},
    {"Tape Wobble",  "wobble",    "%",  0, 100, 12, 0, nullptr, 0},
    {"Drive",        "drive",     "%",  0, 100, 10, 0, nullptr, 0},

    {"Chorus",       "chorus",    "%",  0, 100, 35, 0, nullptr, 0},
    {"Delay Time",   "delaytime", "",   0, 5, 2, F_INT, EC_ENUM(kDelayTimes, 6)},
    {"Delay Feedback","delayfb",  "%",  0, 95, 35, 0, nullptr, 0},
    {"Delay Mix",    "delaymix",  "%",  0, 100, 12, 0, nullptr, 0},
    {"Reverb Size",  "revsize",   "%",  0, 100, 60, 0, nullptr, 0},
    {"Reverb Mix",   "revmix",    "%",  0, 100, 22, 0, nullptr, 0},
    {"Volume",       "volume",    "dB",-36, 6, -3, 0, nullptr, 0},

    {"Out Root",  "outroot",  "", -1, 11, -1, F_OUT | F_INT, nullptr, 0},
    {"Out Type",  "outtype",  "", -1, 127, -1, F_OUT | F_INT, nullptr, 0},
    {"Out Bass",  "outbass",  "", -1, 127, -1, F_OUT | F_INT, nullptr, 0},
    {"Out Mask 0","outmask0", "", 0, 4095, 0, F_OUT | F_INT, nullptr, 0},
    {"Out Mask 1","outmask1", "", 0, 4095, 0, F_OUT | F_INT, nullptr, 0},
    {"Out Mask 2","outmask2", "", 0, 4095, 0, F_OUT | F_INT, nullptr, 0},
    {"Out Mask 3","outmask3", "", 0, 4095, 0, F_OUT | F_INT, nullptr, 0},
    {"Out Mask 4","outmask4", "", 0, 4095, 0, F_OUT | F_INT, nullptr, 0},
    {"Out Mask 5","outmask5", "", 0, 4095, 0, F_OUT | F_INT, nullptr, 0},
    {"Out Mask 6","outmask6", "", 0, 4095, 0, F_OUT | F_INT, nullptr, 0},
    {"Out Mask 7","outmask7", "", 0, 4095, 0, F_OUT | F_INT, nullptr, 0},
};

} // namespace ec
