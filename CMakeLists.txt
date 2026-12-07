cmake_minimum_required(VERSION 3.22)
project(BASS_RAIDER VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set_property(GLOBAL PROPERTY USE_FOLDERS YES)

# JUCE 9.0.7 is included in the source tree so a build does not need to fetch dependencies.
add_subdirectory(JUCE-9.0.7)

juce_add_plugin(BASS_RAIDER
    COMPANY_NAME "Bass Raider Audio"
    BUNDLE_ID "audio.bassraider.synth"
    PLUGIN_MANUFACTURER_CODE BssR
    PLUGIN_CODE BsRa
    PRODUCT_NAME "Bass Raider"
    VERSION "0.1.0"
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(BASS_RAIDER)

target_sources(BASS_RAIDER PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Effects/EffectsProcessor.cpp
    Source/Synth/Voice.cpp
    Source/Synth/VoiceManager.cpp
    Source/Synth/LFO.cpp
)

target_include_directories(BASS_RAIDER PRIVATE Source)

target_compile_definitions(BASS_RAIDER PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(BASS_RAIDER PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

include(CTest)
if(BUILD_TESTING)
    add_executable(BASS_RAIDER_AudioSmokeTest
        Tests/AudioSmokeTest.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Effects/EffectsProcessor.cpp
        Source/Synth/Voice.cpp
        Source/Synth/VoiceManager.cpp
        Source/Synth/LFO.cpp
    )

    target_include_directories(BASS_RAIDER_AudioSmokeTest PRIVATE Source)
    target_compile_definitions(BASS_RAIDER_AudioSmokeTest PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
    )
    target_link_libraries(BASS_RAIDER_AudioSmokeTest PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
    )

    add_test(NAME BASS_RAIDER_AudioSmokeTest COMMAND BASS_RAIDER_AudioSmokeTest)
endif()


