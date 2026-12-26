cmake_minimum_required(VERSION 3.22)

project(Toll VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(APPLE AND NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version" FORCE)
endif()

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.18-security
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Toll
    COMPANY_NAME "Selene DSP"
    BUNDLE_ID com.selenedsp.toll
    PLUGIN_MANUFACTURER_CODE SlnD
    PLUGIN_CODE Toll
    FORMATS AU VST3
    PRODUCT_NAME "Toll"
    PLUGIN_NAME "Toll."
    DESCRIPTION "Dark ritual percussion instrument"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth Drum
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE
)

target_sources(Toll
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Parameters.cpp
        Source/Presets.cpp
        Source/dsp/Voices.cpp
        Source/dsp/Distance.cpp
        Source/dsp/Grit.cpp
        Source/dsp/Engine.cpp
        Source/ui/LookAndFeel.cpp
        Source/ui/Knob.cpp
        Source/ui/DrumPad.cpp
        Source/ui/Visualizer.cpp
)

target_compile_definitions(Toll
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(Toll
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(MSVC)
    target_compile_options(Toll PRIVATE /W4 /WX /permissive- /utf-8)
else()
    target_compile_options(Toll PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

juce_add_console_app(TollSmokeTest
    PRODUCT_NAME "TollSmokeTest"
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE
)

# Compile plugin sources into the test directly. Linking the plugin shared-code
# target would redefine JUCE_STANDALONE_APPLICATION and fail -Werror.
target_sources(TollSmokeTest
    PRIVATE
        Tests/SmokeTest.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Parameters.cpp
        Source/Presets.cpp
        Source/dsp/Voices.cpp
        Source/dsp/Distance.cpp
        Source/dsp/Grit.cpp
        Source/dsp/Engine.cpp
        Source/ui/LookAndFeel.cpp
        Source/ui/Knob.cpp
        Source/ui/DrumPad.cpp
        Source/ui/Visualizer.cpp
)

target_include_directories(TollSmokeTest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Source)

target_compile_definitions(TollSmokeTest
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_REPORT_APP_USAGE=0
        JucePlugin_Name="Toll."
        JucePlugin_IsSynth=1
        JucePlugin_WantsMidiInput=1
        JucePlugin_ProducesMidiOutput=0
        JucePlugin_IsMidiEffect=0
        JucePlugin_Manufacturer="Selene DSP"
)

target_link_libraries(TollSmokeTest
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_basics
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

if(MSVC)
    target_compile_options(TollSmokeTest PRIVATE /W4 /WX /permissive- /utf-8)
else()
    target_compile_options(TollSmokeTest PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

enable_testing()
add_test(NAME TollSmokeTest COMMAND TollSmokeTest)
