cmake_minimum_required(VERSION 3.22)
project(DYNAQ VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(DYNAQ_BUILD_VST3 "Build VST3 plugin" ON)
option(DYNAQ_BUILD_AU "Build Audio Unit (macOS only)" ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.10
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

set(DYNAQ_FORMATS VST3)
if(APPLE AND DYNAQ_BUILD_AU)
    list(APPEND DYNAQ_FORMATS AU)
endif()

juce_add_plugin(DYNAQ
    COMPANY_NAME "FishCow AudioLab"
    BUNDLE_ID "audio.fishcowaudiolab.dynaq"
    PLUGIN_MANUFACTURER_CODE Fcow
    PLUGIN_CODE DnQ1
    FORMATS ${DYNAQ_FORMATS}
    PRODUCT_NAME "DYNA-Q"
    DESCRIPTION "Eight-band parametric and dynamic equaliser"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx|EQ
    AU_MAIN_TYPE kAudioUnitType_Effect
)

target_sources(DYNAQ PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)
target_compile_definitions(DYNAQ PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)
target_link_libraries(DYNAQ PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags
)
