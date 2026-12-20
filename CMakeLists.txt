cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Mac minimo")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal")

project(OhRightChords VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(juce)

juce_add_plugin(OhRightChords
    COMPANY_NAME "OhRight"
    COMPANY_WEBSITE "https://ohrightplugins.com"
    BUNDLE_ID com.ohright.ohrightchords
    PLUGIN_MANUFACTURER_CODE Ohrt
    PLUGIN_CODE OhCd
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "OhRightChords"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(OhRightChords PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

juce_add_binary_data(OhRightChordsData SOURCES
    Resources/SpaceMono-Regular.ttf
    Resources/SpaceMono-Bold.ttf
    Resources/BigShouldersDisplay-Thin.ttf
    Resources/BigShouldersDisplay-Medium.ttf)

target_compile_definitions(OhRightChords PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(OhRightChords
    PRIVATE OhRightChordsData juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

option(OHR_TESTS "Compilar pruebas" OFF)
if(OHR_TESTS)
    juce_add_console_app(OhRightChordsTests PRODUCT_NAME "OhRightChordsTests")
    target_sources(OhRightChordsTests PRIVATE Tests/ProcessorTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(OhRightChordsTests PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
    target_link_libraries(OhRightChordsTests PRIVATE OhRightChordsData juce::juce_audio_utils juce::juce_dsp)
endif()
