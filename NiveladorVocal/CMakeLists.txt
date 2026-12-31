cmake_minimum_required(VERSION 3.22)
project(NiveladorVocal VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

# Usa -DJUCE_DIR_LOCAL=C:/JUCE o, si no, descarga JUCE automáticamente
if(JUCE_DIR_LOCAL)
    add_subdirectory(${JUCE_DIR_LOCAL} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(NiveladorVocal
    PRODUCT_NAME "Nivelador Vocal"
    COMPANY_NAME "MiEstudio"
    PLUGIN_MANUFACTURER_CODE Mies
    PLUGIN_CODE Nivo
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Dynamics)

juce_generate_juce_header(NiveladorVocal)
target_sources(NiveladorVocal PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(NiveladorVocal PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(NiveladorVocal
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
