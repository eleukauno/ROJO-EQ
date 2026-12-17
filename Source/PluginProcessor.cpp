#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

RojoEqProcessor::RojoEqProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ROJOEQ", createLayout())
{
    pHpf = apvts.getRawParameterValue ("hpf");     pLowF = apvts.getRawParameterValue ("lowf");
    pLowG = apvts.getRawParameterValue ("lowg");   pMidF = apvts.getRawParameterValue ("midf");
    pMidG = apvts.getRawParameterValue ("midg");   pHiQ = apvts.getRawParameterValue ("hiq");
    pHighG = apvts.getRawParameterValue ("highg"); pIn = apvts.getRawParameterValue ("eqin");
    pPhase = apvts.getRawParameterValue ("phase"); pColor = apvts.getRawParameterValue ("color");
    pOut = apvts.getRawParameterValue ("out");
}

APVTS::ParameterLayout RojoEqProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto db = [] (float v, int) { return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; };
    auto addG = [&] (const char* id, const char* name, float range)
    {
        p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> (-range, range, 0.1f), 0.f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (db)));
    };

    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "hpf", 1 }, "High Pass",
        juce::StringArray { "Off", "50 Hz", "80 Hz", "160 Hz", "300 Hz" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "lowf", 1 }, "Low Freq",
        juce::StringArray { "Off", "35 Hz", "60 Hz", "110 Hz", "220 Hz" }, 2));
    addG ("lowg", "Low Gain", 16.f);
    p.push_back (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "midf", 1 }, "Mid Freq",
        juce::StringArray { "360 Hz", "700 Hz", "1.6 kHz", "3.2 kHz", "4.8 kHz", "7.2 kHz" }, 3));
    addG ("midg", "Mid Gain", 18.f);
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "hiq", 1 }, "Hi-Q", false));
    addG ("highg", "High 12k", 16.f);
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "eqin", 1 }, "EQ In", true));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "phase", 1 }, "Phase", false));
    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "color", 1 }, "Transformador", true));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "out", 1 }, "Output",
        juce::NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction (db)));
    return { p.begin(), p.end() };
}

bool RojoEqProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return out == l.getMainInputChannelSet();
}

void RojoEqProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    fs = sampleRate;
    oversampling.reset();
    oversampling.initProcessing ((size_t) samplesPerBlock);
    setLatencySamples (juce::roundToInt (oversampling.getLatencyInSamples()));

    for (int c = 0; c < 2; ++c)
    {
        hpf1[c].reset(); hpf2[c].reset(); low[c].reset(); mid[c].reset(); high[c].reset();
        color[c].prepare (fs * 2.0);
    }
    for (auto* s : { &lowSm, &midSm, &highSm }) s->reset (fs, 0.03);
    lowSm.setCurrentAndTargetValue (pLowG->load());
    midSm.setCurrentAndTargetValue (pMidG->load());
    highSm.setCurrentAndTargetValue (pHighG->load());
    outSm.reset (fs, 0.03);
    outSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOut->load()));
    updateFilters (true);
}

void RojoEqProcessor::updateFilters (bool force)
{
    const int hp = (int) pHpf->load(), lf = (int) pLowF->load(), mf = (int) pMidF->load();
    const bool hq = pHiQ->load() > 0.5f;
    const float lg = lowSm.getCurrentValue(), mg = midSm.getCurrentValue(), hg = highSm.getCurrentValue();

    if (force || hp != lastHpf)
    {
        for (int c = 0; c < 2; ++c)
        {
            if (hp == 0) { hpf1[c].setPassthrough(); hpf2[c].setPassthrough(); }
            else { hpf1[c].setHighPass1 (fs, kHpfFreqs[hp]); hpf2[c].setHighPass (fs, kHpfFreqs[hp], 1.0); }   // 18 dB/oct
        }
        lastHpf = hp;
    }
    if (force || lf != lastLowF || lg != curLow)
    {
        // Q un poco mayor a 0.707: el "bump" clasico del shelf de graves
        for (auto& f : low) { if (lf == 0 || std::abs (lg) < 0.05f) f.setPassthrough(); else f.setLowShelf (fs, kLowFreqs[lf], lg, 0.95); }
        lastLowF = lf; curLow = lg;
    }
    if (force || mf != lastMidF || hq != lastHiQ || mg != curMid)
    {
        for (auto& f : mid) { if (std::abs (mg) < 0.05f) f.setPassthrough(); else f.setPeak (fs, kMidFreqs[mf], mg, hq ? 1.9 : 0.7); }
        lastMidF = mf; lastHiQ = hq; curMid = mg;
    }
    if (force || hg != curHigh)
    {
        for (auto& f : high) { if (std::abs (hg) < 0.05f) f.setPassthrough(); else f.setHighShelf (fs, 12000.0, hg, 0.6); }
        curHigh = hg;
    }
}

void RojoEqProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin (2, getTotalNumInputChannels());
    const int n = buffer.getNumSamples();
    for (int c = numCh; c < getTotalNumOutputChannels(); ++c) buffer.clear (c, 0, n);
    if (numCh == 0 || n == 0) return;

    lowSm.setTargetValue (pLowG->load());
    midSm.setTargetValue (pMidG->load());
    highSm.setTargetValue (pHighG->load());
    outSm.setTargetValue (juce::Decibels::decibelsToGain (pOut->load()) * (pPhase->load() > 0.5f ? -1.f : 1.f));
    const bool eqIn = pIn->load() > 0.5f;

    // EQ en sub-bloques de 32 muestras para mover las ganancias sin clicks
    for (int pos = 0; pos < n; pos += 32)
    {
        const int len = juce::jmin (32, n - pos);
        lowSm.skip (len); midSm.skip (len); highSm.skip (len);
        updateFilters (false);
        if (! eqIn) continue;
        for (int c = 0; c < numCh; ++c)
        {
            float* d = buffer.getWritePointer (c, pos);
            for (int i = 0; i < len; ++i)
                d[i] = high[c].process (mid[c].process (low[c].process (hpf2[c].process (hpf1[c].process (d[i])))));
        }
    }

    // color del transformador (2x)
    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) numCh, (size_t) n);
    auto up = oversampling.processSamplesUp (block);
    if (pColor->load() > 0.5f)
        for (int c = 0; c < numCh; ++c)
        {
            float* d = up.getChannelPointer ((size_t) c);
            for (size_t i = 0; i < up.getNumSamples(); ++i) d[i] = color[c].process (d[i], 0.3f);
        }
    oversampling.processSamplesDown (block);

    float pk = 0;
    for (int i = 0; i < n; ++i)
    {
        const float g = outSm.getNextValue();
        for (int c = 0; c < numCh; ++c)
        {
            float* d = buffer.getWritePointer (c);
            d[i] *= g;
            pk = juce::jmax (pk, std::abs (d[i]));
        }
    }
    meterOut.store (pk);
}

float RojoEqProcessor::magnitudeAt (float f) const
{
    if (pIn->load() < 0.5f) return 0.0f;
    const double w = juce::MathConstants<double>::twoPi * f / fs;
    const std::complex<double> z1 = std::polar (1.0, -w), z2 = std::polar (1.0, -2 * w);
    auto mag = [&] (const rojo::Biquad& b)
    {
        return std::abs ((b.b0 + b.b1 * z1 + b.b2 * z2) / (1.0 + b.a1 * z1 + b.a2 * z2));
    };
    const double m = mag (hpf1[0]) * mag (hpf2[0]) * mag (low[0]) * mag (mid[0]) * mag (high[0]);
    return (float) (20.0 * std::log10 (juce::jmax (1e-9, m)));
}

void RojoEqProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= numEqPresets) return;
    currentPreset = index;
    const auto& pr = eqPresets[index];
    auto set = [this] (const char* id, float v) { if (auto* prm = apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v)); };
    set ("hpf", (float) pr.hpf); set ("lowf", (float) pr.lowF); set ("lowg", pr.lowG);
    set ("midf", (float) pr.midF); set ("midg", pr.midG); set ("hiq", pr.hiQ ? 1.f : 0.f);
    set ("highg", pr.highG); set ("color", pr.color ? 1.f : 0.f); set ("out", pr.out); set ("eqin", 1.f);
    presetChanged.fetch_add (1);
}

void RojoEqProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    state.setProperty ("uiScale", uiScale, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void RojoEqProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentPreset = juce::jlimit (0, numEqPresets - 1, (int) vt.getProperty ("preset", 0));
            uiScale = juce::jlimit (0.6f, 2.0f, (float) vt.getProperty ("uiScale", 1.0f));
            apvts.replaceState (vt);
            presetChanged.fetch_add (1);
        }
}

juce::AudioProcessorEditor* RojoEqProcessor::createEditor() { return new RojoEqEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RojoEqProcessor(); }
