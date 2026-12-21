cmake_minimum_required(VERSION 3.15)
project(TurbineCore VERSION 1.0.0)

add_subdirectory(JUCE)

juce_add_plugin(TurbineCore
    COMPANY_NAME "DrKryovak"
    PLUGIN_MANUFACTURER_CODE DrKr
    PLUGIN_CODE TrbC
    FORMATS VST3
    PRODUCT_NAME "TurbineCore"
    VST3_CATEGORY "Instrument|Synth"
)

juce_generate_juce_header(TurbineCore)

target_sources(TurbineCore
    PRIVATE
        Source/Processor.cpp
)
