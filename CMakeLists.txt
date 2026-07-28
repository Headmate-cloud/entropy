cmake_minimum_required(VERSION 3.22)

# Build a universal macOS binary so it runs on both Apple Silicon and Intel Macs.
if (APPLE)
    set (CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures" FORCE)
    # Without this, CMake defaults to whatever this machine's Xcode SDK requires (26.5 here),
    # which would make the plugin refuse to launch on almost everyone else's Mac.
    set (CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version" FORCE)
endif()

project(Entropy VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# Fetch JUCE automatically so you don't have to install it separately.
# (First configure will download JUCE; this can take a minute.)
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# ---------------------------------------------------------------------------
# The plugin target
# ---------------------------------------------------------------------------
juce_add_plugin(Entropy
    COMPANY_NAME            "Tobra"
    IS_SYNTH                TRUE
    NEEDS_MIDI_INPUT        TRUE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Tobr
    PLUGIN_CODE             Entr
    FORMATS                 AU VST3 Standalone
    PRODUCT_NAME            "Entropy")

juce_generate_juce_header(Entropy)

target_sources(Entropy PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Entropy PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

# Embed the chrome egg background image so it ships inside the plugin binary.
juce_add_binary_data(EntropyData SOURCES Design/entropy_panel.png)

target_link_libraries(Entropy PRIVATE
    EntropyData
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
