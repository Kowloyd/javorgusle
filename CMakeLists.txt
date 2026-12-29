cmake_minimum_required(VERSION 3.22)
project(Javor VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(JAVOR_PLUGIN "Build the plugin (downloads JUCE)" ON)

if(JAVOR_PLUGIN)
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.10 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
  set(JAVOR_FORMATS VST3 Standalone)
  if(APPLE)
    list(APPEND JAVOR_FORMATS AU)
  endif()
  juce_add_plugin(Javor
    PRODUCT_NAME "Javor" COMPANY_NAME "Javor Audio" BUNDLE_ID "com.javoraudio.javor"
    PLUGIN_MANUFACTURER_CODE Jvra PLUGIN_CODE Jvr1
    FORMATS ${JAVOR_FORMATS} IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Instrument Synth COPY_PLUGIN_AFTER_BUILD FALSE)
  target_sources(Javor PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_compile_definitions(Javor PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(Javor PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

  # Checks presets, Random, Undo and saved state on the real plugin code
  juce_add_console_app(JavorCheck)
  target_sources(JavorCheck PRIVATE Tests/plugin.cpp)
  target_link_libraries(JavorCheck PRIVATE Javor)
  target_include_directories(JavorCheck PRIVATE $<TARGET_PROPERTY:Javor,INCLUDE_DIRECTORIES>)
  target_compile_definitions(JavorCheck PRIVATE $<TARGET_PROPERTY:Javor,COMPILE_DEFINITIONS>)
endif()
