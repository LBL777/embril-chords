// Embril Chords — chord, scale and voicing tables + voicing engine.
// Shared by the DSP and the UI (header-only, no allocations).
#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace ec {

static constexpr int kMaxChordNotes = 12;

struct ChordDef {
    const char* group;   // UI section
    const char* label;   // button text
    const char* suffix;  // appended to root name, e.g. "maj9"
    int n;
    int iv[8];           // semitones above root
};

// 64 chord types. Order = parameter value. Don't reorder (breaks saved sessions); append only.
static const ChordDef kChords[] = {
    // Triads
    {"Triads", "Maj",     "",        3, {0,4,7}},
    {"Triads", "Min",     "m",       3, {0,3,7}},
    {"Triads", "Dim",     "dim",     3, {0,3,6}},
    {"Triads", "Aug",     "aug",     3, {0,4,8}},
    {"Triads", "Sus2",    "sus2",    3, {0,2,7}},
    {"Triads", "Sus4",    "sus4",    3, {0,5,7}},
    {"Triads", "5",       "5",       3, {0,7,12}},
    {"Triads", "add2",    "add2",    4, {0,2,4,7}},
    {"Triads", "m add2",  "m(add2)", 4, {0,2,3,7}},
    {"Triads", "add4",    "add4",    4, {0,4,5,7}},
    // Sixths & sevenths
    {"6ths & 7ths", "6",       "6",       4, {0,4,7,9}},
    {"6ths & 7ths", "m6",      "m6",      4, {0,3,7,9}},
    {"6ths & 7ths", "7",       "7",       4, {0,4,7,10}},
    {"6ths & 7ths", "Maj7",    "maj7",    4, {0,4,7,11}},
    {"6ths & 7ths", "m7",      "m7",      4, {0,3,7,10}},
    {"6ths & 7ths", "mMaj7",   "m(maj7)", 4, {0,3,7,11}},
    {"6ths & 7ths", "m7b5",    "m7b5",    4, {0,3,6,10}},
    {"6ths & 7ths", "dim7",    "dim7",    4, {0,3,6,9}},
    {"6ths & 7ths", "7#5",     "7#5",     4, {0,4,8,10}},
    {"6ths & 7ths", "Maj7#5",  "maj7#5",  4, {0,4,8,11}},
    {"6ths & 7ths", "7sus4",   "7sus4",   4, {0,5,7,10}},
    {"6ths & 7ths", "7sus2",   "7sus2",   4, {0,2,7,10}},
    {"6ths & 7ths", "Maj7sus2","maj7sus2",4, {0,2,7,11}},
    {"6ths & 7ths", "dimMaj7", "dim(maj7)",4,{0,3,6,11}},
    // Ninths & adds
    {"9ths & adds", "add9",    "add9",    4, {0,4,7,14}},
    {"9ths & adds", "m add9",  "m(add9)", 4, {0,3,7,14}},
    {"9ths & adds", "6/9",     "6/9",     5, {0,4,7,9,14}},
    {"9ths & adds", "m6/9",    "m6/9",    5, {0,3,7,9,14}},
    {"9ths & adds", "9",       "9",       5, {0,4,7,10,14}},
    {"9ths & adds", "Maj9",    "maj9",    5, {0,4,7,11,14}},
    {"9ths & adds", "m9",      "m9",      5, {0,3,7,10,14}},
    {"9ths & adds", "mMaj9",   "m(maj9)", 5, {0,3,7,11,14}},
    {"9ths & adds", "9sus4",   "9sus4",   5, {0,5,7,10,14}},
    {"9ths & adds", "add11",   "add11",   4, {0,4,7,17}},
    {"9ths & adds", "m7add11", "m7(add11)",5,{0,3,7,10,17}},
    // Elevenths & thirteenths
    {"11ths & 13ths", "11",       "11",       5, {0,7,10,14,17}},
    {"11ths & 13ths", "m11",      "m11",      6, {0,3,7,10,14,17}},
    {"11ths & 13ths", "Maj7#11",  "maj7#11",  5, {0,4,7,11,18}},
    {"11ths & 13ths", "Maj9#11",  "maj9#11",  6, {0,4,7,11,14,18}},
    {"11ths & 13ths", "13",       "13",       6, {0,4,7,10,14,21}},
    {"11ths & 13ths", "m13",      "m13",      6, {0,3,7,10,14,21}},
    {"11ths & 13ths", "Maj13",    "maj13",    6, {0,4,7,11,14,21}},
    {"11ths & 13ths", "13sus4",   "13sus4",   6, {0,5,7,10,14,21}},
    {"11ths & 13ths", "13#11",    "13#11",    6, {0,4,10,14,18,21}},
    // Altered dominants
    {"Altered", "7b9",     "7b9",     5, {0,4,7,10,13}},
    {"Altered", "7#9",     "7#9",     5, {0,4,7,10,15}},
    {"Altered", "7#11",    "7#11",    5, {0,4,7,10,18}},
    {"Altered", "7b5",     "7b5",     4, {0,4,6,10}},
    {"Altered", "7b13",    "7b13",    5, {0,4,7,10,20}},
    {"Altered", "7b9b13",  "7b9b13",  5, {0,4,10,13,20}},
    {"Altered", "7alt",    "7alt",    6, {0,4,10,13,15,20}},
    {"Altered", "13b9",    "13b9",    6, {0,4,10,13,17,21}},
    {"Altered", "susb9",   "sus(b9)", 5, {0,5,7,10,13}},
    // Color & exotic
    {"Color & exotic", "Quartal",   "(quartal)",   4, {0,5,10,15}},
    {"Color & exotic", "Quartal 5", "(quartal 5)", 5, {0,5,10,15,20}},
    {"Color & exotic", "So What",   "(So What)",   5, {0,5,10,15,19}},
    {"Color & exotic", "Quintal",   "(quintal)",   4, {0,7,14,21}},
    {"Color & exotic", "Barron",    "m11(Barron)", 6, {0,7,14,15,22,29}},
    {"Color & exotic", "Mystic",    "(mystic)",    6, {0,6,10,16,21,26}},
    {"Color & exotic", "Elektra",   "(Elektra)",   5, {0,7,9,13,16}},
    {"Color & exotic", "Dream",     "(dream)",     4, {0,5,6,7}},
    {"Color & exotic", "Petrushka", "(Petrushka)", 6, {0,1,4,6,7,10}},
    {"Color & exotic", "Lydian",    "(lydian)",    5, {0,4,7,14,18}},
    {"Color & exotic", "Cluster",   "(cluster)",   4, {0,1,2,7}},
};
static constexpr int kNumChords = sizeof(kChords) / sizeof(kChords[0]);

