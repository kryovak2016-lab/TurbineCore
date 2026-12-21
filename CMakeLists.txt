cmake_minimum_required(VERSION 3.15)
project(TurbineCore VERSION 1.0.0)

add_subdirectory(JUCE)

juce_add_plugin(TurbineCore
    COMPANY_NAME "DrKryovak"
    PLUGIN_MANUFACTURER_CODE DrKr
    PLUGIN_CODE TrbG
    FORMATS VST3
    PRODUCT_NAME "TurbineCore4"
    VST3_CATEGORIES "Instrument|Synth"
)

juce_generate_juce_header(TurbineCore)

target_sources(TurbineCore
    PRIVATE
        Source/Processor.cpp
)

target_include_directories(TurbineCore
    PRIVATE
        Source
        ${CMAKE_CURRENT_BINARY_DIR}/TurbineCore_artefacts/JuceLibraryCode
)

target_link_libraries(TurbineCore
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
