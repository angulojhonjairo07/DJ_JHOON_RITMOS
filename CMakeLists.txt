cmake_minimum_required(VERSION 3.22)
project(Ritmos VERSION 0.4.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/utf-8)
endif()

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                          GIT_TAG 8.0.4 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Ritmos
  PRODUCT_NAME "DJ JHOON RITMOS"
  COMPANY_NAME "DJ JHOON BEATS"
  PLUGIN_MANUFACTURER_CODE Djjh
  PLUGIN_CODE Rtms
  FORMATS VST3 Standalone
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE
  VST3_CATEGORIES Instrument Generator)

juce_generate_juce_header(Ritmos)
target_sources(Ritmos PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(Ritmos PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Ritmos PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

enable_testing()
add_executable(test_music tests/test_music.cpp)
add_test(NAME music COMMAND test_music)
