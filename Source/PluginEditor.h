#pragma once
#include "PluginProcessor.h"
#include "ScalableEditor.h"

// Columna de LEDs de salida
class LedMeter : public juce::Component
{
public:
    void setLevel (float lin)
    {
        const float db = juce::Decibels::gainToDecibels (lin, -60.0f);
        level = db > level ? db : level - 1.5f;
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        const float steps[] = { -36, -24, -18, -12, -6, -3, 0 };
        auto r = getLocalBounds().toFloat();
        const float h = r.getHeight() / 7.0f;
        for (int i = 0; i < 7; ++i)
        {
            auto led = juce::Rectangle<float> (r.getX(), r.getBottom() - (i + 1) * h, r.getWidth(), h).reduced (1.5f, 2.0f);
            const bool on = level >= steps[i];
            const auto col = i >= 6 ? juce::Colour (0xffff3b30) : i >= 4 ? juce::Colour (0xffffb020) : juce::Colour (0xfff2efe0);
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillRoundedRectangle (led.translated (0, 1), 2.0f);
            g.setColour (on ? col : col.withAlpha (0.12f).overlaidWith (juce::Colour (0x40000000)));
            g.fillRoundedRectangle (led, 2.0f);
        }
    }
private:
    float level = -60.0f;
};

class RojoEqPanel : public juce::Component, private juce::Timer
{
public:
    explicit RojoEqPanel (RojoEqProcessor&);
    ~RojoEqPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    RojoEqProcessor& proc;
    LookRojo look;

    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };

    RojoKnob hpf   { "High Pass",       { "OFF", "50", "80", "160", "300" } };
    RojoKnob lowF  { "Frecuencia (Hz)", { "OFF", "35", "60", "110", "220" } };
    RojoKnob lowG  { "Ganancia",        { "-16", "-8", "0", "+8", "+16" } };
    RojoKnob midF  { "Frecuencia (kHz)",{ ".36", ".7", "1.6", "3.2", "4.8", "7.2" } };
    RojoKnob midG  { "Ganancia",        { "-18", "-9", "0", "+9", "+18" } };
    RojoKnob highG { "Ganancia",        { "-16", "-8", "0", "+8", "+16" } };
    RojoKnob out   { "Output",          { "-12", "-6", "0", "+6", "+12" } };

    juce::ToggleButton hiQ { "HI-Q" }, eqIn { "EQ IN" }, phase { "FASE" }, color { "TRAFO" };
    LedMeter meter;

    juce::Rectangle<int> secFilt, secLow, secMid, secHigh, secOut;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> bAtt;
    int lastPresetStamp = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RojoEqPanel)
};

// editor escalable que envuelve al panel
class RojoEqEditor : public ScalableEditor<RojoEqPanel, RojoEqProcessor>
{
public:
    using ScalableEditor::ScalableEditor;
    void timerCallback() { getPanel().timerCallback(); }
};
