cmake_minimum_required (VERSION 3.22)
project (Formats VERSION 1.0.0 LANGUAGES C CXX)
set (CMAKE_CXX_STANDARD 20)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if (DEFINED JUCE_DIR)
    add_subdirectory (${JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
else()
    include (FetchContent)
    FetchContent_Declare (JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.15 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable (JUCE)
endif()

juce_add_plugin (Formats
    PRODUCT_NAME "Formats" COMPANY_NAME "Nostalgic Plugins" BUNDLE_ID com.nostalgicplugins.formats
    PLUGIN_MANUFACTURER_CODE Nstg PLUGIN_CODE Fmts FORMATS VST3
    VST3_CATEGORIES Fx Mastering IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE COPY_PLUGIN_AFTER_BUILD FALSE)

file (GLOB FORMATS_ASSETS CONFIGURE_DEPENDS Assets/*.jpg Assets/*.png Assets/*.ttf)
juce_add_binary_data (FormatsAssets SOURCES ${FORMATS_ASSETS})
target_sources (Formats PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions (Formats PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
if (MSVC)
    target_compile_options (Formats PUBLIC /utf-8)
endif()
target_link_libraries (Formats PRIVATE FormatsAssets juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

option (FORMATS_TESTS "Compilar las pruebas" OFF)
if (FORMATS_TESTS)
    juce_add_console_app (FormatsTests PRODUCT_NAME "FormatsTests")
    target_sources (FormatsTests PRIVATE Tests/Tests.cpp)
    target_include_directories (FormatsTests PRIVATE $<TARGET_PROPERTY:Formats,INCLUDE_DIRECTORIES>)
    target_link_libraries (FormatsTests PRIVATE Formats)
endif()
