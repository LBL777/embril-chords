// Embril Chords — plugin window (Dear ImGui).
#include "DistrhoUI.hpp"
#include "Params.hpp"
#include "imgui-knobs.h"
#include <cstdio>
#include <cmath>
#include <string>
#include <ctime>

START_NAMESPACE_DISTRHO

using namespace ec;

// ---------------------------------------------------------------- presets
struct PV { int p; float v; };
struct Preset { const char* name; const PV* vals; int n; };
#define PRESET(nm, arr) { nm, arr, (int)(sizeof(arr) / sizeof(arr[0])) }

static const PV kP_Init[] = {{pChordType, 13}};
static const PV kP_TamePad[] = {{pEngine,0},{pWave1,0},{pWave2,0},{pDetune,14},{pSub,10},{pCutoff,1400},{pReso,20},{pEnvAmt,25},{pAttack,600},{pDecay,2000},{pSustain,85},{pRelease,1800},{pFAttack,900},{pChorus,70},{pWobble,35},{pReverbSize,85},{pReverbMix,40},{pChordType,29},{pVoicing,5},{pSmooth,1},{pDelayMix,10}};
static const PV kP_NeoSoul[] = {{pEngine,1},{pFMRatio,1},{pFMIndex,3},{pFMDecay,900},{pAttack,2},{pDecay,2500},{pSustain,35},{pRelease,400},{pCutoff,5000},{pEnvAmt,10},{pChorus,45},{pWobble,8},{pChordType,30},{pVoicing,2},{pBassMode,1},{pReverbMix,18}};
static const PV kP_LoFi[] = {{pEngine,1},{pFMIndex,2},{pFMDecay,500},{pCutoff,1800},{pWobble,70},{pDrive,25},{pChorus,30},{pDecay,1800},{pSustain,30},{pNoise,4},{pChordType,13},{pVoicing,2},{pReverbMix,25}};
static const PV kP_Harp[] = {{pPlayMode,3},{pStrumTime,45},{pEngine,0},{pWave1,2},{pWave2,3},{pOscMix,40},{pAttack,3},{pDecay,1600},{pSustain,0},{pRelease,1500},{pCutoff,3500},{pEnvAmt,20},{pChordType,37},{pReverbSize,90},{pReverbMix,45},{pDelayMix,20},{pBassMode,0}};
static const PV kP_Nylon[] = {{pPlayMode,1},{pStrumTime,28},{pWave1,0},{pWave2,1},{pOscMix,30},{pSub,0},{pCutoff,900},{pReso,10},{pEnvAmt,60},{pFAttack,1},{pFDecay,350},{pFSustain,0},{pAttack,1},{pDecay,1400},{pSustain,0},{pRelease,600},{pChordType,24},{pVoicing,6},{pBassMode,0},{pReverbMix,20},{pChorus,15}};
static const PV kP_GlassArp[] = {{pPlayMode,2},{pArpRate,3},{pArpPattern,2},{pArpOctaves,2},{pGate,50},{pEngine,1},{pFMRatio,3.5f},{pFMIndex,4},{pFMDecay,300},{pAttack,1},{pDecay,600},{pSustain,0},{pRelease,500},{pDelayMix,30},{pDelayFB,45},{pDelayTime,2},{pReverbMix,30},{pChordType,30},{pBassMode,1}};
static const PV kP_TrapBells[] = {{pMode,1},{pKey,9},{pScale,1},{pChordSize,1},{pPlayMode,2},{pArpRate,4},{pArpPattern,4},{pEngine,1},{pFMRatio,4},{pFMIndex,5},{pFMDecay,250},{pDecay,500},{pSustain,0},{pRelease,300},{pReverbMix,25},{pDelayMix,18},{pBassMode,2}};
static const PV kP_Gospel[] = {{pChordType,41},{pVoicing,6},{pEngine,2},{pAttack,5},{pDecay,100},{pSustain,100},{pRelease,120},{pCutoff,8000},{pEnvAmt,0},{pChorus,60},{pVibrato,12},{pDrive,30},{pSmooth,1},{pBassMode,1},{pReverbMix,15}};
static const PV kP_Detroit[] = {{pChordType,30},{pWave1,0},{pWave2,1},{pAttack,1},{pDecay,260},{pSustain,0},{pRelease,180},{pCutoff,700},{pReso,35},{pEnvAmt,70},{pFDecay,220},{pFSustain,0},{pDelayMix,30},{pDelayFB,50},{pDelayTime,2},{pReverbMix,18},{pBassMode,0},{pSmooth,0},{pVoicing,1}};
static const PV kP_Synthwave[] = {{pWave1,0},{pWave2,1},{pDetune,20},{pAttack,400},{pRelease,1500},{pCutoff,2200},{pReso,25},{pChorus,80},{pChordType,13},{pVoicing,5},{pReverbMix,35},{pDelayMix,18},{pDelayTime,3},{pBassMode,2},{pWobble,5}};
static const PV kP_Quartal[] = {{pChordType,53},{pVoicing,7},{pWave1,2},{pWave2,3},{pAttack,1200},{pDecay,3000},{pSustain,90},{pRelease,4000},{pCutoff,2000},{pReverbSize,100},{pReverbMix,60},{pDelayMix,25},{pChorus,50},{pWobble,25},{pBassMode,0}};
static const PV kP_SlopOrgan[] = {{pPlayMode,4},{pStrumTime,40},{pEngine,2},{pVibrato,18},{pChorus,40},{pDrive,40},{pAttack,3},{pSustain,100},{pRelease,100},{pChordType,12},{pBassMode,1},{pCutoff,7000},{pEnvAmt,0}};
static const PV kP_Highlife[] = {{pPlayMode,1},{pStrumDir,2},{pStrumTime,18},{pWave1,1},{pWave2,2},{pCutoff,1200},{pEnvAmt,55},{pFDecay,250},{pFSustain,5},{pAttack,1},{pDecay,500},{pSustain,0},{pRelease,250},{pChordType,0},{pVoicing,1},{pBassMode,1},{pReverbMix,12}};
static const PV kP_DarkCinema[] = {{pMode,1},{pKey,2},{pScale,2},{pChordSize,2},{pOctave,-1},{pDetune,18},{pAttack,800},{pRelease,3000},{pCutoff,900},{pReso,30},{pEnvAmt,30},{pReverbSize,95},{pReverbMix,45},{pBassMode,2},{pChorus,30}};
static const PV kP_EasyMode[] = {{pMode,2},{pKey,0},{pScale,0},{pChordSize,1},{pSmooth,1},{pEngine,1},{pFMIndex,3},{pFMDecay,900},{pDecay,2500},{pSustain,35},{pRelease,400},{pCutoff,5000},{pEnvAmt,10},{pChorus,45},{pBassMode,1}};
static const PV kP_Sunshine[] = {{pChordType,26},{pWave1,1},{pWave2,0},{pDetune,12},{pWobble,60},{pChorus,75},{pDrive,30},{pCutoff,2600},{pAttack,30},{pRelease,900},{pReverbMix,30},{pSmooth,1},{pBassMode,1}};
static const PV kP_JazzDrop2[] = {{pEngine,1},{pFMIndex,1.5f},{pChordType,13},{pVoicing,2},{pSmooth,1},{pBassMode,1},{pReverbMix,15},{pChorus,20},{pDecay,3000},{pSustain,25}};

