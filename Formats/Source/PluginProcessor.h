#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

class FormatsProcessor : public juce::AudioProcessor
{
public:
    FormatsProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock; using juce::AudioProcessor::processBlockBypassed;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return nullptr; }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Formats"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    fm::Settings settings() const;                                      // valores actuales de todos los controles
    static juce::String id (int fmt, const char* what) { return juce::String (fm::formats[fmt].id) + "_" + what; }
    static juce::String knobId (int fmt, int k) { return id (fmt, "k") + juce::String (k); }
    static juce::String knobText (int kind, float v);
    static float knobValue (int kind, const juce::String&);

    juce::AudioProcessorValueTreeState state;
    struct Meter { std::atomic<float> peak { 0 }, mean { 0 }; };
    Meter meters[2][2];                                                 // [IN, OUT][L, R]
    std::atomic<double> rate { 48000 }; std::atomic<int> block { 0 }, bits { 32 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    struct Raw { std::atomic<float>* type; std::atomic<float>* a; std::atomic<float>* b; std::atomic<float>* k[8]; } raw[4]; std::atomic<float>* fmtP; std::atomic<float>* emuP; std::atomic<float>* runP; std::atomic<float>* inP; std::atomic<float>* outP;
    void meterOut (const juce::AudioBuffer<float>&);
    fm::Engine engine; juce::AudioBuffer<float> work; double meanOut[2] {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FormatsProcessor)
};
