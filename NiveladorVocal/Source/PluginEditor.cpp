#include "PluginEditor.h"

NiveladorEditor::NiveladorEditor (NiveladorProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    const char* ids[]   = { "target", "speed", "sens" };
    const char* names[] = { "RMS Objetivo (dB)", "Velocidad (x)", "Sensibilidad" };

    for (int i = 0; i < 3; ++i)
    {
        knobs[i].setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knobs[i].setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
        addAndMakeVisible (knobs[i]);
        labels[i].setText (names[i], juce::dontSendNotification);
        labels[i].setJustificationType (juce::Justification::centred);
        addAndMakeVisible (labels[i]);
        attach[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], knobs[i]);
    }

    addAndMakeVisible (autoRef);
    addAndMakeVisible (resetRef);
    autoAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "autoref", autoRef);
    resetRef.onClick = [this] { proc.resetRequested = true; };

    setSize (520, 440);
    startTimerHz (30);
}

void NiveladorEditor::timerCallback()
{
    const float out = proc.meterOut.load();
    needle = (needle < -60.0f || out < -60.0f) ? out : needle + 0.3f * (out - needle);
    knobs[0].setEnabled (! autoRef.getToggleState());
    repaint();
}

void NiveladorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff15171c));
    g.setColour (juce::Colours::white);
    g.setFont (18.0f);
    g.drawText ("NIVELADOR VOCAL RMS", 0, 8, getWidth(), 24, juce::Justification::centred);

    // Escala -15..-1; se amplia hacia abajo solo si el objetivo es menor de -15
    const float target = proc.meterTarget.load();
    const float lo = juce::jmin (-15.0f, std::floor (target) - 3.0f), hi = -1.0f;
    const juce::Point<float> c (260.0f, 235.0f);
    const float r = 170.0f;

    auto angle = [=] (float db) { return juce::jmap (juce::jlimit (lo, hi, db), lo, hi, -1.05f, 1.05f); };
    auto point = [=] (float db, float radius) { return c.getPointOnCircumference (radius, angle (db)); };

    g.setFont (12.0f);
    const int step = lo < -20.0f ? 2 : 1;
    for (int db = -1; db >= (int) lo; --db)
    {
        g.setColour (juce::Colours::lightgrey);
        g.drawLine ({ point ((float) db, r - 10.0f), point ((float) db, r) }, 1.5f);
        if ((-db - 1) % step == 0)
        {
            const auto t = point ((float) db, r + 14.0f);
            g.drawText (juce::String (db), juce::Rectangle<float> (30.0f, 16.0f).withCentre (t),
                        juce::Justification::centred);
        }
    }

    g.setColour (juce::Colours::limegreen);                 // marca del objetivo
    g.drawLine ({ point (target, r - 28.0f), point (target, r + 2.0f) }, 5.0f);

    if (needle > -60.0f)                                    // RMS real tras la ganancia
    {
        g.setColour (juce::Colours::orangered);
        g.drawLine ({ c, point (needle, r - 14.0f) }, 3.0f);
    }
    g.fillEllipse (juce::Rectangle<float> (14.0f, 14.0f).withCentre (c));

    auto show = [] (float db) { return db < -60.0f ? juce::String ("--") : juce::String (db, 1); };
    g.setColour (juce::Colours::white);
    g.setFont (14.0f);
    g.drawText ("Entrada " + show (proc.meterIn.load()) + "   |   Ganancia " + juce::String (proc.meterGain.load(), 1)
                + " dB   |   Objetivo " + juce::String (target, 1), 0, 248, getWidth(), 20,
                juce::Justification::centred);
}

void NiveladorEditor::resized()
{
    for (int i = 0; i < 3; ++i)
    {
        labels[i].setBounds (30 + i * 160, 275, 140, 20);
        knobs[i].setBounds (30 + i * 160, 297, 140, 95);
    }
    autoRef.setBounds (60, 402, 210, 26);
    resetRef.setBounds (300, 402, 160, 26);
}
