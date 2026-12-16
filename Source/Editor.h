#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <memory>
#include <set>
#include <vector>
#include "Ui.h"   // the TurbineUI namespace block (CockpitBackground / AirflowFan / StepSeqGrid)

// If createEditor() in Processor.cpp returns a different class name,
// rename THIS class to match it (name only, nothing else).
class TurbineEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
{
public:
    // Your Processor.cpp can push audio peak here each block (optional):
    //   if (auto* ed = dynamic_cast<TurbineEditor*>(getActiveEditor()))
    //       ed->outputLevel.store (peak);
    std::atomic<float> outputLevel { 0.0f };

    explicit TurbineEditor (juce::AudioProcessor& p)
        : AudioProcessorEditor (p)
    {
        addAndMakeVisible (bg);
        addAndMakeVisible (fan);
        addAndMakeVisible (seqGrid);

        // ---- sliders ----
        auto setupRotary = [this] (juce::Slider& s, const juce::String& name)
        {
            s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 16);
            s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xff39ff5a));
            s.setColour (juce::Slider::thumbColourId, juce::Colour (0xff54ff7a));
            s.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xff54ff7a));
            s.setName (name);
            addAndMakeVisible (s);
        };
        auto setupVertical = [this] (juce::Slider& s, const juce::String& name)
        {
            s.setSliderStyle (juce::Slider::LinearVertical);
            s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 16);
            s.setColour (juce::Slider::trackColourId, juce::Colour (0xff39ff5a));
            s.setColour (juce::Slider::thumbColourId, juce::Colour (0xff54ff7a));
            s.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xff54ff7a));
            s.setName (name);
            addAndMakeVisible (s);
        };
        setupVertical (slPressure, "AIR PRESSURE");
        setupVertical (slFanSpeed, "FAN SPEED");
        setupRotary (slDrive, "DRIVE");
        setupRotary (slReso, "RESONANCE");
        setupRotary (slReverb, "REVERB");
        setupRotary (slFormant, "FORMANT");

        // ---- combos ----
        auto setupCombo = [this] (juce::ComboBox& c, const juce::StringArray& items)
        {
            c.addItemList (items, 1);
            c.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff03140a));
            c.setColour (juce::ComboBox::textColourId, juce::Colour (0xff54ff7a));
            c.setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff2a332a));
            c.setColour (juce::ComboBox::arrowColourId, juce::Colour (0xff39ff5a));
            addAndMakeVisible (c);
        };
        setupCombo (cbModel, { "BAMBOO", "PAN", "SHELL", "CLAY", "WOOD" });
        setupCombo (cbFanMode, { "CONTINUOUS", "INTERMITTENT", "TURBO BURST",
                                 "PRESSURE PULSE", "REVERSE THRUST", "STALL & RECOVER" });

        // ---- pills + tabs ----
        auto setupButton = [this] (juce::TextButton& b, const juce::String& txt, juce::Colour col)
        {
            b.setButtonText (txt);
            b.setColour (juce::TextButton::buttonColourId, col);
            b.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
            b.setClickingTogglesState (true);
            addAndMakeVisible (b);
        };
        setupButton (bluePill, "BLUE PILL / VOCODER", juce::Colour (0xff1f4fd2));
        setupButton (redPill,  "RED PILL / AUTO-TUNE", juce::Colour (0xffd21f1f));
        setupButton (tabTurbine, "TURBINE", juce::Colour (0xff1d7a30));
        setupButton (tabFX, "FX RACK", juce::Colour (0xff1d7a30));
        setupButton (tabVox, "VOX MATRIX", juce::Colour (0xff1d7a30));
        tabTurbine.onClick = [this] { showPage (0); };
        tabFX.onClick      = [this] { showPage (1); };
        tabVox.onClick     = [this] { showPage (2); };

        // ---- labels ----
        const juce::StringArray names { "AIR PRESSURE", "FAN SPEED", "DRIVE", "RESONANCE",
                                        "REVERB", "FORMANT", "WIND MODEL", "FAN MODE" };
        for (int i = 0; i < 8; ++i)
        {
            lbl[(size_t) i].setText (names[i], juce::dontSendNotification);
            lbl[(size_t) i].setFont (juce::Font (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
            lbl[(size_t) i].setColour (juce::Label::textColourId, juce::Colour (0xff54ff7a));
            lbl[(size_t) i].setJustificationType (juce::Justification::centred);
            addAndMakeVisible (lbl[(size_t) i]);
        }

        // ---- 16-step airflow sequencer hook ----
        seqGrid.onChange = [this] (int step, int value)
        {
            seqSteps[(size_t) step] = value;
            // WIRE HERE: push step/value into your airflow engine, e.g.
            // getAudioProcessor().setAirflowStep (step, value);
        };

        wireParameters();
        setSize (960, 620);
        showPage (0);
        startTimerHz (30);
    }

    ~TurbineEditor() override { stopTimer(); }

    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff040704)); }

    void resized() override
    {
        bg.setBounds (getLocalBounds());
        tabTurbine.setBounds (300, 12, 110, 26);
        tabFX.setBounds (420, 12, 110, 26);
        tabVox.setBounds (540, 12, 110, 26);
        layout();
    }

