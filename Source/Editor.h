#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <set>
#include "Ui.h"

// Class name matches your project: TurbineCore.
// If your existing Editor.h used a different class name, keep YOUR name here instead.
class TurbineCoreAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
#include <atomic>
    explicit TurbineCoreAudioProcessorEditor (juce::AudioProcessor& p)
        : AudioProcessorEditor (&p), processor (p)
    {
        setLookAndFeel (&alienLaf);

        addAndMakeVisible (bg);
        addAndMakeVisible (fan);
        addAndMakeVisible (seqGrid);

        // Branding header
        titleLabel.setText ("TURBINECORE", juce::dontSendNotification);
        titleLabel.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 24.0f, juce::Font::bold));
        titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xff39ff5a));
        addAndMakeVisible (titleLabel);
        vstChip.setText ("VST3", juce::dontSendNotification);
        vstChip.setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
        vstChip.setColour (juce::Label::textColourId, juce::Colour (0xff54ff7a));
        addAndMakeVisible (vstChip);

        // Tabs
        auto setupTab = [&] (juce::TextButton& b, const juce::String& name, int id)
        {
            b.setButtonText (name);
            b.setClickingTogglesState (true);
            b.onClick = [this, id] { showPage (id); };
            addAndMakeVisible (b);
        };
        setupTab (tabTurbine, "TURBINE ENGINE", 0);
        setupTab (tabFX,      "FX MUTATION",    1);
        setupTab (tabVox,     "VOX MATRIX",     2);

        // Knobs
        auto setupKnob = [&] (juce::Slider& s, const juce::String& name)
        {
            s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 20);
            s.setName (name);
            addAndMakeVisible (s);
        };
        setupKnob (slPressure, "AIR PRESSURE");
        setupKnob (slFanSpeed, "FAN SPEED");
        setupKnob (slDrive,    "DRIVE");
        setupKnob (slReso,     "RESONANCE");
        setupKnob (slReverb,   "TUNNEL REVERB");
        setupKnob (slFormant,  "FORMANT SHIFT");

        // Combos
        cbModel.addItemList ({ "BAMBOO", "PAN", "SHELL", "CLAY", "WOOD" }, 1);
        cbFanMode.addItemList ({ "CONTINUOUS", "INTERMITTENT", "TURBO BURST",
                                 "PRESSURE PULSE", "REVERSE THRUST", "STALL & RECOVER" }, 1);
        addAndMakeVisible (cbModel);
        addAndMakeVisible (cbFanMode);
        lblModel.setText ("WIND MODEL", juce::dontSendNotification);
        lblMode.setText ("FAN MODE", juce::dontSendNotification);
        addAndMakeVisible (lblModel);
        addAndMakeVisible (lblMode);

        // Pills
        bluePill.setButtonText ("BLUE PILL / VOCODER");
        redPill.setButtonText ("RED PILL / AUTO-TUNE");
        bluePill.setClickingTogglesState (true);
        redPill.setClickingTogglesState (true);
        addAndMakeVisible (bluePill);
        addAndMakeVisible (redPill);

        // 16-step airflow sequencer hook (wire to your engine here)
        seqGrid.onChange = [] (int step, int value)
        {
            // e.g. processor.setAirflowStep (step, value);
            juce::ignoreUnused (step, value);
        };

        wireParameters();
        setSize (950, 650);
        showPage (0);
        startTimerHz (30);
    }

    ~TurbineCoreAudioProcessorEditor() override
    {
        setLookAndFeel (nullptr);
        stopTimer();
    }

    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff040704)); }

    void resized() override
    {
        bg.setBounds (getLocalBounds());
        titleLabel.setBounds (24, 16, 260, 30);
        vstChip.setBounds (26, 48, 60, 14);

        const int tabW = 180, tabH = 36;
        const int startX = getWidth() / 2 - (tabW * 3 + 20) / 2;
        tabTurbine.setBounds (startX, 20, tabW, tabH);
        tabFX.setBounds (startX + tabW + 10, 20, tabW, tabH);
        tabVox.setBounds (startX + (tabW + 10) * 2, 20, tabW, tabH);

        layoutPage();
    }

