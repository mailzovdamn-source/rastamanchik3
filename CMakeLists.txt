cmake_minimum_required(VERSION 3.22)
project(Rastamanchik VERSION 1.0.0 LANGUAGES CXX)

option(RASTAMANCHIK_FETCH_JUCE "Fetch JUCE when it is not installed locally" ON)
find_package(JUCE CONFIG QUIET)
if(NOT JUCE_FOUND AND RASTAMANCHIK_FETCH_JUCE)
  include(FetchContent)
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.8
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()
if(NOT TARGET juce::juce_audio_utils)
  message(FATAL_ERROR "JUCE not found. Install JUCE 8 or enable RASTAMANCHIK_FETCH_JUCE.")
endif()

juce_add_plugin(Rastamanchik
  COMPANY_NAME "screamsouljah & sinnydreamboy"
  BUNDLE_ID "life.rastamanchik.instrument"
  PLUGIN_MANUFACTURER_CODE Rstm
  PLUGIN_CODE Rsta
  FORMATS VST3 Standalone
  PRODUCT_NAME "Rastamanchik"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

file(GLOB RASTA_ASSETS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/assets/*")
juce_add_binary_data(BinaryData SOURCES source/rastaman.svg ${RASTA_ASSETS})
juce_generate_juce_header(Rastamanchik)
target_sources(Rastamanchik PRIVATE source/PluginProcessor.cpp source/PluginEditor.cpp)
target_compile_features(Rastamanchik PRIVATE cxx_std_17)
target_link_libraries(Rastamanchik PRIVATE BinaryData)
target_compile_definitions(Rastamanchik PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Rastamanchik PRIVATE
  juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
