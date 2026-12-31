#pragma once
#include <JuceHeader.h>
#include "Leveler.h"

class NiveladorProcessor : public juce::AudioProcessor
{
public:
    NiveladorProcessor();

    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Nivelador Vocal"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.3; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

    // Puente audio -> interfaz
    std::atomic<float> meterIn { -100.0f }, meterOut { -100.0f }, meterGain { 0.0f }, meterTarget { -15.0f };
    std::atomic<float> storedRef { -15.0f };
    std::atomic<bool> storedHasRef { false }, resetRequested { false }, loadRequested { false };

private:
    Leveler engine;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NiveladorProcessor)
};