private:
       void timerCallback() override
{
    const float level = (levelSource != nullptr) ? levelSource->load() : 0.0f;
    const float mn = (float) slPressure.getMinimum(), mx = (float) slPressure.getMaximum();
    const float norm = (mx > mn) ? ((float) slPressure.getValue() - mn) / (mx - mn) : 0.0f;
    fan.setPressure (juce::jmax (level, norm * 0.8f));   // audio wins, knob is the floor
    repaint();
}
    }

    void showPage (int page)
    {
        currentPage = page;
        tabTurbine.setToggleState (page == 0, juce::dontSendNotification);
        tabFX.setToggleState (page == 1, juce::dontSendNotification);
        tabVox.setToggleState (page == 2, juce::dontSendNotification);
        layoutPage();
    }

    void layoutPage()
    {
        const bool t = (currentPage == 0), f = (currentPage == 1), v = (currentPage == 2);
        fan.setVisible (t);        seqGrid.setVisible (t);
        slPressure.setVisible (t); slFanSpeed.setVisible (t);
        cbModel.setVisible (t);    cbFanMode.setVisible (t);
        lblModel.setVisible (t);   lblMode.setVisible (t);
        slDrive.setVisible (f);    slReso.setVisible (f);   slReverb.setVisible (f);
        bluePill.setVisible (v);   redPill.setVisible (v);  slFormant.setVisible (v);

        const int cy = 80;
        if (t)
        {
            fan.setBounds (40, cy + 20, 260, 260);
            seqGrid.setBounds (40, cy + 300, 450, 100);
            lblModel.setBounds (550, cy + 20, 150, 20);   cbModel.setBounds (550, cy + 45, 150, 30);
            lblMode.setBounds (550, cy + 90, 150, 20);    cbFanMode.setBounds (550, cy + 115, 150, 30);
            slPressure.setBounds (750, cy + 20, 100, 140);
            slFanSpeed.setBounds (750, cy + 180, 100, 140);
        }
        else if (f)
        {
            slDrive.setBounds (200, cy + 50, 120, 150);
            slReso.setBounds (400, cy + 50, 120, 150);
            slReverb.setBounds (600, cy + 50, 120, 150);
        }
        else
        {
            bluePill.setBounds (200, cy + 50, 200, 50);
            redPill.setBounds (450, cy + 50, 200, 50);
            slFormant.setBounds (350, cy + 150, 120, 150);
        }
    }

    // Attaches by parameter name/ID first, then falls back to parameter order
    // so every control moves a real, automatable parameter.
    void wireParameters()
    {
        auto& params = processor.getParameters();
        std::set<juce::AudioProcessorParameter*> used;
        std::set<juce::Slider*> sDone;
        std::set<juce::ComboBox*> cDone;
        std::set<juce::Button*> bDone;

        auto matches = [] (juce::AudioProcessorParameter* p, std::initializer_list<const char*> keys)
        {
            const auto id = p->getParameterID().toLowerCase();
            const auto nm = p->getName (32).toLowerCase();
            for (auto k : keys) if (id.contains (k) || nm.contains (k)) return true;
            return false;
        };
        auto attachSlider = [&] (juce::Slider& s, std::initializer_list<const char*> keys)
        {
            for (auto* p : params)
                if (! used.count (p) && matches (p, keys))
                    if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
                    {
                        attachments.add (new juce::SliderParameterAttachment (*rp, s, nullptr));
                        used.insert (p); sDone.insert (&s);
                        s.setName (rp->getName (24));
                        return;
                    }
        };
        attachSlider (slPressure, { "pressure", "air", "blow" });
        attachSlider (slFanSpeed, { "fanspeed", "fan_speed", "speed", "rpm" });
        attachSlider (slDrive,    { "drive", "dist" });
        attachSlider (slReso,     { "reso", "res" });
        attachSlider (slReverb,   { "reverb", "verb", "tunnel" });
        attachSlider (slFormant,  { "formant" });

        for (auto* p : params)
        {
            if (used.count (p)) continue;
            if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (p))
            {
                if (! cDone.count (&cbModel) && matches (p, { "model", "flute", "layer", "instrument" }))
                    { comboAttachments.add (new juce::ComboBoxParameterAttachment (*cp, cbModel)); used.insert (p); cDone.insert (&cbModel); }
                else if (! cDone.count (&cbFanMode) && matches (p, { "fanmode", "fan_mode", "mode", "flutter" }))
                    { comboAttachments.add (new juce::ComboBoxParameterAttachment (*cp, cbFanMode)); used.insert (p); cDone.insert (&cbFanMode); }
            }
            else if (auto* bp = dynamic_cast<juce::AudioParameterBool*> (p))
            {
                if (! bDone.count (&bluePill) && matches (p, { "vocoder", "blue" }))
                    { buttonAttachments.add (new juce::ButtonParameterAttachment (*bp, bluePill)); used.insert (p); bDone.insert (&bluePill); }
                else if (! bDone.count (&redPill) && matches (p, { "tune", "red" }))
                    { buttonAttachments.add (new juce::ButtonParameterAttachment (*bp, redPill)); used.insert (p); bDone.insert (&redPill); }
            }
        }

        // Fallbacks: nothing left dead
        juce::Slider* order[] = { &slPressure, &slFanSpeed, &slDrive, &slReso, &slReverb, &slFormant };
        for (auto* s : order)
        {
            if (sDone.count (s)) continue;
            for (auto* p : params)
                if (! used.count (p))
                    if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
                    {
                        attachments.add (new juce::SliderParameterAttachment (*rp, *s, nullptr));
                        used.insert (p); sDone.insert (s);
                        s->setName (rp->getName (24));
                        break;
                    }
        }
        for (auto* c : { &cbModel, &cbFanMode })
        {
            if (cDone.count (c)) continue;
            for (auto* p : params)
                if (! used.count (p))
                    if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (p))
                    { comboAttachments.add (new juce::ComboBoxParameterAttachment (*cp, *c)); used.insert (p); cDone.insert (c); break; }
        }
        for (auto* b : { &bluePill, &redPill })
        {
            if (bDone.count (b)) continue;
            for (auto* p : params)
                if (! used.count (p))
                    if (auto* bp = dynamic_cast<juce::AudioParameterBool*> (p))
                    { buttonAttachments.add (new juce::ButtonParameterAttachment (*bp, *b)); used.insert (p); bDone.insert (b); break; }
        }
    }

    juce::AudioProcessor& processor;
    TurbineUI::AlienLookAndFeel alienLaf;
    TurbineUI::CockpitBackground bg;
    TurbineUI::AirflowFan fan;
    TurbineUI::StepSeqGrid seqGrid;

    juce::Label titleLabel, vstChip, lblModel, lblMode;
    juce::TextButton tabTurbine, tabFX, tabVox, bluePill, redPill;
    juce::Slider slPressure, slFanSpeed, slDrive, slReso, slReverb, slFormant;
    juce::ComboBox cbModel, cbFanMode;

    juce::OwnedArray<juce::SliderParameterAttachment> attachments;
    juce::OwnedArray<juce::ComboBoxParameterAttachment> comboAttachments;
    juce::OwnedArray<juce::ButtonParameterAttachment> buttonAttachments;
    int currentPage = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TurbineCoreAudioProcessorEditor)
};
