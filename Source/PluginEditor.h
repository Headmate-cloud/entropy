#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "EntropyLookAndFeel.h"
#include "WaveformScope.h"

//==============================================================================
class EntropyAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit EntropyAudioProcessorEditor (EntropyAudioProcessor&);
    ~EntropyAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttach  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    // Builds a labelled rotary slider bound to an APVTS parameter.
    struct Knob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<SliderAttach> attach;
    };

    void makeKnob (Knob& k, const juce::String& paramID, const juce::String& text);

    // lfoSync/delaySync and their division params are separate APVTS parameters, so the
    // single SYNC toggle + division box drive both manually rather than via an Attachment.
    void setBoolParam   (const char* id, bool value);
    void setChoiceParam (const char* id, int index);

    EntropyAudioProcessor& processor;
    EntropyLookAndFeel lookAndFeel;
    juce::Image background;

    juce::ComboBox categoryBox;
    juce::ComboBox octaveBox;
    std::unique_ptr<ComboAttach> octaveAttach;
    juce::Label waveLabel;
    juce::ComboBox waveBox;
    std::unique_ptr<ComboAttach> waveAttach;
    juce::TextButton generateButton { "GENERATE" };

    juce::TextButton syncButton { "TEMPO SYNC" };
    juce::ComboBox syncDivBox;

    WaveformScope scope;

    Knob cutoff, reso, attack, release, reverb, delay, unison, uniWidth;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EntropyAudioProcessorEditor)
};
