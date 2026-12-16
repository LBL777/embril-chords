// Embril 808 Lab — parameter list shared by DSP and UI.
#pragma once
#include <cstdint>

namespace e8 {

static const char* const kWaves[] = {"Sine", "Classic 808", "Triangle", "Round Square", "Soft Saw", "Hollow", "Growl", "Reese"};
static const char* const kClicks[] = {"Off", "Click", "Knock", "Snap", "Tick", "Thump"};
static const char* const kGlideModes[] = {"Legato glide", "Always glide", "Mono, no glide", "Poly"};
static const char* const kDriveTypes[] = {"Tube", "Tape", "Overdrive", "Hard Clip", "Fuzz", "Foldback", "Rectify", "Bitcrush", "Diode", "Rage", "Warm Sine"};
static const char* const kOffOn[] = {"Off", "On"};
static const char* const kSubOct[] = {"Same", "-1 Oct"};
static const char* const kNoteNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
static constexpr int kNumWaves = 8, kNumClicks = 6, kNumGlide = 4, kNumDrive = 11;

enum Param : uint32_t {
    // sound
    pWave, pShape, pOctave, pTune, pFine, pSub, pSubOct,
    // punch, tail, click
    pPunch, pPunchTime, pPunchCurve, pTailBend, pTailTime, pClick, pClickLevel, pClickTone,
    // amp envelope
    pAttack, pHold, pDecay, pSustain, pRelease, pVelocity,
    // glide
    pGlideMode, pGlideTime, pGlideCurve, pBendRange,
    // filter
    pCutoff, pReso, pFiltEnv, pFiltDecay,
    // drive
    pDriveType, pDrive, pDriveMix, pDriveTone, pBias, pKeepSub,
    // fx
    pLowCut, pEqLow, pEqMid, pEqMidFreq, pEqHigh, pComp, pWidth, pReverb, pRevSize, pClipper, pVolume,
    // outputs for the UI
    pOutPitch, pOutLevel, pOutGate,
    kParamCount
};

enum Flag : uint32_t { F_INT = 1, F_BOOL = 2, F_LOG = 4, F_OUT = 8 };

struct ParamSpec {
    const char* name; const char* symbol; const char* unit;
    float min, max, def; uint32_t flags;
    const char* const* labels; int nLabels;
};

static const ParamSpec kParams[kParamCount] = {
    {"Wave",          "wave",      "",   0, kNumWaves - 1, 1, F_INT, kWaves, kNumWaves},
    {"Shape",         "shape",     "%",  0, 100, 15, 0, nullptr, 0},
    {"Octave",        "octave",    "",  -3, 2, 0, F_INT, nullptr, 0},
    {"Tune",          "tune",      "st",-12, 12, 0, F_INT, nullptr, 0},
    {"Fine",          "fine",      "ct",-50, 50, 0, 0, nullptr, 0},
    {"Sub",           "sub",       "%",  0, 100, 0, 0, nullptr, 0},
    {"Sub Octave",    "suboct",    "",   0, 1, 0, F_INT, kSubOct, 2},

    {"Punch",         "punch",     "st", 0, 48, 14, 0, nullptr, 0},
    {"Punch Time",    "punchtime", "ms", 3, 300, 28, F_LOG, nullptr, 0},
    {"Punch Curve",   "punchcurve","%",  0, 100, 50, 0, nullptr, 0},
    {"Tail Bend",     "tailbend",  "st",-12, 12, -0.6f, 0, nullptr, 0},
    {"Tail Time",     "tailtime",  "ms", 100, 8000, 1500, F_LOG, nullptr, 0},
    {"Click",         "click",     "",   0, kNumClicks - 1, 2, F_INT, kClicks, kNumClicks},
    {"Click Level",   "clicklvl",  "%",  0, 100, 35, 0, nullptr, 0},
    {"Click Tone",    "clicktone", "%",  0, 100, 50, 0, nullptr, 0},

    {"Attack",        "attack",    "ms", 0.1f, 200, 1, F_LOG, nullptr, 0},
    {"Hold",          "hold",      "ms", 0, 1000, 60, 0, nullptr, 0},
    {"Decay",         "decay",     "ms", 30, 12000, 1800, F_LOG, nullptr, 0},
    {"Sustain",       "sustain",   "%",  0, 100, 0, 0, nullptr, 0},
    {"Release",       "release",   "ms", 5, 4000, 120, F_LOG, nullptr, 0},
    {"Velocity",      "velocity",  "%",  0, 100, 40, 0, nullptr, 0},

    {"Glide Mode",    "glidemode", "",   0, kNumGlide - 1, 0, F_INT, kGlideModes, kNumGlide},
    {"Glide Time",    "glidetime", "ms", 0, 2000, 90, 0, nullptr, 0},
    {"Glide Curve",   "glidecurve","%",  0, 100, 60, 0, nullptr, 0},
    {"Bend Range",    "bendrange", "st", 1, 24, 12, F_INT, nullptr, 0},

    {"Cutoff",        "cutoff",    "Hz", 40, 20000, 20000, F_LOG, nullptr, 0},
    {"Resonance",     "reso",      "%",  0, 100, 0, 0, nullptr, 0},
    {"Filter Env",    "filtenv",   "%", -100, 100, 0, 0, nullptr, 0},
    {"Filter Decay",  "filtdecay", "ms", 10, 4000, 300, F_LOG, nullptr, 0},

    {"Drive Type",    "drivetype", "",   0, kNumDrive - 1, 0, F_INT, kDriveTypes, kNumDrive},
    {"Drive",         "drive",     "%",  0, 100, 30, 0, nullptr, 0},
    {"Drive Mix",     "drivemix",  "%",  0, 100, 100, 0, nullptr, 0},
    {"Drive Tone",    "drivetone", "Hz", 400, 20000, 9000, F_LOG, nullptr, 0},
    {"Bias",          "bias",      "%",  0, 100, 10, 0, nullptr, 0},
    {"Keep Sub Clean","keepsub",   "Hz", 0, 250, 90, 0, nullptr, 0},

    {"Low Cut",       "lowcut",    "Hz", 10, 80, 25, 0, nullptr, 0},
    {"EQ Low",        "eqlow",     "dB",-12, 12, 0, 0, nullptr, 0},
    {"EQ Mid",        "eqmid",     "dB",-12, 12, 0, 0, nullptr, 0},
    {"EQ Mid Freq",   "eqmidfreq", "Hz", 150, 3000, 600, F_LOG, nullptr, 0},
    {"EQ High",       "eqhigh",    "dB",-12, 12, 0, 0, nullptr, 0},
    {"Compress",      "comp",      "%",  0, 100, 20, 0, nullptr, 0},
    {"Width",         "width",     "%",  0, 100, 0, 0, nullptr, 0},
    {"Reverb",        "reverb",    "%",  0, 100, 0, 0, nullptr, 0},
    {"Reverb Size",   "revsize",   "%",  0, 100, 40, 0, nullptr, 0},
    {"Clipper",       "clipper",   "",   0, 1, 1, F_BOOL, kOffOn, 2},
    {"Volume",        "volume",    "dB",-36, 6, -6, 0, nullptr, 0},

    {"Out Pitch",     "outpitch",  "", -1, 140, -1, F_OUT, nullptr, 0},
    {"Out Level",     "outlevel",  "dB",-90, 6, -90, F_OUT, nullptr, 0},
    {"Out Gate",      "outgate",   "",   0, 1, 0, F_OUT | F_INT, nullptr, 0},
};

} // namespace e8
