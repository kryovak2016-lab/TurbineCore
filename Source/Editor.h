// Add these members inside your Editor class declaration:
private:
    TurbineUI::CockpitBackground bg;
    TurbineUI::AirflowFan fan;
    TurbineUI::StepSeqGrid seqGrid;

    // Controls
    juce::Slider slPressure, slFanSpeed, slFormant, slReverb;
    juce::ComboBox cbFanMode;
    juce::TextButton tabTurbine, tabFX, tabVox;
    
    // Parameter Attachments (Assuming you use APVTS in Processor.h)
    std::unique_ptr<juce::SliderParameterAttachment> attPressure, attFanSpeed, attFormant, attReverb;
    std::unique_ptr<juce::ComboBoxParameterAttachment> attFanMode;

    int currentTab = 0;
    void switchTab(int tab);
// In Editor.h, add a Timer to read atomic levels from Processor
void timerCallback() override {
    // Assuming your processor has: std::atomic<float> outputLevel;
    float level = getProcessor().outputLevel.load();
    fan.setPressure(level); 
    
    // Also update the UI sliders if needed
    repaint();
}
// In Editor.h, add a Timer to read atomic levels from Processor
void timerCallback() override {
    // Assuming your processor has: std::atomic<float> outputLevel;
    float level = getProcessor().outputLevel.load();
    fan.setPressure(level); 
    
    // Also update the UI sliders if needed
    repaint();
}
