cmake_minimum_required(VERSION 3.15)
project(TurbineCore VERSION 1.0.0)

add_subdirectory(JUCE)

juce_add_plugin(TurbineCore
    COMPANY_NAME "DrKryovak"
    PLUGIN_MANUFACTURER_CODE DrKr
    PLUGIN_CODE TrbC
    FORMATS VST3
    PRODUCT_NAME "TurbineCore"
)

# This line forces CMake to generate the missing JuceHeader.h file
juce_generate_juce_header(TurbineCore)

target_sources(TurbineCore
    PRIVATE
        Source/Processor.cpp
        Source/Editor.h
)

target_include_directories(TurbineCore
    PRIVATE
        Source
)

target_link_libraries(TurbineCore
    PRIVATE
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
