cmake_minimum_required(VERSION 3.22)
project(HUMAN_ERROR VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

# Use a local JUCE checkout if given (-DJUCE_DIR=...), otherwise download it.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

if(APPLE)
    set(HE_FORMATS AU VST3 Standalone)
else()
    set(HE_FORMATS VST3 Standalone)
endif()

juce_add_plugin(HumanError
    COMPANY_NAME "Where We Fade"
    BUNDLE_ID "com.wherewefade.humanerror"
    PLUGIN_MANUFACTURER_CODE Wwfd
    PLUGIN_CODE HmEr
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    FORMATS ${HE_FORMATS}
    PRODUCT_NAME "Human Error")

target_sources(HumanError PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(HumanError PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(HumanError
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Optional offline renderer for auditioning presets: -DHE_BUILD_RENDERER=ON
option(HE_BUILD_RENDERER "Build the offline preset renderer" OFF)
if(HE_BUILD_RENDERER)
    juce_add_console_app(HumanErrorRender PRODUCT_NAME "HumanErrorRender")
    target_sources(HumanErrorRender PRIVATE
        Tools/RenderPresets.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(HumanErrorRender PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(HumanErrorRender PRIVATE
        juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
