#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
// A small live oscilloscope showing the plugin's actual output signal (post-FX),
// redrawn at 30fps by polling the processor's scope ring buffer.
//==============================================================================
class WaveformScope : public juce::Component, private juce::Timer
{
public:
    explicit WaveformScope (EntropyAudioProcessor& p) : processor (p)
    {
        startTimerHz (30);
    }

    ~WaveformScope() override { stopTimer(); }

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds().toFloat();

        g.setColour (juce::Colour (0xff141519));
        g.fillRoundedRectangle (bounds, 6.0f);

        // Centre line
        g.setColour (juce::Colour (0xff2c2f36));
        g.drawHorizontalLine ((int) bounds.getCentreY(), bounds.getX() + 4.0f, bounds.getRight() - 4.0f);

        std::array<float, EntropyAudioProcessor::scopeSize> samples;
        processor.readScope (samples.data());

        juce::Path path;
        const float w = bounds.getWidth() - 8.0f;
        const float h = bounds.getHeight() - 10.0f;
        const float midY = bounds.getCentreY();

        for (size_t i = 0; i < samples.size(); ++i)
        {
            const float x = bounds.getX() + 4.0f + w * ((float) i / (float) (samples.size() - 1));
            const float y = midY - juce::jlimit (-1.0f, 1.0f, samples[i]) * (h * 0.5f);
            if (i == 0) path.startNewSubPath (x, y);
            else        path.lineTo (x, y);
        }

        // Soft chrome glow pass, then a crisp white core line
        g.setColour (juce::Colour (0xffb9bdc7).withAlpha (0.25f));
        g.strokePath (path, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xfff2f4f8));
        g.strokePath (path, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour (juce::Colour (0xff5a5e68));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);
    }

private:
    void timerCallback() override { repaint(); }

    EntropyAudioProcessor& processor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformScope)
};
