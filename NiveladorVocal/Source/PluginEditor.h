#pragma once
#include "PluginProcessor.h"

class NiveladorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit NiveladorEditor (NiveladorProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    NiveladorProcessor& proc;
    juce::Slider knobs[3];
    juce::Label labels[3];
    juce::ToggleButton autoRef { "Referencia = 1a vocal" };
    juce::TextButton resetRef { "Nueva referencia" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach[3];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoAttach;
    float needle = -100.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NiveladorEditor)
};
