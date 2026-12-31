#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout NiveladorProcessor::layout()
{
    using F = juce::AudioParameterFloat;
    return {
        std::make_unique<F> (juce::ParameterID { "target", 1 }, "RMS Objetivo",
                             juce::NormalisableRange<float> (-30.0f, -3.0f, 0.1f), -15.0f),
        std::make_unique<F> (juce::ParameterID { "speed", 1 }, "Velocidad",
                             juce::NormalisableRange<float> (0.5f, 4.0f, 0.01f), 1.0f),
        std::make_unique<F> (juce::ParameterID { "sens", 1 }, "Sensibilidad",
                             juce::NormalisableRange<float> (0.0f, 100.0f, 1.0f), 50.0f),
        std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "autoref", 1 },
                                                    "Referencia = 1a vocal", true)
    };
}

NiveladorProcessor::NiveladorProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", layout()) {}

bool NiveladorProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == l.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void NiveladorProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate, getTotalNumOutputChannels());
    loadRequested = true;
    setLatencySamples (engine.latency());   // FL Studio lo compensa (PDC)
}

void NiveladorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    engine.targetDb        = apvts.getRawParameterValue ("target")->load();
    engine.speed           = apvts.getRawParameterValue ("speed")->load();
    engine.sensitivity     = apvts.getRawParameterValue ("sens")->load();
    engine.firstVowelIsRef = apvts.getRawParameterValue ("autoref")->load() > 0.5f;

    if (loadRequested.exchange (false))
    {
        engine.hasRef = storedHasRef.load();
        engine.refDb = storedRef.load();
    }
    if (resetRequested.exchange (false))
        engine.resetReference();

    auto* const* data = buffer.getArrayOfWritePointers();
    for (int i = 0; i < buffer.getNumSamples(); ++i)
        engine.processFrame (data, buffer.getNumChannels(), i);

    storedRef = engine.refDb;       storedHasRef = engine.hasRef;
    meterIn = engine.inDb;          meterOut = engine.outDb;
    meterGain = engine.gainDb;      meterTarget = engine.effectiveTarget();
}

void NiveladorProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("ref", storedRef.load(), nullptr);
    state.setProperty ("hasRef", storedHasRef.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void NiveladorProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        storedRef = (float) state.getProperty ("ref", -15.0);
        storedHasRef = (bool) state.getProperty ("hasRef", false);
        apvts.replaceState (state);
        loadRequested = true;
    }
}

juce::AudioProcessorEditor* NiveladorProcessor::createEditor() { return new NiveladorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()       { return new NiveladorProcessor(); }