static const Preset kPresets[] = {
    PRESET("Init: Warm Keys", kP_Init), PRESET("Tape Pad", kP_TamePad), PRESET("Neo Soul EP", kP_NeoSoul),
    PRESET("Lo-Fi Tape Keys", kP_LoFi), PRESET("Dream Harp", kP_Harp), PRESET("Strummed Nylon", kP_Nylon),
    PRESET("Glass Arp", kP_GlassArp), PRESET("Trap Minor Bells", kP_TrapBells), PRESET("Gospel Organ", kP_Gospel),
    PRESET("Detroit Stab", kP_Detroit), PRESET("Synthwave Pad", kP_Synthwave), PRESET("Ambient Quartal", kP_Quartal),
    PRESET("Sloppy Organ", kP_SlopOrgan), PRESET("Highlife Pluck", kP_Highlife), PRESET("Dark Cinema (D harm. minor)", kP_DarkCinema),
    PRESET("Easy Mode: white keys", kP_EasyMode), PRESET("Psych Sunshine", kP_Sunshine), PRESET("Jazz Drop 2", kP_JazzDrop2),
};
static constexpr int kNumPresets = sizeof(kPresets) / sizeof(kPresets[0]);

// ---------------------------------------------------------------- colours
static const ImU32 cBg = IM_COL32(20, 18, 24, 255), cPanel = IM_COL32(30, 27, 35, 255), cAccent = IM_COL32(255, 181, 71, 255),
                   cTeal = IM_COL32(95, 212, 196, 255), cInk = IM_COL32(237, 230, 218, 255), cMute = IM_COL32(150, 140, 160, 255);
static ImVec4 v4(ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); }

static const char* const kRoman[7] = {"I", "II", "III", "IV", "V", "VI", "VII"};

class EmbrilChordsUI : public UI
{
public:
    EmbrilChordsUI() : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT)
    {
        for (uint32_t i = 0; i < kParamCount; ++i) fV[i] = kParams[i].def;
        const double scale = getScaleFactor();
        if (d_isNotEqual(scale, 1.0)) setSize((uint)(DISTRHO_UI_DEFAULT_WIDTH * scale), (uint)(DISTRHO_UI_DEFAULT_HEIGHT * scale));
        setGeometryConstraints((uint)(980 * scale), (uint)(680 * scale), false, false);
        setFontSize(14.f);
    }

protected:
    void parameterChanged(uint32_t index, float value) override
    {
        if (index < kParamCount) { fV[index] = value; repaint(); }
    }

    void onImGuiDisplay() override
    {
        if (!fStyled) applyStyle();
        const float W = (float)getWidth(), H = (float)getHeight();
        S = ImGui::GetFontSize() / 14.f;
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(W, H));
        ImGui::Begin("EmbrilChords", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollbar);
        header();
        keyboard();
        ImGui::Spacing();

        const float colH = ImGui::GetContentRegionAvail().y;
        const float avail = ImGui::GetContentRegionAvail().x;
        const float wA = avail * 0.37f, wB = avail * 0.245f, wC = avail - wA - wB - 16 * S;

        ImGui::BeginChild("chords", ImVec2(wA, colH), ImGuiChildFlags_Borders); chordPanel(); ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("perform", ImVec2(wB, colH), ImGuiChildFlags_Borders); performPanel(); ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("sound", ImVec2(wC, colH), ImGuiChildFlags_Borders); soundPanel(); ImGui::EndChild();
        ImGui::End();
    }

