#include "PluginEditor.h"

RojoEqEditor::RojoEqEditor (RojoEqProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    auto& s = proc.apvts;
    auto knob = [&] (RojoKnob& k, const char* id) { addAndMakeVisible (k); sAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, k.slider)); };
    knob (hpf, "hpf"); knob (lowF, "lowf"); knob (lowG, "lowg"); knob (midF, "midf");
    knob (midG, "midg"); knob (highG, "highg"); knob (out, "out");

    auto btn = [&] (juce::ToggleButton& b, const char* id) { addAndMakeVisible (b); bAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, id, b)); };
    btn (hiQ, "hiq"); btn (eqIn, "eqin"); btn (phase, "phase"); btn (color, "color");
    color.setTooltip ("Color del transformador clase A");
    addAndMakeVisible (meter);

    for (int i = 0; i < numEqPresets; ++i) presetBox.addItem (eqPresets[i].name, i + 1);
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.onChange = [this] { const int i = presetBox.getSelectedId() - 1; if (i >= 0 && i != proc.getCurrentProgram()) proc.setCurrentProgram (i); };
    prevBtn.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() - 1 + numEqPresets) % numEqPresets); };
    nextBtn.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % numEqPresets); };
    addAndMakeVisible (presetBox); addAndMakeVisible (prevBtn); addAndMakeVisible (nextBtn);

    setLookAndFeel (&look);
    setSize (1130, 380);
    startTimerHz (30);
}

RojoEqEditor::~RojoEqEditor() { setLookAndFeel (nullptr); }

void RojoEqEditor::timerCallback()
{
    meter.setLevel (proc.meterOut.load());
    if (proc.presetChanged.load() != lastPresetStamp)
    {
        presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
        lastPresetStamp = proc.presetChanged.load();
    }
}

void RojoEqEditor::paint (juce::Graphics& g)
{
    rojoPaint::panel (g, getLocalBounds());
    rojoPaint::header (g, getLocalBounds().removeFromTop (46), "ROJO EQ", "ECUALIZADOR CLASE A  /  111");
    rojoPaint::section (g, secFilt, "Filtro");
    rojoPaint::section (g, secLow,  "Graves");
    rojoPaint::section (g, secMid,  "Medios");
    rojoPaint::section (g, secHigh, "Agudos 12 kHz");
    rojoPaint::section (g, secOut,  "Salida");

    rojoPaint::screw (g, 16, (float) getHeight() - 16);
    rojoPaint::screw (g, (float) getWidth() - 16, (float) getHeight() - 16);
}

void RojoEqEditor::resized()
{
    auto r = getLocalBounds();
    auto top = r.removeFromTop (46).reduced (40, 10);
    nextBtn.setBounds (top.removeFromRight (28));
    top.removeFromRight (4);
    presetBox.setBounds (top.removeFromRight (220));
    top.removeFromRight (4);
    prevBtn.setBounds (top.removeFromRight (28));

    r = r.reduced (16, 14).withTrimmedBottom (14);
    auto take = [&] (int w) { auto s = r.removeFromLeft (w); r.removeFromLeft (10); return s; };
    secFilt = take (150); secLow = take (280); secMid = take (300); secHigh = take (160); secOut = r;

    auto inner = [] (juce::Rectangle<int> s) { return s.withTrimmedTop (22).reduced (4, 4); };
    auto knobRow = [] (juce::Rectangle<int> a, std::initializer_list<RojoKnob*> ks)
    {
        const int w = a.getWidth() / (int) ks.size();
        for (auto* k : ks) k->setBounds (a.removeFromLeft (w));
    };

    {   auto a = inner (secFilt); hpf.setBounds (a.withSizeKeepingCentre (a.getWidth(), 170)); }
    {   auto a = inner (secLow);  knobRow (a.withSizeKeepingCentre (a.getWidth(), 170), { &lowF, &lowG }); }
    {
        auto a = inner (secMid);
        auto b = a.removeFromBottom (40);
        knobRow (a.withSizeKeepingCentre (a.getWidth(), 170), { &midF, &midG });
        hiQ.setBounds (b.withSizeKeepingCentre (90, 26));
    }
    {   auto a = inner (secHigh); highG.setBounds (a.withSizeKeepingCentre (a.getWidth(), 170)); }
    {
        auto a = inner (secOut);
        meter.setBounds (a.removeFromRight (18).reduced (0, 20));
        a.removeFromRight (4);
        auto btns = a.removeFromBottom (96);
        out.setBounds (a);
        for (auto* b : { &eqIn, &phase, &color }) b->setBounds (btns.removeFromTop (32).withSizeKeepingCentre (100, 26));
    }
}
