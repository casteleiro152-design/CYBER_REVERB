cmake_minimum_required(VERSION 3.22)
project(CyberReverb VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Runtime estático: el plugin no exige instalar Visual C++ Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE 8.0.18-security, fijado por commit para compilaciones reproducibles.
include(FetchContent)
FetchContent_Declare(JUCE
    URL https://github.com/juce-framework/JUCE/archive/e929d107f59a7d14d826236bbe66fcc4ee46fdc8.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(CyberReverb
    COMPANY_NAME "Cyber Audio"
    PRODUCT_NAME "CYBER REVERB"
    PLUGIN_MANUFACTURER_CODE Cybr
    PLUGIN_CODE Crvb
    FORMATS VST3
    VST3_CATEGORIES Fx Reverb
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(CyberReverb)

file(GLOB FACTORY_PRESETS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Presets/*.crpreset")
juce_add_binary_data(CyberReverbAssets SOURCES Assets/background.png ${FACTORY_PRESETS})
set_target_properties(CyberReverbAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_sources(CyberReverb PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ReverbEngine.cpp
    Source/PresetManager.cpp
    Source/UIComponents.cpp)

target_compile_definitions(CyberReverb PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

if (MSVC)
    target_compile_options(CyberReverb PRIVATE /utf-8)
endif()

target_link_libraries(CyberReverb
    PRIVATE
        CyberReverbAssets
        juce::juce_audio_processors
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
