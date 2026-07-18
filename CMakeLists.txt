cmake_minimum_required(VERSION 3.25)

project(GrandProphet2 VERSION 0.6.0 LANGUAGES CXX)

option(GP2_COPY_PLUGIN_AFTER_BUILD "Copy plug-in bundles to system plug-in folders" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(ThirdParty/JUCE)

set(GP2_PLUGIN_FORMATS Standalone VST3)

if(APPLE)
    list(APPEND GP2_PLUGIN_FORMATS AU)
endif()

set(GP2_COMMON_SOURCES
    Source/DiagnosticSynth.cpp
    Source/PatchPort.cpp
    Source/PatchSlots.cpp
    Source/PluginProcessor.cpp)

juce_add_plugin(GrandProphet2
    COMPANY_NAME "LUSKII"
    BUNDLE_ID "com.luskii.grandprophet2"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD ${GP2_COPY_PLUGIN_AFTER_BUILD}
    PLUGIN_MANUFACTURER_CODE Lski
    PLUGIN_CODE Gp02
    FORMATS ${GP2_PLUGIN_FORMATS}
    PRODUCT_NAME "Grand Prophet 2"
    VST3_CATEGORIES Instrument Synth)

target_sources(GrandProphet2
    PRIVATE
        ${GP2_COMMON_SOURCES}
        Source/PluginEditor.cpp)

target_include_directories(GrandProphet2
    PRIVATE
        Source)

target_link_libraries(GrandProphet2
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

# Grand Prophet 2 has never shipped as VST2. Keep VST3 parameter identities independent
# rather than enabling JUCE's VST2 replacement compatibility mode.
target_compile_definitions(GrandProphet2
    PUBLIC
        JUCE_VST3_CAN_REPLACE_VST2=0)

juce_add_console_app(GrandProphet2Tests
    PRODUCT_NAME "Grand Prophet 2 Tests")

target_sources(GrandProphet2Tests
    PRIVATE
        ${GP2_COMMON_SOURCES}
        Source/PluginEditor.cpp
        Tests/TestMain.cpp)

target_include_directories(GrandProphet2Tests
    PRIVATE
        Source)

target_compile_definitions(GrandProphet2Tests
    PRIVATE
        GP2_UNIT_TESTS=1)

target_link_libraries(GrandProphet2Tests
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags)

juce_add_console_app(GrandProphet2Stress
    PRODUCT_NAME "Grand Prophet 2 Stress")

target_sources(GrandProphet2Stress
    PRIVATE
        ${GP2_COMMON_SOURCES}
        Source/PluginEditor.cpp
        Tests/StressBenchmark.cpp)

target_include_directories(GrandProphet2Stress
    PRIVATE
        Source)

target_compile_definitions(GrandProphet2Stress
    PRIVATE
        GP2_UNIT_TESTS=1)

target_link_libraries(GrandProphet2Stress
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

set(GP2_PROJECT_SOURCES
    ${GP2_COMMON_SOURCES}
    Source/PluginEditor.cpp
    Tests/TestMain.cpp
    Tests/StressBenchmark.cpp)

if(MSVC)
    set(GP2_PROJECT_WARNING_FLAGS "/W4;/permissive-;/WX")
else()
    set(GP2_PROJECT_WARNING_FLAGS "-Wall;-Wextra;-Wpedantic;-Werror")
endif()

set_source_files_properties(${GP2_PROJECT_SOURCES}
    PROPERTIES
        COMPILE_OPTIONS "${GP2_PROJECT_WARNING_FLAGS}")

enable_testing()
add_test(NAME GrandProphet2Tests COMMAND GrandProphet2Tests)