struct ScaleDef { const char* name; int n; int st[8]; };
static const ScaleDef kScales[] = {
    {"Major (Ionian)",   7, {0,2,4,5,7,9,11}},
    {"Natural Minor",    7, {0,2,3,5,7,8,10}},
    {"Harmonic Minor",   7, {0,2,3,5,7,8,11}},
    {"Melodic Minor",    7, {0,2,3,5,7,9,11}},
    {"Dorian",           7, {0,2,3,5,7,9,10}},
    {"Phrygian",         7, {0,1,3,5,7,8,10}},
    {"Lydian",           7, {0,2,4,6,7,9,11}},
    {"Mixolydian",       7, {0,2,4,5,7,9,10}},
    {"Locrian",          7, {0,1,3,5,6,8,10}},
    {"Phrygian Dominant",7, {0,1,4,5,7,8,10}},
    {"Lydian Dominant",  7, {0,2,4,6,7,9,10}},
    {"Harmonic Major",   7, {0,2,4,5,7,8,11}},
    {"Hungarian Minor",  7, {0,2,3,6,7,8,11}},
    {"Double Harmonic",  7, {0,1,4,5,7,8,11}},
    {"Neapolitan Minor", 7, {0,1,3,5,7,8,11}},
    {"Dorian #4",        7, {0,2,3,6,7,9,10}},
    {"Major Pentatonic", 5, {0,2,4,7,9}},
    {"Minor Pentatonic", 5, {0,3,5,7,10}},
    {"Blues",            6, {0,3,5,6,7,10}},
    {"Hirajoshi",        5, {0,2,3,7,8}},
    {"In Sen",           5, {0,1,5,7,10}},
    {"Whole Tone",       6, {0,2,4,6,8,10}},
    {"Diminished (H-W)", 8, {0,1,3,4,6,7,9,10}},
};
static constexpr int kNumScales = sizeof(kScales) / sizeof(kScales[0]);

// Chord shapes built from scale steps (In Key / Degrees modes)
struct SizeDef { const char* name; int n; int steps[7]; };
static const SizeDef kSizes[] = {
    {"Triad",       3, {0,2,4}},
    {"7th",         4, {0,2,4,6}},
    {"9th",         5, {0,2,4,6,8}},
    {"11th",        6, {0,2,4,6,8,10}},
    {"13th",        7, {0,2,4,6,8,10,12}},
    {"Sus2",        3, {0,1,4}},
    {"Sus4",        3, {0,3,4}},
    {"7sus4",       4, {0,3,4,6}},
    {"6th",         4, {0,2,4,5}},
    {"add9",        4, {0,2,4,8}},
    {"7 no 5",      3, {0,2,6}},
    {"Power",       3, {0,4,7}},
    {"Quartal",     4, {0,3,6,9}},
    {"Shell 3-7",   3, {0,2,6}},
};
static constexpr int kNumSizes = sizeof(kSizes) / sizeof(kSizes[0]);

static const char* const kVoicings[] = {"Natural", "Close", "Drop 2", "Drop 3", "Drop 2+4", "Open", "Wide", "Spread 2 oct"};
static constexpr int kNumVoicings = 8;

