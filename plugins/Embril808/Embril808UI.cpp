// Embril 808 Lab — plugin window (Dear ImGui).
#include "DistrhoUI.hpp"
#include "Params808.hpp"
#include "imgui-knobs.h"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <ctime>
#include <string>
#include <functional>

START_NAMESPACE_DISTRHO
using namespace e8;

static inline int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

// ---------------------------------------------------------------- presets
struct PV { int p; float v; };
struct Preset { const char* name; const PV* vals; int n; };
#define PRESET(nm, arr) { nm, arr, (int)(sizeof(arr) / sizeof(arr[0])) }

static const PV P_Classic[] = {{pWave,1},{pPunch,14},{pDecay,1800},{pDriveType,0},{pDrive,25}};
static const PV P_TrapBoom[] = {{pWave,1},{pPunch,18},{pPunchTime,30},{pDecay,2600},{pDriveType,1},{pDrive,45},{pKeepSub,90},{pClick,2},{pClickLevel,40},{pComp,35},{pTailBend,-0.8f}};
static const PV P_DrillSlide[] = {{pWave,0},{pPunch,12},{pDecay,3500},{pSustain,30},{pGlideMode,0},{pGlideTime,140},{pGlideCurve,70},{pDriveType,3},{pDrive,40},{pDriveMix,70},{pKeepSub,100},{pClick,1},{pClickLevel,30}};
static const PV P_Growl[] = {{pWave,6},{pShape,45},{pPunch,20},{pDecay,2400},{pDriveType,9},{pDrive,55},{pDriveTone,6000},{pKeepSub,110},{pWidth,25},{pComp,40}};
static const PV P_RageFuzz[] = {{pWave,4},{pShape,30},{pPunch,24},{pDecay,2000},{pDriveType,4},{pDrive,75},{pDriveMix,85},{pDriveTone,7000},{pKeepSub,120},{pWidth,30},{pComp,50},{pEqMid,3},{pEqMidFreq,900}};
static const PV P_CleanSub[] = {{pWave,0},{pShape,0},{pPunch,8},{pDecay,3000},{pDrive,0},{pDriveMix,0},{pClick,0},{pComp,10}};
static const PV P_LongTail[] = {{pWave,1},{pPunch,12},{pHold,200},{pDecay,8000},{pTailBend,-1.5f},{pTailTime,5000},{pDriveType,0},{pDrive,30}};
static const PV P_ShortPunch[] = {{pWave,1},{pPunch,26},{pPunchTime,18},{pHold,0},{pDecay,420},{pClick,5},{pClickLevel,55},{pDriveType,2},{pDrive,40},{pComp,40}};
static const PV P_Memphis[] = {{pWave,2},{pShape,25},{pPunch,10},{pDecay,1500},{pDriveType,1},{pDrive,55},{pCutoff,1800},{pReso,20},{pEqHigh,-4},{pTailBend,-2}};
static const PV P_Plugg[] = {{pWave,0},{pShape,10},{pPunch,6},{pPunchTime,40},{pDecay,2200},{pDriveType,10},{pDrive,30},{pReverb,12},{pWidth,15},{pGlideMode,1},{pGlideTime,60}};
static const PV P_Detroit[] = {{pWave,3},{pShape,20},{pPunch,16},{pDecay,1400},{pCutoff,900},{pReso,35},{pFiltEnv,40},{pFiltDecay,250},{pDriveType,3},{pDrive,50},{pKeepSub,80}};
static const PV P_Reese[] = {{pWave,7},{pPunch,8},{pDecay,4000},{pSustain,60},{pCutoff,1400},{pReso,15},{pDriveType,0},{pDrive,35},{pWidth,40},{pKeepSub,120},{pGlideMode,0},{pGlideTime,180}};
static const PV P_LoFiTape[] = {{pWave,1},{pPunch,10},{pDecay,2000},{pDriveType,1},{pDrive,60},{pCutoff,2500},{pEqHigh,-6},{pBias,30},{pReverb,8},{pComp,30}};
static const PV P_HardClip[] = {{pWave,1},{pPunch,20},{pDecay,2200},{pDriveType,3},{pDrive,70},{pDriveMix,100},{pKeepSub,0},{pComp,20},{pClick,2},{pClickLevel,45}};
static const PV P_Foldback[] = {{pWave,0},{pPunch,16},{pDecay,2000},{pDriveType,5},{pDrive,45},{pDriveMix,60},{pDriveTone,8000},{pKeepSub,110},{pWidth,20}};
static const PV P_Crushed[] = {{pWave,2},{pPunch,12},{pDecay,1800},{pDriveType,7},{pDrive,60},{pDriveMix,50},{pKeepSub,120},{pDriveTone,9000}};
static const PV P_Diode[] = {{pWave,1},{pPunch,15},{pDecay,2300},{pDriveType,8},{pDrive,60},{pBias,40},{pKeepSub,90},{pComp,35}};
static const PV P_OctaveGrit[] = {{pWave,0},{pPunch,14},{pDecay,2100},{pDriveType,6},{pDrive,50},{pDriveMix,55},{pKeepSub,100},{pEqMid,2},{pEqMidFreq,1200}};
static const PV P_Knocker[] = {{pWave,1},{pPunch,32},{pPunchTime,22},{pPunchCurve,80},{pDecay,1600},{pClick,2},{pClickLevel,70},{pClickTone,70},{pDriveType,2},{pDrive,45},{pComp,55}};
static const PV P_SubDrop[] = {{pWave,0},{pPunch,10},{pDecay,4000},{pTailBend,-7},{pTailTime,2500},{pDriveType,0},{pDrive,25}};
static const PV P_RiseUp[] = {{pWave,1},{pPunch,8},{pDecay,3000},{pTailBend,5},{pTailTime,2000},{pDriveType,1},{pDrive,40}};
static const PV P_Pad808[] = {{pWave,5},{pShape,20},{pAttack,40},{pDecay,6000},{pSustain,70},{pRelease,900},{pDriveType,0},{pDrive,20},{pWidth,45},{pReverb,22},{pRevSize,70}};
static const PV P_Thump[] = {{pWave,1},{pPunch,22},{pDecay,1200},{pClick,5},{pClickLevel,65},{pSub,40},{pSubOct,1},{pDriveType,0},{pDrive,35},{pComp,45}};
static const PV P_UKDrill[] = {{pWave,0},{pPunch,10},{pDecay,5000},{pSustain,40},{pGlideMode,0},{pGlideTime,220},{pGlideCurve,30},{pDriveType,0},{pDrive,35},{pKeepSub,90},{pClick,1},{pClickLevel,25},{pTailBend,-0.5f}};