private:
    float fV[kParamCount];
    float S = 1.f;
    bool fStyled = false;
    int fPreset = 0;
    int fMouseNote = -1;
    int fPadNote = -1;
    uint32_t fSeed = (uint32_t)std::time(nullptr) * 2654435761u + 12345u;

    float rnd() { fSeed ^= fSeed << 13; fSeed ^= fSeed >> 17; fSeed ^= fSeed << 5; return (fSeed >> 8) * (1.0f / 16777216.0f); }
    int rndi(int lo, int hi) { return lo + (int)(rnd() * (hi - lo + 1)) % (hi - lo + 1); }
    float rndf(float lo, float hi) { return lo + rnd() * (hi - lo); }
    float rndlog(float lo, float hi) { return lo * std::pow(hi / lo, rnd()); }
    template <size_t N> int pick(const int (&a)[N]) { return a[rndi(0, (int)N - 1)]; }

    // Chord shuffle: new chord colour, voicing and bass. Keeps your mode, key and scale.
    void shuffleChords()
    {
        if (iv(pMode) == 0 || rnd() < 0.5f) set(pChordType, (float)rndi(0, kNumChords - 1));
        if (iv(pMode) != 0) { static const int sizes[] = {0, 1, 1, 2, 2, 3, 4, 5, 6, 7, 8, 9, 12}; set(pChordSize, (float)pick(sizes)); }
        set(pVoicing, (float)rndi(0, kNumVoicings - 1));
        set(pInversion, (float)rndi(-2, 2));
        static const int bass[] = {0, 1, 1, 2, 3, 4, 5};
        set(pBassMode, (float)pick(bass));
        set(pSmooth, rnd() < 0.7f ? 1.f : 0.f);
    }

    // Sound shuffle: a new random patch, kept in musical ranges. Leaves Volume alone.
    void shuffleSound()
    {
        const int eng = rnd() < 0.5f ? 0 : (rnd() < 0.7f ? 1 : 2);
        set(pEngine, (float)eng);
        set(pWave1, (float)rndi(0, 4)); set(pWave2, (float)rndi(0, 4));
        static const int semis[] = {0, 0, 0, 12, -12, 7, 5, 19};
        set(pOsc2Semi, (float)pick(semis));
        set(pDetune, rndf(0, 25)); set(pOscMix, rndf(20, 80)); set(pSub, rndf(0, 40)); set(pNoise, rnd() < 0.7f ? 0.f : rndf(0, 8));
        static const int ratios[] = {1, 1, 2, 3, 4, 5, 7};
        set(pFMRatio, (float)pick(ratios) + (rnd() < 0.2f ? 0.5f : 0.f));
        set(pFMIndex, rndf(0.5f, 6)); set(pFMDecay, rndlog(150, 2500));
        set(pCutoff, rndlog(350, 9000)); set(pReso, rndf(0, 55)); set(pEnvAmt, rndf(-20, 80)); set(pKeyTrack, rndf(0, 80));
        set(pFAttack, rndlog(1, 1500)); set(pFDecay, rndlog(80, 3000)); set(pFSustain, rndf(0, 80)); set(pFRelease, rndlog(80, 3000));
        const bool pluck = rnd() < 0.4f;
        set(pAttack, pluck ? rndlog(1, 15) : rndlog(1, 1500));
        set(pDecay, rndlog(150, 4000)); set(pSustain, pluck ? rndf(0, 25) : rndf(30, 100)); set(pRelease, rndlog(80, 3000));
        set(pVibrato, rnd() < 0.7f ? 0.f : rndf(3, 15)); set(pWobble, rndf(0, 60)); set(pDrive, rndf(0, 40));
        set(pChorus, rndf(0, 80)); set(pDelayTime, (float)rndi(0, 5)); set(pDelayFB, rndf(10, 60)); set(pDelayMix, rnd() < 0.3f ? 0.f : rndf(5, 30));
        set(pReverbSize, rndf(20, 95)); set(pReverbMix, rndf(5, 50));
        fPreset = -1;
    }

    // Section title with a button on the right. Returns true when the button is clicked.
    bool sectionButton(const char* t, const char* btn)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, v4(cAccent)); ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted(t); ImGui::PopStyleColor();
        const float bw = ImGui::CalcTextSize(btn).x + ImGui::GetStyle().FramePadding.x * 2;
        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - bw);
        ImGui::PushID(t);
        ImGui::PushStyleColor(ImGuiCol_Button, v4(IM_COL32(95, 212, 196, 40))); ImGui::PushStyleColor(ImGuiCol_Text, v4(cTeal));
        const bool r = ImGui::Button(btn);
        ImGui::PopStyleColor(2);
        ImGui::PopID();
        ImGui::Separator();
        return r;
    }

    // ---------------------------------------------------------- helpers
    void applyStyle()
    {
        fStyled = true;
        ImGuiStyle& st = ImGui::GetStyle();
        st.WindowRounding = 0; st.ChildRounding = 8; st.FrameRounding = 6; st.GrabRounding = 6; st.PopupRounding = 6;
        st.FramePadding = ImVec2(6, 4); st.ItemSpacing = ImVec2(6, 6); st.WindowPadding = ImVec2(12, 10);
        ImVec4* c = st.Colors;
        c[ImGuiCol_WindowBg] = v4(cBg); c[ImGuiCol_ChildBg] = v4(cPanel); c[ImGuiCol_PopupBg] = v4(IM_COL32(36, 32, 42, 255));
        c[ImGuiCol_Border] = v4(IM_COL32(55, 50, 62, 255)); c[ImGuiCol_Text] = v4(cInk); c[ImGuiCol_TextDisabled] = v4(cMute);
        c[ImGuiCol_FrameBg] = v4(IM_COL32(44, 40, 51, 255)); c[ImGuiCol_FrameBgHovered] = v4(IM_COL32(58, 52, 66, 255)); c[ImGuiCol_FrameBgActive] = v4(IM_COL32(70, 62, 80, 255));
        c[ImGuiCol_Button] = v4(IM_COL32(44, 40, 51, 255)); c[ImGuiCol_ButtonHovered] = v4(IM_COL32(64, 57, 74, 255)); c[ImGuiCol_ButtonActive] = v4(IM_COL32(200, 140, 55, 255));
        c[ImGuiCol_Header] = v4(IM_COL32(64, 57, 74, 255)); c[ImGuiCol_HeaderHovered] = v4(IM_COL32(80, 70, 92, 255)); c[ImGuiCol_HeaderActive] = v4(cAccent);
        c[ImGuiCol_CheckMark] = v4(cAccent); c[ImGuiCol_SliderGrab] = v4(cAccent); c[ImGuiCol_SliderGrabActive] = v4(cAccent);
        c[ImGuiCol_Separator] = v4(IM_COL32(60, 54, 68, 255));
    }

    int iv(Param p) const { return (int)std::lround(fV[p]); }
    float remainingX() const { return ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x - ImGui::GetItemRectMax().x - ImGui::GetStyle().ItemSpacing.x; }

    void set(uint32_t p, float v)
    {
        fV[p] = v; editParameter(p, true); setParameterValue(p, v); editParameter(p, false);
    }

    void section(const char* t)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, v4(cAccent));
        ImGui::SeparatorText(t);
        ImGui::PopStyleColor();
    }

    void fmtVal(uint32_t p, float v, char* buf, size_t n)
    {
        const ParamSpec& s = kParams[p];
        if (s.labels && s.nLabels) { std::snprintf(buf, n, "%s", s.labels[clampi((int)std::lround(v - s.min), 0, s.nLabels - 1)]); return; }
        const char* u = s.unit;
        if (!std::strcmp(u, "ms")) { if (v >= 1000) std::snprintf(buf, n, "%.2f s", v / 1000.f); else std::snprintf(buf, n, "%.0f ms", v); return; }
        if (!std::strcmp(u, "Hz")) { if (v >= 1000) std::snprintf(buf, n, "%.1fk", v / 1000.f); else std::snprintf(buf, n, "%.0f Hz", v); return; }
        if (!std::strcmp(u, "%")) { std::snprintf(buf, n, "%.0f%%", v); return; }
        if (!std::strcmp(u, "dB")) { std::snprintf(buf, n, "%.1f dB", v); return; }
        if (!std::strcmp(u, "ct")) { std::snprintf(buf, n, "%.0f ct", v); return; }
        if (s.flags & F_INT) { std::snprintf(buf, n, "%s%d%s%s", (s.min < 0 && v > 0) ? "+" : "", (int)std::lround(v), *u ? " " : "", u); return; }
        std::snprintf(buf, n, "%.2f%s%s", v, *u ? " " : "", u);
    }

    // knob with label above and value below
    void knob(uint32_t p, const char* label, bool sameLine = true)
    {
        const ParamSpec& s = kParams[p];
        const float size = 36.f * S, w = 60.f * S;
        if (sameLine && remainingX() > w) ImGui::SameLine();
        ImGui::BeginGroup();
        const float x0 = ImGui::GetCursorPosX();
        auto centered = [&](const char* t, ImU32 col) { const float tw = ImGui::CalcTextSize(t).x; ImGui::SetCursorPosX(x0 + std::fmax(0.f, (w - tw) * 0.5f)); ImGui::PushStyleColor(ImGuiCol_Text, v4(col)); ImGui::TextUnformatted(t); ImGui::PopStyleColor(); };
        centered(label, cMute);
        ImGui::SetCursorPosX(x0 + (w - size) * 0.5f);
        char id[32]; std::snprintf(id, sizeof(id), "##k%u", p);
        const ImGuiKnobFlags fl = ImGuiKnobFlags_NoTitle | ImGuiKnobFlags_NoInput;
        bool changed = false;
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, v4(cAccent)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, v4(cAccent)); ImGui::PushStyleColor(ImGuiCol_Button, v4(IM_COL32(230, 160, 60, 255)));
        if (s.flags & F_LOG) {
            float t = std::log(fV[p] / s.min) / std::log(s.max / s.min);
            if (ImGuiKnobs::Knob(id, &t, 0.f, 1.f, 0.004f, "", ImGuiKnobVariant_WiperDot, size, fl)) { fV[p] = s.min * std::pow(s.max / s.min, t); changed = true; }
        } else if (s.flags & (F_INT | F_BOOL)) {
            int x = (int)std::lround(fV[p]);
            if (ImGuiKnobs::KnobInt(id, &x, (int)s.min, (int)s.max, 0.08f, "", ImGuiKnobVariant_WiperDot, size, fl)) { fV[p] = (float)x; changed = true; }
        } else {
            float x = fV[p];
            if (ImGuiKnobs::Knob(id, &x, s.min, s.max, (s.max - s.min) / 250.f, "", ImGuiKnobVariant_WiperDot, size, fl)) { fV[p] = x; changed = true; }
        }
        ImGui::PopStyleColor(3);
        if (ImGui::IsItemActivated()) editParameter(p, true);
        if (changed) setParameterValue(p, fV[p]);
        if (ImGui::IsItemDeactivated()) editParameter(p, false);
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) set(p, s.def);
        char buf[48]; fmtVal(p, fV[p], buf, sizeof(buf));
        centered(buf, cInk);
        ImGui::Dummy(ImVec2(w, 1));
        ImGui::EndGroup();
    }

    void combo2(uint32_t p1, const char* l1, const char* const* i1, int n1, float w1,
                uint32_t p2, const char* l2, const char* const* i2, int n2, float w2)
    {
        const float x0 = ImGui::GetCursorPosX();
        ImGui::PushStyleColor(ImGuiCol_Text, v4(cMute));
        ImGui::TextUnformatted(l1); ImGui::SameLine(x0 + w1 + ImGui::GetStyle().ItemSpacing.x); ImGui::TextUnformatted(l2);
        ImGui::PopStyleColor();
        combo(p1, nullptr, i1, n1, w1); ImGui::SameLine(); combo(p2, nullptr, i2, n2, w2);
    }

    void combo(uint32_t p, const char* label, const char* const* items, int n, float width)
    {
        ImGui::BeginGroup();
        if (label) { ImGui::PushStyleColor(ImGuiCol_Text, v4(cMute)); ImGui::TextUnformatted(label); ImGui::PopStyleColor(); }
        ImGui::SetNextItemWidth(width);
        int cur = clampi((int)std::lround(fV[p] - kParams[p].min), 0, n - 1);
        char id[32]; std::snprintf(id, sizeof(id), "##c%u", p);
        if (ImGui::BeginCombo(id, items[cur], ImGuiComboFlags_HeightLarge)) {
            for (int i = 0; i < n; ++i) { const bool sel = i == cur; if (ImGui::Selectable(items[i], sel)) set(p, kParams[p].min + i); if (sel) ImGui::SetItemDefaultFocus(); }
            ImGui::EndCombo();
        }
        ImGui::EndGroup();
    }

    bool pill(const char* label, bool on, float w = 0)
    {
        if (on) { ImGui::PushStyleColor(ImGuiCol_Button, v4(cAccent)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, v4(IM_COL32(255, 200, 110, 255))); ImGui::PushStyleColor(ImGuiCol_Text, v4(IM_COL32(25, 20, 28, 255))); }
        const bool r = ImGui::Button(label, ImVec2(w, 0));
        if (on) ImGui::PopStyleColor(3);
        return r;
    }
    void segmented(uint32_t p, const char* const* labels, int n, float totalW)
    {
        const float w = (totalW - (n - 1) * ImGui::GetStyle().ItemSpacing.x) / n;
        for (int i = 0; i < n; ++i) { if (i) ImGui::SameLine(); ImGui::PushID((int)p * 100 + i); if (pill(labels[i], iv((Param)p) == i, w)) set(p, (float)i); ImGui::PopID(); }
    }
    void toggle(uint32_t p, const char* label)
    {
        bool b = fV[p] > 0.5f;
        if (ImGui::Checkbox(label, &b)) set(p, b ? 1.f : 0.f);
    }

    std::string chordName(int root, int type, int bass)
    {
        if (root < 0) return "";
        std::string s = kNoteNames[root];
        s += type >= 0 ? kChords[type].suffix : "";
        if (bass >= 0 && (bass % 12) != root && iv(pBassMode) != 0) { s += "/"; s += kNoteNames[bass % 12]; }
        return s;
    }

    // ---------------------------------------------------------- header
    void header()
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        ImGui::SetWindowFontScale(1.9f);
        ImGui::PushStyleColor(ImGuiCol_Text, v4(cAccent)); ImGui::TextUnformatted("EMBRIL"); ImGui::PopStyleColor();
        ImGui::SameLine(); ImGui::TextUnformatted("CHORDS");
        ImGui::SetWindowFontScale(1.f);
        ImGui::SameLine(0, 30 * S);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 6 * S);
        if (ImGui::ArrowButton("##prev", ImGuiDir_Left)) loadPreset(fPreset < 0 ? 0 : (fPreset + kNumPresets - 1) % kNumPresets);
        ImGui::SameLine(); ImGui::SetNextItemWidth(230 * S);
        if (ImGui::BeginCombo("##preset", fPreset < 0 ? "Shuffled sound" : kPresets[fPreset].name, ImGuiComboFlags_HeightLarge)) {
            for (int i = 0; i < kNumPresets; ++i) if (ImGui::Selectable(kPresets[i].name, i == fPreset)) loadPreset(i);
            ImGui::EndCombo();
        }
        ImGui::SameLine(); if (ImGui::ArrowButton("##next", ImGuiDir_Right)) loadPreset(fPreset < 0 ? 0 : (fPreset + 1) % kNumPresets);
        ImGui::SameLine(); if (ImGui::Button("Panic")) { sendAllOff(); }

        // current chord, big, right side
        const int root = iv(pOutRoot), type = iv(pOutType), bass = iv(pOutBass);
        std::string name = chordName(root, type, bass);
        if (root >= 0 && type < 0) {
            name = std::string(kNoteNames[root]) + " (";
            bool first = true;
            for (int k = 0; k < 8; ++k) { const int m = iv((Param)(pOutMask0 + k)); for (int b = 0; b < 12; ++b) if (m & (1 << b)) { if (!first) name += " "; name += kNoteNames[b]; first = false; } }
            name += ")";
        }
        const float big = 2.4f;
        ImGui::SetWindowFontScale(big);
        const char* show = name.empty() ? "play a key" : name.c_str();
        const float tw = ImGui::CalcTextSize(show).x;
        ImGui::SetWindowFontScale(1.f);
        const float right = ImGui::GetWindowPos().x + ImGui::GetWindowWidth() - 18 * S;
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * big, ImVec2(right - tw, p0.y - 2 * S), name.empty() ? cMute : cInk, show);
        ImGui::Spacing();
    }

    void sendAllOff()
    {
        if (fMouseNote >= 0) { sendNote(0, (uint8_t)fMouseNote, 0); fMouseNote = -1; }
        if (fPadNote >= 0) { sendNote(0, (uint8_t)fPadNote, 0); fPadNote = -1; }
        const float h = fV[pHold];
        if (h > 0.5f) { set(pHold, 0.f); set(pHold, h); }
    }

    void loadPreset(int i)
    {
        fPreset = i;
        for (uint32_t p = 0; p < kParamCount; ++p) {
            if (kParams[p].flags & F_OUT) continue;
            float v = kParams[p].def;
            for (int k = 0; k < kPresets[i].n; ++k) if ((uint32_t)kPresets[i].vals[k].p == p) v = kPresets[i].vals[k].v;
            if (v != fV[p]) set(p, v);
        }
    }

    // ---------------------------------------------------------- keyboard
    void keyboard()
    {
        static const int lo = 24, hi = 107;               // C0..B6 (MIDI 24..107)
        static const bool black[12] = {0,1,0,1,0,0,1,0,1,0,1,0};
        int whites = 0; for (int n = lo; n <= hi; ++n) if (!black[n % 12]) ++whites;
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        const float W = ImGui::GetContentRegionAvail().x, H = 86 * S, ww = W / whites, bw = ww * 0.62f, bh = H * 0.6f;
        ImGui::InvisibleButton("##kbd", ImVec2(W, H));
        const bool active = ImGui::IsItemActive();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        bool lit[128] = {false};
        for (int k = 0; k < 8; ++k) { const int m = iv((Param)(pOutMask0 + k)); for (int b = 0; b < 12; ++b) if (m & (1 << b)) lit[24 + k * 12 + b] = true; }
        const int bass = iv(pOutBass);
        const bool typeKeys = fV[pTypeKeys] > 0.5f; const int split = iv(pSplitNote);

        float x[128];
        int wi = 0;
        for (int n = lo; n <= hi; ++n) if (!black[n % 12]) { x[n] = p0.x + wi * ww; ++wi; }
        for (int n = lo; n <= hi; ++n) if (black[n % 12]) x[n] = x[n - 1] + ww - bw * 0.5f;

        const ImVec2 mp = ImGui::GetIO().MousePos;
        int hover = -1;
        if (mp.y >= p0.y && mp.y <= p0.y + H && mp.x >= p0.x && mp.x <= p0.x + W) {
            if (mp.y <= p0.y + bh) for (int n = lo; n <= hi; ++n) if (black[n % 12] && mp.x >= x[n] && mp.x <= x[n] + bw) hover = n;
            if (hover < 0) for (int n = lo; n <= hi; ++n) if (!black[n % 12] && mp.x >= x[n] && mp.x < x[n] + ww) hover = n;
        }
        for (int n = lo; n <= hi; ++n) if (!black[n % 12]) {
            ImU32 col = IM_COL32(236, 230, 222, 255);
            if (typeKeys && n < split) col = IM_COL32(190, 184, 200, 255);
            if (lit[n]) col = cAccent;
            if (n == bass) col = cTeal;
            dl->AddRectFilled(ImVec2(x[n] + 1, p0.y), ImVec2(x[n] + ww - 1, p0.y + H), col, 4 * S, ImDrawFlags_RoundCornersBottom);
            if (n % 12 == 0) { char b[8]; std::snprintf(b, sizeof(b), "C%d", n / 12 - 1); dl->AddText(ImVec2(x[n] + 4 * S, p0.y + H - 17 * S), IM_COL32(120, 112, 128, 255), b); }
        }
        for (int n = lo; n <= hi; ++n) if (black[n % 12]) {
            ImU32 col = IM_COL32(32, 28, 38, 255);
            if (typeKeys && n < split) col = IM_COL32(70, 64, 82, 255);
            if (lit[n]) col = IM_COL32(220, 140, 40, 255);
            if (n == bass) col = IM_COL32(60, 170, 155, 255);
            dl->AddRectFilled(ImVec2(x[n], p0.y), ImVec2(x[n] + bw, p0.y + bh), col, 3 * S, ImDrawFlags_RoundCornersBottom);
        }
        // play from the on-screen keyboard
        if (active && hover >= 0 && hover != fMouseNote) {
            if (fMouseNote >= 0) sendNote(0, (uint8_t)fMouseNote, 0);
            fMouseNote = hover; sendNote(0, (uint8_t)hover, 100);
        }
        if (!active && fMouseNote >= 0) { sendNote(0, (uint8_t)fMouseNote, 0); fMouseNote = -1; }
    }

    // ---------------------------------------------------------- chord panel
    void chordPanel()
    {
        const float avail = ImGui::GetContentRegionAvail().x;
        if (sectionButton("CHORDS", "Shuffle")) shuffleChords();
        segmented(pMode, kModes, 3, avail);
        const int mode = iv(pMode);
        ImGui::PushStyleColor(ImGuiCol_Text, v4(cMute));
        ImGui::TextWrapped("%s", mode == 0 ? "Every key plays the chord type you pick below, rooted on that key."
                                 : mode == 1 ? "Keys snap to the scale and play chords that fit the key."
                                             : "White keys play the scale's chords (C = I, D = II ...). Black keys play the Free chord type.");
        ImGui::PopStyleColor();

        const float half = (avail - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        static const char* scaleNames[kNumScales]; for (int i = 0; i < kNumScales; ++i) scaleNames[i] = kScales[i].name;
        combo2(pKey, "Key", kNoteNames, 12, half * 0.45f, pScale, "Scale", scaleNames, kNumScales, half * 1.55f);

        if (mode != 0) {
            section("CHORD SIZE");
            const float bw = (ImGui::GetContentRegionAvail().x - 4 * ImGui::GetStyle().ItemSpacing.x) / 5.f;
            for (int i = 0; i < kNumSizes; ++i) {
                if (i && remainingX() >= bw - 1) ImGui::SameLine();
                ImGui::PushID(1000 + i);
                if (pill(kSizes[i].name, iv(pChordSize) == i, bw)) set(pChordSize, (float)i);
                ImGui::PopID();
            }
            section("CHORDS IN KEY  (click to hear)");
            pads();
        }
        if (mode != 1) {
            section(mode == 0 ? "CHORD TYPE" : "BLACK-KEY CHORD TYPE");
            chordGrid();
        }
    }

    void pads()
    {
        const int key = iv(pKey), scale = iv(pScale), size = iv(pChordSize), mode = iv(pMode);
        const ScaleDef& sc = kScales[clampi(scale, 0, kNumScales - 1)];
        static const int whiteOff[7] = {0, 2, 4, 5, 7, 9, 11};
        const int n = mode == 2 ? std::min(7, sc.n) : sc.n;
        const float bw = (ImGui::GetContentRegionAvail().x - (4 - 1) * ImGui::GetStyle().ItemSpacing.x) / 4;
        for (int d = 0; d < n; ++d) {
            int ivs[12]; int rootOff; const int cnt = buildDiatonic(scale, d, size, ivs, rootOff);
            const int t = matchChord(ivs, cnt);
            const int rootPc = (key + rootOff) % 12;
            char label[64];
            std::snprintf(label, sizeof(label), "%s\n%s%s", d < 7 ? kRoman[d] : "VIII", kNoteNames[rootPc], t >= 0 ? kChords[t].suffix : " *");
            if (d % 4) ImGui::SameLine();
            ImGui::PushID(2000 + d);
            ImGui::Button(label, ImVec2(bw, 44 * S));
            const int trig = mode == 2 ? 60 + whiteOff[d] : 60 + key + sc.st[d];
            if (ImGui::IsItemActivated()) { if (fPadNote >= 0) sendNote(0, (uint8_t)fPadNote, 0); fPadNote = trig; sendNote(0, (uint8_t)trig, 100); }
            if (ImGui::IsItemDeactivated() && fPadNote == trig) { sendNote(0, (uint8_t)trig, 0); fPadNote = -1; }
            ImGui::PopID();
        }
    }

    void chordGrid()
    {
        const char* group = nullptr;
        const float bw = (ImGui::GetContentRegionAvail().x - 5 * ImGui::GetStyle().ItemSpacing.x) / 6.f;
        for (int i = 0; i < kNumChords; ++i) {
            if (!group || std::strcmp(group, kChords[i].group)) {
                group = kChords[i].group;
                ImGui::PushStyleColor(ImGuiCol_Text, v4(cMute)); ImGui::TextUnformatted(group); ImGui::PopStyleColor();
            } else if (remainingX() >= bw - 1) ImGui::SameLine();
            ImGui::PushID(3000 + i);
            if (pill(kChords[i].label, iv(pChordType) == i, bw)) set(pChordType, (float)i);
            ImGui::PopID();
        }
    }

    // ---------------------------------------------------------- perform panel
    void performPanel()
    {
        const float avail = ImGui::GetContentRegionAvail().x;
        section("VOICING");
        combo2(pVoicing, "Voicing", kVoicings, kNumVoicings, avail * 0.5f, pBassMode, "Bass note", kBassModes, 6, avail * 0.5f - ImGui::GetStyle().ItemSpacing.x);
        knob(pInversion, "Inversion", false); knob(pOctave, "Octave"); knob(pBassLevel, "Bass Lvl"); knob(pBassTone, "Bass Tone");
        toggle(pSmooth, "Smooth voice leading");
        if (fV[pSmooth] > 0.5f) { ImGui::SameLine(); ImGui::TextDisabled("(auto)"); }
        toggle(pHold, "Hold / latch"); ImGui::SameLine(); toggle(pTypeKeys, "Type keys");
        if (fV[pTypeKeys] > 0.5f) {
            knob(pSplitNote, "Split", false);
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Text, v4(cMute));
            ImGui::TextWrapped("Keys below the split pick the chord type: C Maj, C# min, D 7, Eb maj7, E m7, F dim, F# m9, G maj9, Ab 9, A sus2, Bb sus4, B 13.");
            ImGui::PopStyleColor();
        }

        section("PERFORM");
        segmented(pPlayMode, kPlayModes, 5, avail);
        const int pm = iv(pPlayMode);
        if (pm == 2) {
            combo2(pArpRate, "Rate", kArpRates, 6, avail * 0.36f, pArpPattern, "Pattern", kArpPatterns, 7, avail * 0.6f);
            knob(pArpOctaves, "Octaves", false); knob(pGate, "Gate");
        } else if (pm != 0) {
            knob(pStrumTime, pm == 3 ? "Harp speed" : pm == 4 ? "Looseness" : "Strum time", false);
            if (pm == 1) { ImGui::SameLine(); combo(pStrumDir, "Direction", kStrumDirs, 4, avail * 0.45f); }
        }
        knob(pHumanize, "Humanize", pm == 0 ? false : true); knob(pVelSens, "Vel Sens");

        section("TIPS");
        ImGui::PushStyleColor(ImGuiCol_Text, v4(cMute));
        ImGui::TextWrapped("Play one key = one chord. Click the keyboard above to try it without a controller.");
        ImGui::TextWrapped("Double-click any knob to reset it. Sustain pedal holds chords. Mod wheel adds vibrato.");
        ImGui::TextWrapped("Chord notes also go out as MIDI (channel 1, bass on 2) for DAWs that can record plugin MIDI.");
        ImGui::PopStyleColor();
    }

    // ---------------------------------------------------------- sound panel
    void soundPanel()
    {
        const float avail = ImGui::GetContentRegionAvail().x;
        const float half = (avail - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
        if (sectionButton("SOUND", "Shuffle")) shuffleSound();
        segmented(pEngine, kEngines, 3, avail);
        const int eng = iv(pEngine);
        if (eng == 0) {
            combo2(pWave1, "Osc 1", kWaves, 5, half, pWave2, "Osc 2", kWaves, 5, half);
            knob(pOsc2Semi, "Osc2 Semi", false); knob(pDetune, "Detune"); knob(pOscMix, "Osc Mix"); knob(pSub, "Sub"); knob(pNoise, "Noise");
        } else if (eng == 1) {
            ImGui::TextDisabled("Two-operator FM electric piano / bells");
            knob(pFMRatio, "FM Ratio", false); knob(pFMIndex, "FM Amt"); knob(pFMDecay, "FM Decay"); knob(pDetune, "Detune"); knob(pSub, "Sub"); knob(pNoise, "Noise");
        } else {
            combo(pWave2, "Extra layer", kWaves, 5, half);
            ImGui::SameLine(); knob(pOscMix, "Layer Mix", false); knob(pNoise, "Noise");
        }
        section("FILTER");
        knob(pCutoff, "Cutoff", false); knob(pReso, "Reso"); knob(pEnvAmt, "Env Amt"); knob(pKeyTrack, "Key Trk"); knob(pDrive, "Drive");
        knob(pFAttack, "F Attack", false); knob(pFDecay, "F Decay"); knob(pFSustain, "F Sustain"); knob(pFRelease, "F Release");
        section("AMP");
        knob(pAttack, "Attack", false); knob(pDecay, "Decay"); knob(pSustain, "Sustain"); knob(pRelease, "Release"); knob(pVibrato, "Vibrato"); knob(pWobble, "Wobble");
        section("FX");
        knob(pChorus, "Chorus", false); knob(pDelayFB, "Delay FB"); knob(pDelayMix, "Delay Mix"); knob(pReverbSize, "Rev Size"); knob(pReverbMix, "Rev Mix"); knob(pVolume, "Volume");
        ImGui::PushStyleColor(ImGuiCol_Text, v4(cMute)); ImGui::AlignTextToFramePadding(); ImGui::TextUnformatted("Delay time"); ImGui::PopStyleColor();
        ImGui::SameLine(); combo(pDelayTime, nullptr, kDelayTimes, 6, 90 * S);
    }

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EmbrilChordsUI)
};

UI* createUI() { return new EmbrilChordsUI(); }

END_NAMESPACE_DISTRHO
