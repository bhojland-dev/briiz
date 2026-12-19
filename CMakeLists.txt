cmake_minimum_required(VERSION 3.22)
project(Briiz VERSION 0.4.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary on macOS")

# JUCE: use a local checkout if JUCE_DIR is given, otherwise fetch it.
set(JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (optional)")
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

set(BRIIZ_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND BRIIZ_FORMATS AU)
endif()

juce_add_plugin(Briiz
  COMPANY_NAME "Briiz"
  PRODUCT_NAME "Briiz"
  BUNDLE_ID "dk.briiz.synth"
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icon/briiz-icon.png"
  PLUGIN_MANUFACTURER_CODE Brz1
  PLUGIN_CODE Brzm
  FORMATS ${BRIIZ_FORMATS}
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  VST3_CATEGORIES Instrument Synth Mono
  AU_MAIN_TYPE kAudioUnitType_MusicDevice)

# Panel images made by tools/ui/render-assets.js.
file(GLOB BRIIZ_UI_IMAGES CONFIGURE_DEPENDS Resources/UI/*.jpg Resources/UI/*.png)

juce_add_binary_data(BriizData SOURCES
  Resources/Fonts/BarlowCondensed-SemiBold.ttf
  Resources/Fonts/BarlowCondensed-Bold.ttf
  ${BRIIZ_UI_IMAGES})

target_sources(Briiz PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp
  Source/Parameters.cpp
  Source/Presets.cpp
  Source/PresetManager.cpp
  Source/UserPresets.cpp)

target_compile_definitions(Briiz PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Briiz
  PRIVATE BriizData juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Offline render test: plays notes through the engine and checks the output.
option(BRIIZ_BUILD_TESTS "Build the offline render test" ON)
if(BRIIZ_BUILD_TESTS)
  juce_add_console_app(BriizRenderTest PRODUCT_NAME "BriizRenderTest")
  target_sources(BriizRenderTest PRIVATE Tests/RenderTest.cpp Source/Parameters.cpp Source/Presets.cpp)
  target_include_directories(BriizRenderTest PRIVATE Source)
  target_compile_definitions(BriizRenderTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
  target_link_libraries(BriizRenderTest
    PRIVATE juce::juce_audio_basics juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