static const Preset kPresets[] = {
    PRESET("Classic 808", P_Classic), PRESET("Trap Boom", P_TrapBoom), PRESET("Drill Slide", P_DrillSlide), PRESET("UK Drill Glide", P_UKDrill),
    PRESET("Growl", P_Growl), PRESET("Rage Fuzz", P_RageFuzz), PRESET("Clean Sub", P_CleanSub), PRESET("Long Tail", P_LongTail),
    PRESET("Short Punch", P_ShortPunch), PRESET("Knocker", P_Knocker), PRESET("Memphis Dirt", P_Memphis), PRESET("Plugg Soft", P_Plugg),
    PRESET("Detroit Squelch", P_Detroit), PRESET("Reese 808", P_Reese), PRESET("Lo-Fi Tape", P_LoFiTape), PRESET("Hard Clipped", P_HardClip),
    PRESET("Foldback", P_Foldback), PRESET("Crushed", P_Crushed), PRESET("Diode Bite", P_Diode), PRESET("Octave Grit", P_OctaveGrit),
    PRESET("Sub Drop", P_SubDrop), PRESET("Rise Up", P_RiseUp), PRESET("808 Pad", P_Pad808), PRESET("Thump + Sub", P_Thump),
};
static constexpr int kNumPresets = sizeof(kPresets) / sizeof(kPresets[0]);

static const ImU32 cBg = IM_COL32(16, 14, 19, 255), cPanel = IM_COL32(26, 23, 31, 255), cAccent = IM_COL32(255, 181, 71, 255),
                   cTeal = IM_COL32(95, 212, 196, 255), cRed = IM_COL32(255, 96, 86, 255), cInk = IM_COL32(239, 233, 223, 255), cMute = IM_COL32(150, 140, 160, 255);
static ImVec4 v4(ImU32 c) { return ImGui::ColorConvertU32ToFloat4(c); }

class Embril808UI : public UI
{
public:
    Embril808UI() : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT)
    {
        for (uint32_t i = 0; i < kParamCount; ++i) fV[i] = kParams[i].def;
        const double scale = getScaleFactor();
        if (d_isNotEqual(scale, 1.0)) setSize((uint)(DISTRHO_UI_DEFAULT_WIDTH * scale), (uint)(DISTRHO_UI_DEFAULT_HEIGHT * scale));
        setGeometryConstraints((uint)(1000 * scale), (uint)(700 * scale), false, false);
        setFontSize(14.f);
    }

