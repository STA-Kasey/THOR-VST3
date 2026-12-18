cmake_minimum_required(VERSION 3.22)
project(THOR VERSION 1.0.0)

include(FetchContent)
FetchContent_Declare(juce)
FetchContent_MakeAvailable(juce)

juce_add_binary_data(ThorAssets
    SOURCES
        Assets/THOR_STA_GUI_Concept_V2.png
        Assets/5150_MesaV30.wav
)

juce_add_plugin(THOR
    COMPANY_NAME "Strong Tones Academy"
    BUNDLE_ID com.strongtonesacademy.thor
    PLUGIN_MANUFACTURER_CODE STAc
    PLUGIN_CODE TH01
    FORMATS VST3 Standalone
    PRODUCT_NAME "THOR - Modern Metal Amplifier"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(THOR)

target_sources(THOR PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_features(THOR PRIVATE cxx_std_17)
target_compile_definitions(THOR PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(THOR PRIVATE
    ThorAssets
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_audio_processors
    juce::juce_gui_extra
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags
)