private:
    void timerCallback() override
    {
        float level = outputLevel.load();
        // Until the processor feeds outputLevel, the fan follows the pressure knob:
        float drive = juce::jmax (level, (float) slPressure.getValue() * 0.8f);
        fan.setPressure (drive);
        outputLevel.store (level * 0.85f);
        repaint();
    }

    void showPage (int p)
    {
        page = p;
        tabTurbine.setToggleState (p == 0, juce::dontSendNotification);
        tabFX.setToggleState (p == 1, juce::dontSendNotification);
        tabVox.setToggleState (p == 2, juce::dontSendNotification);
        layout();
        repaint();
    }

    void layout()
    {
        const bool t = (page == 0), f = (page == 1), v = (page == 2);
        fan.setVisible (t);        seqGrid.setVisible (t);
        slPressure.setVisible (t); slFanSpeed.setVisible (t);
        cbModel.setVisible (t);    cbFanMode.setVisible (t);
        slDrive.setVisible (f);    slReso.setVisible (f);   slReverb.setVisible (f);
        slFormant.setVisible (v);  bluePill.setVisible (v); redPill.setVisible (v);
        lbl[0].setVisible (t); lbl[1].setVisible (t); lbl[6].setVisible (t); lbl[7].setVisible (t);
        lbl[2].setVisible (f); lbl[3].setVisible (f); lbl[4].setVisible (f);
        lbl[5].setVisible (v);

        if (t)
        {
            fan.setBounds (40, 150, 240, 240);
            seqGrid.setBounds (40, 410, 430, 90);
            lbl[0].setBounds (520, 140, 60, 16);  slPressure.setBounds (520, 160, 60, 220);
            lbl[1].setBounds (600, 140, 60, 16);  slFanSpeed.setBounds (600, 160, 60, 220);
            lbl[6].setBounds (690, 140, 180, 16); cbModel.setBounds (690, 160, 180, 26);
            lbl[7].setBounds (690, 200, 180, 16); cbFanMode.setBounds (690, 220, 180, 26);
        }
        else if (f)
        {
            lbl[2].setBounds (250, 200, 120, 16); slDrive.setBounds (250, 220, 120, 120);
            lbl[3].setBounds (420, 200, 120, 16); slReso.setBounds (420, 220, 120, 120);
            lbl[4].setBounds (590, 200, 120, 16); slReverb.setBounds (590, 220, 120, 120);
        }
        else
        {
            bluePill.setBounds (250, 180, 200, 40);
            redPill.setBounds (500, 180, 200, 40);
            lbl[5].setBounds (420, 260, 120, 16); slFormant.setBounds (420, 280, 120, 120);
        }
    }

    // Attaches controls to your EXISTING parameters by name/ID, then falls
    // back to parameter order so nothing is left dead. Add your real IDs
    // from Params.h to the key lists below for exact matching.
    void wireParameters()
    {
        auto& params = getAudioProcessor().getParameters();
        std::set<juce::AudioProcessorParameter*> used;
        std::set<juce::Slider*> done;

        auto attachSlider = [&] (juce::Slider& s, std::initializer_list<const char*> keys)
        {
            for (auto* par : params)
            {
                if (used.count (par)) continue;
                auto id = par->getParameterID().toLowerCase();
                auto nm = par->getName (32).toLowerCase();
                for (auto k : keys)
                    if (id.contains (k) || nm.contains (k))
                        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (par))
                        {
                            sAtt.push_back (std::make_unique<juce::SliderParameterAttachment> (*rp, s));
                            used.insert (par); done.insert (&s);
                            return;
                        }
            }
        };
        attachSlider (slPressure, { "pressure", "air", "blow" });
        attachSlider (slFanSpeed, { "fanspeed", "fan_speed", "speed", "rpm" });
        attachSlider (slDrive,    { "drive", "dist" });
        attachSlider (slReso,     { "reso", "res" });
        attachSlider (slReverb,   { "reverb", "verb", "tunnel" });
        attachSlider (slFormant,  { "formant" });

        for (auto* par : params)
        {
            if (used.count (par)) continue;
            auto id = par->getParameterID().toLowerCase();
            auto nm = par->getName (32).toLowerCase();
            if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (par))
            {
                if (id.contains ("model") || nm.contains ("model") || nm.contains ("flute"))
                    { cAtt.push_back (std::make_unique<juce::ComboBoxParameterAttachment> (*cp, cbModel)); used.insert (par); }
                else if (id.contains ("mode") || nm.contains ("mode") || nm.contains ("flutter"))
                    { cAtt.push_back (std::make_unique<juce::ComboBoxParameterAttachment> (*cp, cbFanMode)); used.insert (par); }
            }
            else if (auto* bp = dynamic_cast<juce::AudioParameterBool*> (par))
            {
                if (id.contains ("vocoder") || nm.contains ("vocoder") || nm.contains ("blue"))
                    { bAtt.push_back (std::make_unique<juce::ButtonParameterAttachment> (*bp, bluePill)); used.insert (par); }
                else if (id.contains ("tune") || nm.contains ("tune") || nm.contains ("red"))
                    { bAtt.push_back (std::make_unique<juce::ButtonParameterAttachment> (*bp, redPill)); used.insert (par); }
            }
        }

        // Fallback: any control still unattached gets the next unused parameter,
        // so every knob on the skin moves a real, automatable parameter.
        std::array<juce::Slider*, 6> order { &slPressure, &slFanSpeed, &slDrive, &slReso, &slReverb, &slFormant };
        for (auto* s : order)
        {
            if (done.count (s)) continue;
            for (auto* par : params)
            {
                if (used.count (par)) continue;
                if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (par))
                {
                    sAtt.push_back (std::make_unique<juce::SliderParameterAttachment> (*rp, *s));
                    used.insert (par); done.insert (s);
                    break;
                }
            }
        }
    }

    // ---- members ----
    TurbineUI::CockpitBackground bg;
    TurbineUI::AirflowFan fan;
    TurbineUI::StepSeqGrid seqGrid;
    std::array<int, 16> seqSteps {};

    juce::Slider slPressure, slFanSpeed, slDrive, slReso, slReverb, slFormant;
    juce::ComboBox cbModel, cbFanMode;
    juce::TextButton bluePill, redPill, tabTurbine, tabFX, tabVox;
    std::array<juce::Label, 8> lbl;

    std::vector<std::unique_ptr<juce::SliderParameterAttachment>> sAtt;
    std::vector<std::unique_ptr<juce::ComboBoxParameterAttachment>> cAtt;
    std::vector<std::unique_ptr<juce::ButtonParameterAttachment>> bAtt;
    int page = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TurbineEditor)
};
