#pragma once
#include "Rojo.h"
#include <atomic>

// Valores fijos de los selectores (como el modulo original)
static const float kHpfFreqs[]  = { 0.f, 50.f, 80.f, 160.f, 300.f };
static const float kLowFreqs[]  = { 0.f, 35.f, 60.f, 110.f, 220.f };
static const float kMidFreqs[]  = { 360.f, 700.f, 1600.f, 3200.f, 4800.f, 7200.f };

struct EqPreset
{
    const char* name;
    int hpf, lowF; float lowG;
    int midF; float midG; bool hiQ;
    float highG; bool color; float out;
};

static const EqPreset eqPresets[] =
{
    { "Plano",                     0, 0,  0.0f, 2,  0.0f, false,  0.0f, true,   0.0f },
    { "Voz - Cuerpo y aire",       2, 3,  1.5f, 3,  3.0f, false,  4.0f, true,  -1.0f },
    { "Voz Rap - Al frente",       3, 4, -2.0f, 4,  4.0f, false,  3.0f, true,  -1.0f },
    { "Voz R&B - Suave",           2, 3,  2.0f, 2, -1.5f, false,  3.0f, true,  -0.5f },
    { "Kick - Golpe",              0, 2,  5.0f, 0, -4.0f, false,  3.0f, true,  -1.5f },
    { "Snare - Cuerpo",            2, 4,  3.0f, 4,  3.0f, false,  2.0f, true,  -1.0f },
    { "808 / Bajo",                0, 1,  4.0f, 1,  2.0f, false,  0.0f, true,  -1.5f },
    { "Guitarra acustica",         3, 4, -3.0f, 3,  2.0f, false,  3.0f, true,   0.0f },
    { "Bus de bateria",            0, 2,  2.0f, 0, -2.0f, false,  2.5f, true,  -0.5f },
    { "Master - Brillo suave",     0, 1,  1.0f, 2,  0.0f, false,  1.5f, true,  -0.5f },
};
static constexpr int numEqPresets = (int) (sizeof (eqPresets) / sizeof (eqPresets[0]));

class RojoEqProcessor : public juce::AudioProcessor
{
public:
    float uiScale = 1.0f;   // tamano de la ventana (se guarda con el proyecto)
    RojoEqProcessor();
    ~RojoEqProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ROJO-EQ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return numEqPresets; }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int i) override { return (i >= 0 && i < numEqPresets) ? eqPresets[i].name : ""; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::atomic<float> meterOut { 0.f };
    std::atomic<int> presetChanged { 0 };
    int currentPreset = 0;

    // respuesta en frecuencia (para tests): dB en f
    float magnitudeAt (float freqHz) const;

private:
    void updateFilters (bool force);

    juce::dsp::Oversampling<float> oversampling { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    double fs = 48000.0;

    rojo::Biquad hpf1[2], hpf2[2], low[2], mid[2], high[2];
    rojo::ClassA color[2];

    juce::SmoothedValue<float> lowSm, midSm, highSm, outSm;
    int lastHpf = -1, lastLowF = -1, lastMidF = -1; bool lastHiQ = false;
    float curLow = 99, curMid = 99, curHigh = 99;

    std::atomic<float>* pHpf; std::atomic<float>* pLowF; std::atomic<float>* pLowG;
    std::atomic<float>* pMidF; std::atomic<float>* pMidG; std::atomic<float>* pHiQ;
    std::atomic<float>* pHighG; std::atomic<float>* pIn; std::atomic<float>* pPhase;
    std::atomic<float>* pColor; std::atomic<float>* pOut;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RojoEqProcessor)
};
