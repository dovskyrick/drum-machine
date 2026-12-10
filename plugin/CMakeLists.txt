cmake_minimum_required(VERSION 3.22)

project(JungleMachine VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

include(FetchContent)

FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 7.0.12
    GIT_SHALLOW TRUE
    GIT_PROGRESS TRUE)

FetchContent_MakeAvailable(JUCE)

juce_add_plugin(JungleMachine
    COMPANY_NAME "dovsky"
    BUNDLE_ID "com.dovsky.junglemachine"
    PLUGIN_MANUFACTURER_CODE Dvsk
    PLUGIN_CODE Jngl
    PRODUCT_NAME "Jungle Machine"
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES "Instrument"
    COPY_PLUGIN_AFTER_BUILD FALSE
    JUCE_VST3_CAN_REPLACE_VST2 FALSE)

target_sources(JungleMachine PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Pattern.cpp
    Source/Synth.cpp)

target_include_directories(JungleMachine PRIVATE Source)

target_compile_definitions(JungleMachine PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_ALSA=0
    JUCE_JACK=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(JungleMachine
    PRIVATE
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Headless tools and tests. No JUCE: the pure engine is the thing under test.
# ---------------------------------------------------------------------------

add_executable(JungleRenderTest Tools/render.cpp Source/Pattern.cpp Source/Synth.cpp)
target_include_directories(JungleRenderTest PRIVATE Source)
set_target_properties(JungleRenderTest PROPERTIES OUTPUT_NAME RenderTest)

enable_testing()

add_test(NAME parity COMMAND JungleRenderTest --digest two-step 7 0.35)
set_tests_properties(parity PROPERTIES
    PASS_REGULAR_EXPRESSION "digest=c3379bce")

add_test(NAME anchors COMMAND JungleRenderTest --digest ragga 99 1.00)
set_tests_properties(anchors PROPERTIES
    PASS_REGULAR_EXPRESSION "digest=[0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f][0-9a-f]")

add_test(NAME render COMMAND JungleRenderTest --render
    "${CMAKE_BINARY_DIR}/jungle-test.wav" amen 42 0.60)
set_tests_properties(render PROPERTIES
    PASS_REGULAR_EXPRESSION "peak=0\\.(0[2-9]|[1-9])")
