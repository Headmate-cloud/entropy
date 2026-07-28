#pragma once

#include <JuceHeader.h>
#include "SynthVoice.h"

//==============================================================================
class EntropyAudioProcessor : public juce::AudioProcessor
{
public:
    EntropyAudioProcessor();
    ~EntropyAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Entropy"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Called by the editor's Generate button.
    void generate (int category);

    // Ring buffer of the final (post-FX) output, for the editor's waveform scope.
    // Written from the audio thread, read from the message thread without locking —
    // fine for a purely visual display; worst case is a torn frame once in a while.
    static constexpr int scopeSize = 512;
    void readScope (float* dest) const noexcept
    {
        for (int i = 0; i < scopeSize; ++i)
            dest[i] = scopeBuffer[(size_t) i];
    }

    juce::AudioProcessorValueTreeState apvts;

    // Persisted so the editor's category box survives reopening.
    juce::Value lastCategory;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void refreshParams();

    juce::Synthesiser synth;
    SynthParams params;
    juce::Random rng;

    // Global effects chain
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine { 4 * 192000 };
    float maxDelaySeconds = 4.0f;

    // Host tempo, refreshed each block for the LFO/delay tempo-sync modes.
    double currentBpm = 120.0;

    std::array<float, scopeSize> scopeBuffer {};
    int scopeWritePos = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EntropyAudioProcessor)
};
