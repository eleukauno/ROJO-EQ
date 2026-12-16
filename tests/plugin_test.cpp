#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>

static void set (juce::AudioProcessorValueTreeState& s, const char* id, float v)
{ auto* p = s.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const double fs = 48000.0; const int block = 512;
    RojoEqProcessor p; p.setPlayConfigDetails (2, 2, fs, block);
    p.setCurrentProgram (0); p.prepareToPlay (fs, block);
    bool ok = true;
    auto check = [&] (const char* what, float got, float want, float tol)
    {
        const bool g = std::abs (got - want) <= tol; ok &= g;
        std::printf ("%-38s %7.2f dB (esperado %6.1f) %s\n", what, got, want, g ? "ok" : "<-- MAL");
    };
    check ("Plano @1k", p.magnitudeAt (1000), 0, 0.05f);
    set (p.apvts, "midg", 18); set (p.apvts, "midf", 3); p.prepareToPlay (fs, block);
    check ("Medios +18 @3.2k", p.magnitudeAt (3200), 18, 0.3f);
    set (p.apvts, "hiq", 1); p.prepareToPlay (fs, block);
    check ("Hi-Q: +18 @3.2k", p.magnitudeAt (3200), 18, 0.3f);
    std::printf ("   ancho: @1.6k normal vs hi-q -> ");
    set (p.apvts, "hiq", 0); p.prepareToPlay (fs, block); float a = p.magnitudeAt (1600);
    set (p.apvts, "hiq", 1); p.prepareToPlay (fs, block); float b = p.magnitudeAt (1600);
    std::printf ("%.1f vs %.1f dB\n", a, b); ok &= b < a;
    p.setCurrentProgram (0);
    set (p.apvts, "hpf", 2); p.prepareToPlay (fs, block);
    check ("HPF 80 @80 Hz", p.magnitudeAt (80), -3, 1.0f);
    check ("HPF 80 @40 Hz (18 dB/oct)", p.magnitudeAt (40), -18, 2.5f);
    p.setCurrentProgram (0); set (p.apvts, "lowg", 16); set (p.apvts, "lowf", 2); p.prepareToPlay (fs, block);
    check ("Graves +16 @20 Hz", p.magnitudeAt (20), 16, 1.0f);
    std::printf ("   bump/dip del shelf: @200 Hz %.2f dB, @400 Hz %.2f dB\n", p.magnitudeAt (200), p.magnitudeAt (400));
    p.setCurrentProgram (0); set (p.apvts, "highg", 16); p.prepareToPlay (fs, block);
    check ("Agudos +16 @20k", p.magnitudeAt (20000), 15, 2.0f);
    std::printf ("Latencia: %d\n", p.getLatencySamples());

    juce::AudioBuffer<float> buf (2, (int) fs * 2); juce::Random rnd (3); juce::MidiBuffer m;
    for (int pr = 0; pr < p.getNumPrograms(); ++pr)
    {
        p.setCurrentProgram (pr); p.prepareToPlay (fs, block);
        for (int c = 0; c < 2; ++c) for (int s = 0; s < buf.getNumSamples(); ++s) buf.setSample (c, s, (rnd.nextFloat() * 2 - 1) * 0.3f);
        const float inR = buf.getRMSLevel (0, 0, buf.getNumSamples());
        for (int pos = 0; pos < buf.getNumSamples(); pos += block)
        { juce::AudioBuffer<float> sub (buf.getArrayOfWritePointers(), 2, pos, juce::jmin (block, buf.getNumSamples() - pos)); p.processBlock (sub, m); }
        bool fin = true; for (int s = 0; s < buf.getNumSamples(); ++s) if (! std::isfinite (buf.getSample (0, s))) fin = false;
        std::printf ("%-28s RMS %6.1f -> %6.1f dB %s\n", p.getProgramName (pr).toRawUTF8(), juce::Decibels::gainToDecibels (inR),
                     juce::Decibels::gainToDecibels (buf.getRMSLevel (0, 0, buf.getNumSamples())), fin ? "" : "NaN!");
        ok &= fin;
    }
    if (argc > 1)
    {
        p.setCurrentProgram (1);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        p.meterOut.store (0.6f);
        for (int i = 0; i < 5; ++i) dynamic_cast<RojoEqEditor*> (ed.get())->timerCallback();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (argv[1]); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    }
    std::printf (ok ? "TODO OK\n" : "FALLO\n");
    return ok ? 0 : 1;
}