protected:
    void parameterChanged(uint32_t index, float value) override { if (index < kParamCount) { fV[index] = value; repaint(); } }

    void onImGuiDisplay() override
    {
        if (!fStyled) applyStyle();
        const float W = (float)getWidth(), H = (float)getHeight();
        S = ImGui::GetFontSize() / 14.f;
        ImGui::SetNextWindowPos(ImVec2(0, 0)); ImGui::SetNextWindowSize(ImVec2(W, H));
        ImGui::Begin("Embril808", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollbar);
        header();
        visual();
        const float kbH = 70 * S;
        const float colH = ImGui::GetContentRegionAvail().y - kbH - ImGui::GetStyle().ItemSpacing.y;
        const float avail = ImGui::GetContentRegionAvail().x, gap = ImGui::GetStyle().ItemSpacing.x;
        const float cw = (avail - gap * 4) / 5.f;
        ImGui::BeginChild("c1", ImVec2(cw, colH), ImGuiChildFlags_Borders); soundPanel(); ImGui::EndChild(); ImGui::SameLine();
        ImGui::BeginChild("c2", ImVec2(cw, colH), ImGuiChildFlags_Borders); punchPanel(); ImGui::EndChild(); ImGui::SameLine();
        ImGui::BeginChild("c3", ImVec2(cw, colH), ImGuiChildFlags_Borders); envPanel(); ImGui::EndChild(); ImGui::SameLine();
        ImGui::BeginChild("c4", ImVec2(cw, colH), ImGuiChildFlags_Borders); drivePanel(); ImGui::EndChild(); ImGui::SameLine();
        ImGui::BeginChild("c5", ImVec2(cw, colH), ImGuiChildFlags_Borders); fxPanel(); ImGui::EndChild();
        keyboard(kbH);
        ImGui::End();
    }

