cmake_minimum_required(VERSION 3.22)
project(ModularSynth VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

add_subdirectory(libs/JUCE)

juce_add_plugin(ModularSynth
    COMPANY_NAME "Sam"
    BUNDLE_ID com.sam.modularsynth
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Ssam
    PLUGIN_CODE Md01
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Modular Synth"
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)

target_sources(ModularSynth
    PRIVATE
        Source/Plugin/PluginProcessor.cpp
        Source/Plugin/PluginEditor.cpp
        Source/Engine/Module.cpp
        Source/Engine/Port.h
        Source/Engine/Param.h
        Source/Engine/ModularGraph.cpp
        Source/Engine/CompiledGraph.cpp

        Source/Modules/ModuleRegistry.cpp
        Source/Modules/Oscillator.cpp
        Source/Modules/Output.cpp
        Source/Modules/Mixer.cpp

        Source/UI/ModuleComponent.cpp
        Source/UI/ModuleComponentFactory.cpp
        Source/UI/ModuleBrowser.cpp
        Source/UI/OscillatorComponent.cpp
        Source/UI/OutputComponent.cpp
        Source/UI/MixerComponent.cpp
        Source/UI/ModularCanvas.cpp
    )

target_include_directories(ModularSynth
    PRIVATE
        Source)

target_compile_definitions(ModularSynth
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(ModularSynth
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
