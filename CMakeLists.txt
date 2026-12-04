cmake_minimum_required(VERSION 3.22)

project(VHSFX VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# JUCE: use a local checkout if given (-DJUCE_DIR=/path/to/JUCE),
# otherwise download it automatically.
# ---------------------------------------------------------------------------
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} ${CMAKE_BINARY_DIR}/JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    ON)
    FetchContent_MakeAvailable(JUCE)
endif()

set(PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND PLUGIN_FORMATS AU)
endif()

juce_add_plugin(VHSFX
    COMPANY_NAME                "VHS FX Audio"
    BUNDLE_ID                   com.vhsfxaudio.vhsfx
    PLUGIN_MANUFACTURER_CODE    Vhfx
    PLUGIN_CODE                 Vhs1
    FORMATS                     ${PLUGIN_FORMATS}
    PRODUCT_NAME                "VHS FX"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE      # set TRUE to auto-install into your VST3 folder
    VST3_CATEGORIES             Fx Distortion
    AU_MAIN_TYPE                kAudioUnitType_Effect)

target_sources(VHSFX PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ui/VhsLookAndFeel.cpp
    Source/ui/CassetteView.cpp
    Source/ui/VfdDisplay.cpp)

target_include_directories(VHSFX PRIVATE Source)

target_compile_definitions(VHSFX PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(VHSFX
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Offline DSP test (no JUCE): renders WAVs + prints CPU/realtime factor
# ---------------------------------------------------------------------------
option(VHSFX_BUILD_TESTS "Build the offline DSP test harness" OFF)
if(VHSFX_BUILD_TESTS)
    add_executable(dsp_test tests/dsp_test.cpp)
endif()