private:
    float fV[kParamCount];
    float S = 1.f; bool fStyled = false;
    int fPreset = 0; bool fCustom = false;
    int fMouseNote = -1;
    uint32_t fSeed = (uint32_t)std::time(nullptr) * 2654435761u + 777u;

    // ---------------------------------------------------------- helpers
    void applyStyle()
    {
        fStyled = true; ImGuiStyle& st = ImGui::GetStyle();
        st.WindowRounding = 0; st.ChildRounding = 10; st.FrameRounding = 7; st.GrabRounding = 7; st.PopupRounding = 7;
        st.FramePadding = ImVec2(6, 4); st.ItemSpacing = ImVec2(6, 6); st.WindowPadding = ImVec2(10, 8);
        ImVec4* c = st.Colors;
        c[ImGuiCol_WindowBg] = v4(cBg); c[ImGuiCol_ChildBg] = v4(cPanel); c[ImGuiCol_PopupBg] = v4(IM_COL32(34, 30, 40, 255));
        c[ImGuiCol_Border] = v4(IM_COL32(52, 47, 60, 255)); c[ImGuiCol_Text] = v4(cInk); c[ImGuiCol_TextDisabled] = v4(cMute);
        c[ImGuiCol_FrameBg] = v4(IM_COL32(42, 38, 49, 255)); c[ImGuiCol_FrameBgHovered] = v4(IM_COL32(56, 50, 64, 255)); c[ImGuiCol_FrameBgActive] = v4(IM_COL32(68, 60, 78, 255));
        c[ImGuiCol_Button] = v4(IM_COL32(42, 38, 49, 255)); c[ImGuiCol_ButtonHovered] = v4(IM_COL32(62, 55, 72, 255)); c[ImGuiCol_ButtonActive] = v4(IM_COL32(200, 140, 55, 255));
        c[ImGuiCol_Header] = v4(IM_COL32(62, 55, 72, 255)); c[ImGuiCol_HeaderHovered] = v4(IM_COL32(78, 68, 90, 255)); c[ImGuiCol_HeaderActive] = v4(cAccent);
        c[ImGuiCol_CheckMark] = v4(cAccent); c[ImGuiCol_Separator] = v4(IM_COL32(60, 54, 68, 255));
    }
    int iv(Param p) const { return (int)std::lround(fV[p]); }
    float remainingX() const { return ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x - ImGui::GetItemRectMax().x - ImGui::GetStyle().ItemSpacing.x; }
    void set(uint32_t p, float v)
    {
        const ParamSpec& s = kParams[p];
        if (v < s.min) v = s.min;
        if (v > s.max) v = s.max;
        if (s.flags & (F_INT | F_BOOL)) v = std::round(v);
        fV[p] = v; editParameter(p, true); setParameterValue(p, v); editParameter(p, false);
    }
    void section(const char* t) { ImGui::PushStyleColor(ImGuiCol_Text, v4(cAccent)); ImGui::SeparatorText(t); ImGui::PopStyleColor(); }

    void fmtVal(uint32_t p, float v, char* buf, size_t n)
    {
        const ParamSpec& s = kParams[p]; const char* u = s.unit;
        if (s.labels && s.nLabels) { std::snprintf(buf, n, "%s", s.labels[clampi((int)std::lround(v - s.min), 0, s.nLabels - 1)]); return; }
        if (!std::strcmp(u, "ms")) { if (v >= 1000) std::snprintf(buf, n, "%.2f s", v / 1000.f); else std::snprintf(buf, n, v < 10 ? "%.1f ms" : "%.0f ms", v); return; }
        if (!std::strcmp(u, "Hz")) { if (p == pKeepSub && v < 1) { std::snprintf(buf, n, "Off"); return; } if (v >= 1000) std::snprintf(buf, n, "%.1fk", v / 1000.f); else std::snprintf(buf, n, "%.0f Hz", v); return; }
        if (!std::strcmp(u, "%")) { std::snprintf(buf, n, "%.0f%%", v); return; }
        if (!std::strcmp(u, "dB")) { std::snprintf(buf, n, "%+.1f dB", v); return; }
        if (!std::strcmp(u, "st")) { std::snprintf(buf, n, (s.flags & F_INT) ? "%+.0f st" : "%+.1f st", v); return; }
        if (!std::strcmp(u, "ct")) { std::snprintf(buf, n, "%+.0f ct", v); return; }
        std::snprintf(buf, n, (s.flags & F_INT) ? "%+.0f" : "%.2f", v);
    }

    void knob(uint32_t p, const char* label, bool sameLine = true)
    {
        const ParamSpec& s = kParams[p];
        const float size = 34.f * S, w = 58.f * S;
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
            const float mn = s.min > 0 ? s.min : 0.1f;
            float t = std::log(std::fmax(fV[p], mn) / mn) / std::log(s.max / mn);
            if (ImGuiKnobs::Knob(id, &t, 0.f, 1.f, 0.004f, "", ImGuiKnobVariant_WiperDot, size, fl)) { fV[p] = mn * std::pow(s.max / mn, t); changed = true; }
        } else if (s.flags & (F_INT | F_BOOL)) {
            int x = (int)std::lround(fV[p]);
            if (ImGuiKnobs::KnobInt(id, &x, (int)s.min, (int)s.max, 0.06f, "", ImGuiKnobVariant_WiperDot, size, fl)) { fV[p] = (float)x; changed = true; }
        } else {
            float x = fV[p];
            if (ImGuiKnobs::Knob(id, &x, s.min, s.max, (s.max - s.min) / 250.f, "", ImGuiKnobVariant_WiperDot, size, fl)) { fV[p] = x; changed = true; }
        }
        ImGui::PopStyleColor(3);
        if (ImGui::IsItemActivated()) editParameter(p, true);
        if (changed) { setParameterValue(p, fV[p]); fCustom = true; }
        if (ImGui::IsItemDeactivated()) editParameter(p, false);
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) set(p, s.def);
        char buf[48]; fmtVal(p, fV[p], buf, sizeof(buf)); centered(buf, cInk);
        ImGui::Dummy(ImVec2(w, 1)); ImGui::EndGroup();
    }
    bool pill(const char* label, bool on, float w = 0, float h = 0)
    {
        if (on) { ImGui::PushStyleColor(ImGuiCol_Button, v4(cAccent)); ImGui::PushStyleColor(ImGuiCol_ButtonHovered, v4(IM_COL32(255, 200, 110, 255))); ImGui::PushStyleColor(ImGuiCol_Text, v4(IM_COL32(25, 20, 28, 255))); }
        const bool r = ImGui::Button(label, ImVec2(w, h));
        if (on) ImGui::PopStyleColor(3);
        return r;
    }
    void grid(uint32_t p, const char* const* labels, int n, int cols)
    {
        const float bw = (ImGui::GetContentRegionAvail().x - (cols - 1) * ImGui::GetStyle().ItemSpacing.x) / cols;
        for (int i = 0; i < n; ++i) {
            if (i % cols) ImGui::SameLine();
            ImGui::PushID((int)p * 100 + i);
            if (pill(labels[i], iv((Param)p) == i, bw)) { set(p, (float)i); fCustom = true; }
            ImGui::PopID();
        }
    }

    // ---------------------------------------------------------- random helpers (shuffles)
    float rnd() { fSeed ^= fSeed << 13; fSeed ^= fSeed >> 17; fSeed ^= fSeed << 5; return (fSeed >> 8) * (1.0f / 16777216.0f); }
    float rf(float a, float b) { return a + rnd() * (b - a); }
    float rlog(float a, float b) { return a * std::pow(b / a, rnd()); }
    int ri(int a, int b) { return a + (int)(rnd() * (b - a + 1)) % (b - a + 1); }
    bool chance(float p) { return rnd() < p; }

    void shuffleSound()
    {
        set(pWave, (float)(chance(0.55f) ? ri(0, 1) : ri(0, kNumWaves - 1)));
        set(pShape, chance(0.4f) ? 0.f : rf(0, 45));
        set(pPunch, rf(4, 30)); set(pPunchTime, rlog(12, 90)); set(pPunchCurve, rf(20, 85));
        set(pTailBend, chance(0.6f) ? rf(-1.5f, 0) : rf(-7, 5)); set(pTailTime, rlog(600, 5000));
        set(pClick, (float)ri(0, kNumClicks - 1)); set(pClickLevel, rf(15, 65)); set(pClickTone, rf(20, 80));
        set(pHold, rf(0, 250)); set(pDecay, rlog(500, 6000)); set(pSustain, chance(0.7f) ? 0.f : rf(10, 60)); set(pRelease, rlog(40, 600));
        set(pSub, chance(0.75f) ? 0.f : rf(10, 50)); set(pSubOct, (float)(chance(0.5f) ? 1 : 0));
        if (chance(0.7f)) { set(pCutoff, 20000); set(pReso, 0); set(pFiltEnv, 0); }
        else { set(pCutoff, rlog(500, 6000)); set(pReso, rf(0, 45)); set(pFiltEnv, rf(-20, 70)); set(pFiltDecay, rlog(80, 900)); }
        fCustom = true;
    }
    void shuffleDrive()
    {
        set(pDriveType, (float)ri(0, kNumDrive - 1));
        set(pDrive, rf(15, 80)); set(pDriveMix, chance(0.5f) ? 100.f : rf(40, 100));
        set(pDriveTone, rlog(2500, 16000)); set(pBias, rf(0, 45)); set(pKeepSub, chance(0.8f) ? rf(70, 140) : 0.f);
        fCustom = true;
    }
    void shuffleFx()
    {
        set(pLowCut, rf(18, 35)); set(pEqLow, rf(-2, 4)); set(pEqMid, rf(-4, 5)); set(pEqMidFreq, rlog(250, 2000)); set(pEqHigh, rf(-6, 3));
        set(pComp, rf(0, 60)); set(pWidth, chance(0.5f) ? 0.f : rf(10, 50)); set(pReverb, chance(0.75f) ? 0.f : rf(5, 25)); set(pRevSize, rf(20, 80));
        fCustom = true;
    }
    void shuffleGlide()
    {
        set(pGlideMode, (float)(chance(0.6f) ? 0 : ri(0, 2))); set(pGlideTime, rlog(30, 400)); set(pGlideCurve, rf(0, 100));
        fCustom = true;
    }
    void mutate()   // small nudges around the current sound
    {
        static const Param cont[] = {pShape, pPunch, pPunchTime, pPunchCurve, pTailBend, pClickLevel, pClickTone, pHold, pDecay, pRelease,
                                     pDrive, pDriveMix, pDriveTone, pBias, pEqLow, pEqMid, pEqHigh, pComp, pWidth};
        for (Param p : cont) {
            const ParamSpec& s = kParams[p];
            if (s.flags & F_LOG) set(p, fV[p] * std::pow(1.25f, rf(-1, 1)));
            else set(p, fV[p] + (s.max - s.min) * rf(-0.06f, 0.06f));
        }
        fCustom = true;
    }
    void loadPreset(int i)
    {
        fPreset = i; fCustom = false;
        for (uint32_t p = 0; p < kParamCount; ++p) {
            if (kParams[p].flags & F_OUT) continue;
            float v = kParams[p].def;
            for (int k = 0; k < kPresets[i].n; ++k) if ((uint32_t)kPresets[i].vals[k].p == p) v = kPresets[i].vals[k].v;
            if (v != fV[p]) set(p, v);
        }
    }

    // ---------------------------------------------------------- header
    void header()
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        ImGui::SetWindowFontScale(1.8f);
        ImGui::PushStyleColor(ImGuiCol_Text, v4(cAccent)); ImGui::TextUnformatted("808"); ImGui::PopStyleColor();
        ImGui::SameLine(); ImGui::TextUnformatted("LAB");
        ImGui::SetWindowFontScale(1.f);
        ImGui::SameLine(0, 22 * S); ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5 * S);
        if (ImGui::ArrowButton("##prev", ImGuiDir_Left)) loadPreset((fPreset + kNumPresets - 1) % kNumPresets);
        ImGui::SameLine(); ImGui::SetNextItemWidth(190 * S);
        std::string pname = std::string(kPresets[fPreset].name) + (fCustom ? " *" : "");
        if (ImGui::BeginCombo("##preset", pname.c_str(), ImGuiComboFlags_HeightLarge)) {
            for (int i = 0; i < kNumPresets; ++i) if (ImGui::Selectable(kPresets[i].name, i == fPreset)) loadPreset(i);
            ImGui::EndCombo();
        }
        ImGui::SameLine(); if (ImGui::ArrowButton("##next", ImGuiDir_Right)) loadPreset((fPreset + 1) % kNumPresets);
        ImGui::SameLine(0, 18 * S);
        ImGui::PushStyleColor(ImGuiCol_Button, v4(IM_COL32(95, 212, 196, 40))); ImGui::PushStyleColor(ImGuiCol_Text, v4(cTeal));
        if (ImGui::Button("Shuffle All")) { shuffleSound(); shuffleDrive(); shuffleFx(); }
        ImGui::SameLine(); if (ImGui::Button("Sound")) shuffleSound();
        ImGui::SameLine(); if (ImGui::Button("Drive")) shuffleDrive();
        ImGui::SameLine(); if (ImGui::Button("FX")) shuffleFx();
        ImGui::SameLine(); if (ImGui::Button("Glide")) shuffleGlide();
        ImGui::SameLine(); if (ImGui::Button("Mutate")) mutate();
        ImGui::PopStyleColor(2);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Small random nudges around the current sound");

        // note readout (right)
        char buf[64];
        const float pitch = fV[pOutPitch];
        if (pitch >= 0) {
            const int n = (int)std::lround(pitch); const float cents = (pitch - n) * 100.f, hz = 440.f * std::pow(2.f, (pitch - 69.f) / 12.f);
            std::snprintf(buf, sizeof(buf), "%s%d  %.1f Hz%s", kNoteNames[((n % 12) + 12) % 12], n / 12 - 2, hz, std::fabs(cents) > 3 ? (cents > 0 ? " +" : " -") : "");
        } else std::snprintf(buf, sizeof(buf), "play a note");
        const float big = 1.9f;
        ImGui::SetWindowFontScale(big); const float tw = ImGui::CalcTextSize(buf).x; ImGui::SetWindowFontScale(1.f);
        const float right = ImGui::GetWindowPos().x + ImGui::GetWindowWidth() - 16 * S;
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * big, ImVec2(right - tw, p0.y), pitch >= 0 ? cInk : cMute, buf);
        ImGui::Spacing();
    }

    // ---------------------------------------------------------- envelope + pitch visual
    void visual()
    {
        const float H = 92 * S, W = ImGui::GetContentRegionAvail().x;
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilled(p0, ImVec2(p0.x + W, p0.y + H), cPanel, 10 * S);
        const float meterW = 16 * S, gW = (W - meterW - 30 * S) * 0.5f;
        // amp envelope over a 4 s window (log-ish time)
        const float A = fV[pAttack] / 1000.f, Hd = fV[pHold] / 1000.f, D = fV[pDecay] / 1000.f, Su = fV[pSustain] / 100.f;
        const float span = std::fmax(1.0f, A + Hd + D * 1.2f);
        auto ampAt = [&](float t) { if (t < A) return t / std::fmax(A, 1e-4f); t -= A; if (t < Hd) return 1.f; t -= Hd; return Su + (1 - Su) * std::exp(-t / (D * 0.3f)); };
        auto plot = [&](float x0, const char* title, ImU32 col, const std::function<float(float)>& fn, float ymin, float ymax) {
            const float y0 = p0.y + 22 * S, y1 = p0.y + H - 8 * S;
            dl->AddText(ImVec2(x0, p0.y + 4 * S), cMute, title);
            ImVec2 prev;
            for (int i = 0; i <= 120; ++i) {
                const float t = span * i / 120.f, v = (fn(t) - ymin) / (ymax - ymin);
                const ImVec2 pt(x0 + gW * i / 120.f, y1 - (y1 - y0) * std::fmin(1.f, std::fmax(0.f, v)));
                if (i) dl->AddLine(prev, pt, col, 2.f * S);
                prev = pt;
            }
            char sp[32]; std::snprintf(sp, sizeof(sp), "%.1f s", span); dl->AddText(ImVec2(x0 + gW - ImGui::CalcTextSize(sp).x, p0.y + 4 * S), cMute, sp);
        };
        plot(p0.x + 12 * S, "AMP ENVELOPE", cAccent, ampAt, 0.f, 1.f);
        // pitch: punch + tail bend (semitones)
        const float punch = fV[pPunch], pt = fV[pPunchTime] / 1000.f, curve = 0.5f + fV[pPunchCurve] / 100.f * 1.5f, tb = fV[pTailBend], tt = fV[pTailTime] / 1000.f;
        auto pitchAt = [&](float t) { float x = t / std::fmax(0.05f, tt); x = x > 1 ? 1 : x * x * (3 - 2 * x); return punch * std::pow(std::exp(-t / std::fmax(0.002f, pt)), curve) + tb * x; };
        const float pmax = std::fmax(2.f, std::fmax(punch, tb) + 1), pmin = std::fmin(-2.f, tb - 1);
        plot(p0.x + 24 * S + gW, "PITCH (PUNCH + TAIL BEND)", cTeal, pitchAt, pmin, pmax);
        // output meter
        const float lv = fV[pOutLevel], m = std::fmin(1.f, std::fmax(0.f, (lv + 48.f) / 54.f));
        const ImVec2 m0(p0.x + W - meterW - 8 * S, p0.y + 10 * S), m1(p0.x + W - 8 * S, p0.y + H - 10 * S);
        dl->AddRectFilled(m0, m1, IM_COL32(40, 36, 46, 255), 4 * S);
        dl->AddRectFilled(ImVec2(m0.x, m1.y - (m1.y - m0.y) * m), m1, lv > -1.f ? cRed : cTeal, 4 * S);
        ImGui::Dummy(ImVec2(W, H));
    }

    // ---------------------------------------------------------- panels
    void soundPanel()
    {
        section("SOUND");
        grid(pWave, kWaves, kNumWaves, 2);
        knob(pShape, "Shape", false); knob(pOctave, "Octave"); knob(pTune, "Tune"); knob(pFine, "Fine");
        section("SUB LAYER");
        knob(pSub, "Sub", false); ImGui::SameLine();
        ImGui::BeginGroup(); ImGui::TextDisabled("Octave"); grid(pSubOct, kSubOct, 2, 1); ImGui::EndGroup();
    }
    void punchPanel()
    {
        section("PUNCH");
        knob(pPunch, "Punch", false); knob(pPunchTime, "Time"); knob(pPunchCurve, "Curve");
        section("TAIL BEND");
        knob(pTailBend, "Bend", false); knob(pTailTime, "Over");
        section("CLICK LAYER");
        grid(pClick, kClicks, kNumClicks, 3);
        knob(pClickLevel, "Level", false); knob(pClickTone, "Tone");
    }
    void envPanel()
    {
        section("ENVELOPE");
        knob(pAttack, "Attack", false); knob(pHold, "Hold"); knob(pDecay, "Decay"); knob(pSustain, "Sustain"); knob(pRelease, "Release"); knob(pVelocity, "Velocity");
        section("GLIDE");
        grid(pGlideMode, kGlideModes, kNumGlide, 2);
        knob(pGlideTime, "Time", false); knob(pGlideCurve, "Curve"); knob(pBendRange, "Bend");
        section("FILTER");
        knob(pCutoff, "Cutoff", false); knob(pReso, "Reso"); knob(pFiltEnv, "Env Amt"); knob(pFiltDecay, "Env Decay");
    }
    void drivePanel()
    {
        section("DRIVE");
        grid(pDriveType, kDriveTypes, kNumDrive, 2);
        knob(pDrive, "Drive", false); knob(pDriveMix, "Mix"); knob(pDriveTone, "Tone"); knob(pBias, "Bias"); knob(pKeepSub, "Keep Sub");
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Everything below this frequency stays clean (no distortion)");
    }
    void fxPanel()
    {
        section("EQ");
        knob(pLowCut, "Low Cut", false); knob(pEqLow, "Low"); knob(pEqMid, "Mid"); knob(pEqMidFreq, "Mid Freq"); knob(pEqHigh, "High");
        section("FX");
        knob(pComp, "Compress", false); knob(pWidth, "Width"); knob(pReverb, "Reverb"); knob(pRevSize, "Size");
        section("OUTPUT");
        knob(pVolume, "Volume", false); ImGui::SameLine();
        ImGui::BeginGroup(); ImGui::TextDisabled("Clipper"); grid(pClipper, kOffOn, 2, 2); ImGui::EndGroup();
    }

    // ---------------------------------------------------------- keyboard (C0..C4); drag across keys = legato slides
    void keyboard(float H)
    {
        static const int lo = 24, hi = 72;
        static const bool black[12] = {0,1,0,1,0,0,1,0,1,0,1,0};
        int whites = 0; for (int n = lo; n <= hi; ++n) if (!black[n % 12]) ++whites;
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        const float W = ImGui::GetContentRegionAvail().x, ww = W / whites, bw = ww * 0.6f, bh = H * 0.6f;
        ImGui::InvisibleButton("##kbd", ImVec2(W, H));
        const bool active = ImGui::IsItemActive();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        float x[128]; int wi = 0;
        for (int n = lo; n <= hi; ++n) if (!black[n % 12]) x[n] = p0.x + (wi++) * ww;
        for (int n = lo; n <= hi; ++n) if (black[n % 12]) x[n] = x[n - 1] + ww - bw * 0.5f;
        const ImVec2 mp = ImGui::GetIO().MousePos; int hover = -1;
        if (mp.y >= p0.y && mp.y <= p0.y + H && mp.x >= p0.x && mp.x <= p0.x + W) {
            if (mp.y <= p0.y + bh) for (int n = lo; n <= hi; ++n) if (black[n % 12] && mp.x >= x[n] && mp.x <= x[n] + bw) hover = n;
            if (hover < 0) for (int n = lo; n <= hi; ++n) if (!black[n % 12] && mp.x >= x[n] && mp.x < x[n] + ww) hover = n;
        }
        const int cur = fV[pOutGate] > 0.5f ? (int)std::lround(fV[pOutPitch] - (iv(pOctave) * 12 + iv(pTune))) : -1;
        for (int n = lo; n <= hi; ++n) if (!black[n % 12]) {
            const ImU32 col = n == cur ? cAccent : IM_COL32(236, 230, 222, 255);
            dl->AddRectFilled(ImVec2(x[n] + 1, p0.y), ImVec2(x[n] + ww - 1, p0.y + H), col, 4 * S, ImDrawFlags_RoundCornersBottom);
            if (n % 12 == 0) { char b[8]; std::snprintf(b, sizeof(b), "C%d", n / 12 - 2); dl->AddText(ImVec2(x[n] + 3 * S, p0.y + H - 16 * S), IM_COL32(120, 112, 128, 255), b); }
        }
        for (int n = lo; n <= hi; ++n) if (black[n % 12])
            dl->AddRectFilled(ImVec2(x[n], p0.y), ImVec2(x[n] + bw, p0.y + bh), n == cur ? IM_COL32(220, 140, 40, 255) : IM_COL32(30, 27, 36, 255), 3 * S, ImDrawFlags_RoundCornersBottom);
        // new note first, then release the old one -> legato slide in glide modes
        if (active && hover >= 0 && hover != fMouseNote) {
            sendNote(0, (uint8_t)hover, 100);
            if (fMouseNote >= 0) sendNote(0, (uint8_t)fMouseNote, 0);
            fMouseNote = hover;
        }
        if (!active && fMouseNote >= 0) { sendNote(0, (uint8_t)fMouseNote, 0); fMouseNote = -1; }
    }

    DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Embril808UI)
};

UI* createUI() { return new Embril808UI(); }

END_NAMESPACE_DISTRHO
