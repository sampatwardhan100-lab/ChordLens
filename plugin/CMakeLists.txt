cmake_minimum_required(VERSION 3.22)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" CL_VERSION)
string(STRIP "${CL_VERSION}" CL_VERSION)

project(ChordLensPlugin VERSION ${CL_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Oldest macOS supported")
endif()

# JUCE: use a local copy if given (-DCL_JUCE_DIR=...), otherwise download JUCE 8
set(CL_JUCE_DIR "" CACHE PATH "Path to a JUCE checkout")
if(CL_JUCE_DIR)
  add_subdirectory(${CL_JUCE_DIR} juce)
else()
  include(FetchContent)
  FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.12 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(juce)
endif()

# Everything the plugin window and sampler need, built into the plugin
file(GLOB CL_SAMPLES "${CMAKE_CURRENT_SOURCE_DIR}/resources/samples/*.ogg")
juce_add_binary_data(ChordLensData
  NAMESPACE CLData
  SOURCES
    resources/index.html
    resources/tone.js
    resources/favicon.svg
    ${CL_SAMPLES})

set(CL_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND CL_FORMATS AU)
endif()

function(chordlens_target target name code midifx)
  if(midifx)
    set(formats AU)
    set(is_synth FALSE)
    set(fxdef 1)
  else()
    set(formats ${CL_FORMATS})
    set(is_synth TRUE)
    set(fxdef 0)
  endif()
  juce_add_plugin(${target}
    PRODUCT_NAME "${name}"
    COMPANY_NAME "Sameer Patwardhan"
    COMPANY_WEBSITE "https://sampatwardhan100-lab.github.io/ChordLens/"
    BUNDLE_ID "com.sameerpatwardhan.chordlens.${code}"
    PLUGIN_MANUFACTURER_CODE Smpt
    PLUGIN_CODE ${code}
    FORMATS ${formats}
    IS_SYNTH ${is_synth}
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT ${midifx}
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    NEEDS_WEB_BROWSER TRUE
    NEEDS_WEBVIEW2 TRUE
    NEEDS_CURL FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/resources/icon.png"
    VST3_CATEGORIES Instrument Generator
    MICROPHONE_PERMISSION_ENABLED FALSE)

  target_sources(${target} PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

  target_compile_definitions(${target} PUBLIC
    CL_MIDI_FX=${fxdef}
    JUCE_WEB_BROWSER=1
    JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_USE_OGGVORBIS=1)

  target_link_libraries(${target}
    PRIVATE
      ChordLensData
      juce::juce_audio_utils
      juce::juce_audio_formats
      juce::juce_gui_extra
    PUBLIC
      juce::juce_recommended_config_flags
      juce::juce_recommended_lto_flags
      juce::juce_recommended_warning_flags)
endfunction()

chordlens_target(ChordLens "ChordLens" Clns FALSE)
if(APPLE)
  # Logic Pro: a MIDI FX version that sends chords to any instrument on the same track
  chordlens_target(ChordLensMIDI "ChordLens MIDI" Clmf TRUE)
endif()

# Optional test host: cmake -DCL_TESTS=ON
option(CL_TESTS "Build the test host" OFF)
if(CL_TESTS)
  juce_add_console_app(HostTest PRODUCT_NAME "HostTest")
  target_sources(HostTest PRIVATE tests/HostTest.cpp)
  target_compile_definitions(HostTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  target_link_libraries(HostTest PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()
