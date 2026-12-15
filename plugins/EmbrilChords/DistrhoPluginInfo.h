#pragma once
#define DISTRHO_PLUGIN_BRAND   "Embril"
#define DISTRHO_PLUGIN_NAME    "Embril Chords"
#define DISTRHO_PLUGIN_URI     "https://embril.co/plugins/chords"
#define DISTRHO_PLUGIN_CLAP_ID "co.embril.chords"
#define DISTRHO_PLUGIN_BRAND_ID  Embr
#define DISTRHO_PLUGIN_UNIQUE_ID EmCh

#define DISTRHO_PLUGIN_HAS_UI          1
#define DISTRHO_PLUGIN_IS_RT_SAFE      1
#define DISTRHO_PLUGIN_IS_SYNTH        1
#define DISTRHO_PLUGIN_NUM_INPUTS      0
#define DISTRHO_PLUGIN_NUM_OUTPUTS     2
#define DISTRHO_PLUGIN_WANT_MIDI_INPUT  1
#define DISTRHO_PLUGIN_WANT_MIDI_OUTPUT 1
#define DISTRHO_PLUGIN_WANT_TIMEPOS    1
#define DISTRHO_PLUGIN_VST3_CATEGORIES "Instrument|Synth"
#define DISTRHO_PLUGIN_CLAP_FEATURES   "instrument", "synthesizer", "stereo"

#define DISTRHO_UI_USE_CUSTOM          1
#define DISTRHO_UI_CUSTOM_INCLUDE_PATH "DearImGui.hpp"
#define DISTRHO_UI_CUSTOM_WIDGET_TYPE  DGL_NAMESPACE::ImGuiTopLevelWidget
#define DISTRHO_UI_DEFAULT_WIDTH       1200
#define DISTRHO_UI_DEFAULT_HEIGHT      820
#define DISTRHO_UI_USER_RESIZABLE      1
