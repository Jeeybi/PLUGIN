cmake_minimum_required(VERSION 3.22)
project(ReverseVerb VERSION 1.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 7.0.12
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ReverseVerb
    COMPANY_NAME "Jeeybi"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Pers
    PLUGIN_CODE Rvrb
    FORMATS VST3
    PRODUCT_NAME "RIFT")

target_sources(ReverseVerb PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/FdnReverb.h
    Source/FontData.h
    Source/FontData.cpp
    Source/FxQuality.h
    Source/AiEnhance.h
    Source/RenderCore.h
    Source/SmoothFit.h
    Source/AiAssist.h)

# RNNoise (BSD-3, Xiph.Org): limpiador de ruido neuronal para AI Enhance (C puro)
file(GLOB RNNOISE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Source/rnnoise/*.c")
set_source_files_properties(${RNNOISE_SOURCES} PROPERTIES LANGUAGE C)
target_sources(ReverseVerb PRIVATE ${RNNOISE_SOURCES})
target_include_directories(ReverseVerb PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")

target_compile_definitions(ReverseVerb PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(ReverseVerb
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags)