static const char* const kNoteNames[12] = {"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
static const char* const kModes[] = {"Free", "In Key", "Degrees"};
static const char* const kBassModes[] = {"Off", "Root", "Root low", "Fifth", "Lowest note", "Slash (inversion)"};
static const char* const kPlayModes[] = {"Chord", "Strum", "Arp", "Harp", "Slop"};
static const char* const kStrumDirs[] = {"Up", "Down", "Alternate", "Random"};
static const char* const kArpRates[] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
static const float kArpRateBeats[] = {1.f, 0.5f, 1.f/3.f, 0.25f, 1.f/6.f, 0.125f};
static const char* const kArpPatterns[] = {"Up", "Down", "Up-Down", "Down-Up", "Random", "Converge", "Bass + chord"};
static const char* const kEngines[] = {"Analog", "FM Keys", "Organ"};
static const char* const kWaves[] = {"Saw", "Square", "Triangle", "Sine", "Pulse 25%"};
static const char* const kDelayTimes[] = {"1/16", "1/8", "1/8 dot", "1/4", "1/4 dot", "1/2"};
static const float kDelayBeats[] = {0.25f, 0.5f, 0.75f, 1.f, 1.5f, 2.f};

// 12 chord types reachable from the "type keys" (low octave), by pitch class C..B
static const int kTypeKeyChords[12] = {0, 1, 12, 13, 14, 2, 30, 29, 28, 4, 5, 39};
static const int kTypeKeySizes[12]  = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12};

inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

inline void sortNotes(int* a, int n) {
    for (int i = 1; i < n; ++i) { int x = a[i], j = i - 1; while (j >= 0 && a[j] > x) { a[j + 1] = a[j]; --j; } a[j + 1] = x; }
}
inline int dedupe(int* a, int n) {
    sortNotes(a, n);
    int m = 0;
    for (int i = 0; i < n; ++i) if (m == 0 || a[m - 1] != a[i]) a[m++] = a[i];
    return m;
}

// Build intervals (relative to root) from scale steps.
inline int buildDiatonic(int scale, int degree, int size, int* outIv, int& outRootOffset) {
    const ScaleDef& s = kScales[clampi(scale, 0, kNumScales - 1)];
    const SizeDef& z = kSizes[clampi(size, 0, kNumSizes - 1)];
    auto stepToSemi = [&](int step) { int o = step >= 0 ? step / s.n : -((-step + s.n - 1) / s.n); int i = step - o * s.n; return s.st[i] + 12 * o; };
    outRootOffset = stepToSemi(degree);
    for (int i = 0; i < z.n; ++i) outIv[i] = stepToSemi(degree + z.steps[i]) - outRootOffset;
    return z.n;
}

// Apply voicing style to absolute notes (sorted in, sorted out). Returns count.
inline int applyVoicing(int* notes, int n, int style) {
    if (n <= 1) return n;
    sortNotes(notes, n);
    if (style == 0) return n;                       // Natural
    // Close position: fold everything into one octave above the lowest note
    const int base = notes[0];
    for (int i = 1; i < n; ++i) { while (notes[i] - base >= 12) notes[i] -= 12; }
    n = dedupe(notes, n);
    switch (style) {
    case 1: break;                                  // Close
    case 2: if (n >= 3) notes[n - 2] -= 12; break;  // Drop 2
    case 3: if (n >= 4) notes[n - 3] -= 12; break;  // Drop 3
    case 4: if (n >= 4) { notes[n - 2] -= 12; notes[n - 4] -= 12; } break; // Drop 2+4
    case 5: for (int i = 1; i < n; i += 2) notes[i] += 12; break;         // Open
    case 6: notes[0] -= 12; if (n >= 3) notes[n - 1] += 12; break;        // Wide
    case 7: for (int i = 0; i < n; ++i) notes[i] += 12 * ((i * 3) / n) - 12; break; // Spread over ~2 octaves
    }
    return dedupe(notes, n);
}

// Orchid-style voicing walk: +1 moves the lowest note up an octave, -1 moves the highest down.
inline void walk(int* notes, int n, int steps) {
    for (int s = 0; s < steps; ++s) { sortNotes(notes, n); notes[0] += 12; }
    for (int s = 0; s < -steps; ++s) { sortNotes(notes, n); notes[n - 1] -= 12; }
    sortNotes(notes, n);
}

inline float centerOf(const int* a, int n) { float c = 0; for (int i = 0; i < n; ++i) c += a[i]; return n ? c / n : 60.f; }

// Name a chord: try to match the interval set against the table.
inline int matchChord(const int* iv, int n) {
    int mask = 0; for (int i = 0; i < n; ++i) mask |= 1 << (((iv[i] % 12) + 12) % 12);
    for (int c = 0; c < kNumChords; ++c) {
        int m = 0; for (int i = 0; i < kChords[c].n; ++i) m |= 1 << (kChords[c].iv[i] % 12);
        if (m == mask) return c;
    }
    return -1;
}

} // namespace ec
