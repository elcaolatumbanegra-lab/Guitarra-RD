cmake_minimum_required(VERSION 3.22)
project(GuitarraRD VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Usa una copia local con -DJUCE_PATH=..., o descarga JUCE 8.0.4 automaticamente
set(JUCE_PATH "" CACHE PATH "Carpeta local de JUCE (opcional)")
if(JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                              GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(GuitarraRD
    COMPANY_NAME "Flakito Gil"
    PRODUCT_NAME "Guitarra RD"
    PLUGIN_MANUFACTURER_CODE FlGl
    PLUGIN_CODE GtRD
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    VST3_CATEGORIES Instrument Sampler
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(GuitarraRD)
juce_add_binary_data(GuitarraRDData SOURCES Assets/fondo.jpg)

target_sources(GuitarraRD PRIVATE
    Source/Parameters.cpp Source/Presets.cpp Source/GuitarEngine.cpp
    Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(GuitarraRD PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 $<$<BOOL:${GRD_TESTS}>:JUCE_MODAL_LOOPS_PERMITTED=1>)
if(MSVC)
    target_compile_options(GuitarraRD PUBLIC /utf-8)
endif()

target_link_libraries(GuitarraRD
    PRIVATE GuitarraRDData juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

option(GRD_TESTS "Compilar pruebas" OFF)
if(GRD_TESTS)
    add_executable(GuitarraRDTests Tests/Tests.cpp)
    target_link_libraries(GuitarraRDTests PRIVATE GuitarraRD)
    target_compile_definitions(GuitarraRDTests PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)
    target_include_directories(GuitarraRDTests PRIVATE Source
        $<TARGET_PROPERTY:GuitarraRD,INCLUDE_DIRECTORIES>)
    target_compile_definitions(GuitarraRDTests PRIVATE $<TARGET_PROPERTY:GuitarraRD,COMPILE_DEFINITIONS>)
endif()
