#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Randomizer.h"
#include "TempoSync.h"

//==============================================================================
static juce::NormalisableRange<float> timeRange()
{
    juce::NormalisableRange<float> r (0.001f, 4.0f, 0.0001f);
    r.setSkewForCentre (0.3f);
    return r;
}

// Every float parameter displays with at most 2 decimal places — in Entropy's own
// knobs, in DAW automation lanes, everywhere. Without this, JUCE derives the decimal
// count from each parameter's step interval, which for continuous 0..1 ranges defaults
// to 7 (e.g. "0.2000000").
static juce::AudioParameterFloatAttributes twoDecimalAttributes()
{
    return juce::AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float v, int length)
        {
            juce::String asText (v, 2);
            return length > 0 ? asText.substring (0, length) : asText;
        });
}

// Cutoff is stored in Hz but reads much nicer as kHz.
static juce::AudioParameterFloatAttributes kHzAttributes()
{
    return juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int length)
        {
            juce::String asText (v / 1000.0f, 2);
            asText << " kHz";
            return length > 0 ? asText.substring (0, length) : asText;
        })
        .withValueFromStringFunction ([] (const juce::String& text)
        {
            return text.getFloatValue() * 1000.0f;
        });
}

// For 0..1 parameters that read more naturally as a percentage (Reso, Reverb, Width).
// Whole numbers only — no decimal places.
static juce::AudioParameterFloatAttributes percentAttributes()
{
    return juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int length)
        {
            juce::String asText (juce::roundToInt (v * 100.0f));
            asText << "%";
            return length > 0 ? asText.substring (0, length) : asText;
        })
        .withValueFromStringFunction ([] (const juce::String& text)
        {
            return text.getFloatValue() / 100.0f;
        });
}

// Attack/Release are stored in seconds but read much nicer as milliseconds.
// Whole numbers only — no decimal places.
static juce::AudioParameterFloatAttributes msAttributes()
{
    return juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float v, int length)
        {
            juce::String asText (juce::roundToInt (v * 1000.0f));
            asText << " ms";
            return length > 0 ? asText.substring (0, length) : asText;
        })
        .withValueFromStringFunction ([] (const juce::String& text)
        {
            return text.getFloatValue() / 1000.0f;
        });
}

juce::AudioProcessorValueTreeState::ParameterLayout EntropyAudioProcessor::createLayout()
{
    using P  = juce::AudioParameterFloat;
    using PC = juce::AudioParameterChoice;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    const auto dp2     = twoDecimalAttributes();
    const auto kHz     = kHzAttributes();
    const auto percent = percentAttributes();
    const auto ms      = msAttributes();

    const juce::StringArray waves { "Sine", "Triangle", "Saw", "Square" };
    p.push_back (std::make_unique<PC> ("osc1wave", "Osc 1 Wave", waves, 2));
    p.push_back (std::make_unique<PC> ("osc2wave", "Osc 2 Wave", waves, 2));

    p.push_back (std::make_unique<P> ("detune",   "Detune",     juce::NormalisableRange<float> (-50.0f, 50.0f, 0.1f), 12.0f, dp2));
    p.push_back (std::make_unique<P> ("oscmix",   "Osc Mix",    juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f, dp2));
    p.push_back (std::make_unique<P> ("sublevel", "Sub",        juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f, dp2));

    p.push_back (std::make_unique<PC> ("octave", "Octave", juce::StringArray { "-2", "-1", "0", "+1", "+2" }, 2));

    juce::NormalisableRange<float> cutoffRange (20.0f, 20000.0f, 1.0f);
    cutoffRange.setSkewForCentre (1000.0f);
    p.push_back (std::make_unique<P> ("cutoff", "Cutoff", cutoffRange, 4000.0f, kHz));
    p.push_back (std::make_unique<P> ("reso",   "Resonance", juce::NormalisableRange<float> (0.0f, 1.0f), 0.2f, percent));
    p.push_back (std::make_unique<P> ("filtenv","Filter Env", juce::NormalisableRange<float> (0.0f, 1.0f), 0.3f, dp2));

    p.push_back (std::make_unique<P> ("ampA", "Amp Attack",  timeRange(), 0.01f, ms));
    p.push_back (std::make_unique<P> ("ampD", "Amp Decay",   timeRange(), 0.2f, dp2));
    p.push_back (std::make_unique<P> ("ampS", "Amp Sustain", juce::NormalisableRange<float> (0.0f, 1.0f), 0.8f, dp2));
    p.push_back (std::make_unique<P> ("ampR", "Amp Release", timeRange(), 0.4f, ms));

    p.push_back (std::make_unique<P> ("filtA", "Filt Attack",  timeRange(), 0.01f, dp2));
    p.push_back (std::make_unique<P> ("filtD", "Filt Decay",   timeRange(), 0.3f, dp2));
    p.push_back (std::make_unique<P> ("filtS", "Filt Sustain", juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f, dp2));
    p.push_back (std::make_unique<P> ("filtR", "Filt Release", timeRange(), 0.4f, dp2));

    juce::NormalisableRange<float> lfoRange (0.01f, 12.0f, 0.01f);
    lfoRange.setSkewForCentre (1.0f);
    p.push_back (std::make_unique<P> ("lforate",   "LFO Rate",      lfoRange, 0.5f, dp2));
    p.push_back (std::make_unique<P> ("lfofilter", "LFO to Filter", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f, dp2));
    p.push_back (std::make_unique<P> ("lfopitch",  "LFO to Pitch",  juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f, dp2));

    p.push_back (std::make_unique<P> ("chorus", "Chorus", juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f, dp2));
    p.push_back (std::make_unique<P> ("reverb", "Reverb", juce::NormalisableRange<float> (0.0f, 1.0f), 0.2f, percent));
    p.push_back (std::make_unique<P> ("delay",  "Delay",  juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f, dp2));

    p.push_back (std::make_unique<P> ("gain", "Gain", juce::NormalisableRange<float> (-24.0f, 6.0f, 0.1f), 0.0f, dp2));

    // Unison / supersaw stack (osc1 becomes a detuned+panned voice bank above 1 voice).
    p.push_back (std::make_unique<P> ("unison",    "Unison Voices", juce::NormalisableRange<float> (1.0f, 7.0f, 1.0f), 1.0f, dp2));
    p.push_back (std::make_unique<P> ("unidetune", "Unison Detune", juce::NormalisableRange<float> (0.0f, 50.0f, 0.1f), 15.0f, dp2));
    p.push_back (std::make_unique<P> ("uniwidth",  "Unison Width",  juce::NormalisableRange<float> (0.0f, 1.0f), 0.6f, percent));

    // Tempo sync for the LFO rate and the delay time — locks either to the host BPM
    // in musical note divisions instead of free Hz / seconds.
    p.push_back (std::make_unique<juce::AudioParameterBool> ("lfosync", "LFO Sync", false));
    p.push_back (std::make_unique<PC> ("lfosyncdiv", "LFO Sync Division", TempoSync::divisionNames(), 2));
    p.push_back (std::make_unique<juce::AudioParameterBool> ("delaysync", "Delay Sync", false));
    p.push_back (std::make_unique<PC> ("delaysyncdiv", "Delay Sync Division", TempoSync::divisionNames(), 4));

    return { p.begin(), p.end() };
}

//==============================================================================
EntropyAudioProcessor::EntropyAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    synth.addSound (new SynthSound());
    for (int i = 0; i < 8; ++i)
        synth.addVoice (new SynthVoice (params));

    lastCategory.setValue (0);
}

//==============================================================================
bool EntropyAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void EntropyAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);
    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* v = dynamic_cast<SynthVoice*> (synth.getVoice (i)))
            v->prepare (sampleRate, samplesPerBlock, 2);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };
    chorus.prepare (spec);
    reverb.prepare (spec);
    delayLine.prepare (spec);
    // Long enough for a whole-note (4-beat) synced delay down to ~60 BPM.
    maxDelaySeconds = 4.0f;
    delayLine.setMaximumDelayInSamples ((int) (sampleRate * maxDelaySeconds));
    delayLine.setDelay ((float) (sampleRate * 0.3));
}

void EntropyAudioProcessor::refreshParams()
{
    auto get = [&] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    params.osc1Wave   = (int) get ("osc1wave");
    params.osc2Wave   = (int) get ("osc2wave");
    params.osc2Detune = get ("detune");
    params.oscMix     = get ("oscmix");
    params.subLevel   = get ("sublevel");
    params.cutoff     = get ("cutoff");
    params.reso       = get ("reso");
    params.filtEnvAmt = get ("filtenv");
    params.ampA = get ("ampA"); params.ampD = get ("ampD"); params.ampS = get ("ampS"); params.ampR = get ("ampR");
    params.filtA = get ("filtA"); params.filtD = get ("filtD"); params.filtS = get ("filtS"); params.filtR = get ("filtR");
    params.lfoRate = (get ("lfosync") > 0.5f)
                        ? TempoSync::syncedHz (currentBpm, (int) get ("lfosyncdiv"))
                        : get ("lforate");
    params.lfoToFilter = get ("lfofilter");
    params.lfoToPitch  = get ("lfopitch");

    params.unisonVoices = juce::jlimit (1, 7, (int) get ("unison"));
    params.unisonDetune = get ("unidetune");
    params.unisonWidth  = get ("uniwidth");

    params.octaveShift = (int) get ("octave") - 2; // choice index 0..4 -> -2..2
}

void EntropyAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());
    buffer.clear();

    if (auto* playHead = getPlayHead())
        if (const auto pos = playHead->getPosition())
            if (const auto bpm = pos->getBpm())
                currentBpm = *bpm;

    refreshParams();
    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());

    // Entropy's signature warmth: a fixed, subtle analog-style soft-clip on the raw
    // synth signal before the effects chain. Combined with the per-voice pitch/filter
    // drift in SynthVoice, this is what gives the plugin its own character rather than
    // a clinical digital tone.
    {
        constexpr float driveAmt = 2.2f;
        const float makeup = 1.0f / std::tanh (driveAmt);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                data[i] = std::tanh (data[i] * driveAmt) * makeup;
        }
    }

    const float chorusAmt = apvts.getRawParameterValue ("chorus")->load();
    const float reverbAmt = apvts.getRawParameterValue ("reverb")->load();
    const float delayAmt  = apvts.getRawParameterValue ("delay")->load();
    const float gainLin   = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("gain")->load());

    const float delaySeconds = (apvts.getRawParameterValue ("delaysync")->load() > 0.5f)
                                  ? TempoSync::syncedSeconds (currentBpm, (int) apvts.getRawParameterValue ("delaysyncdiv")->load())
                                  : 0.3f;
    delayLine.setDelay (juce::jlimit (0.001f, maxDelaySeconds, delaySeconds) * (float) getSampleRate());

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    // Chorus
    chorus.setRate (0.8f);
    chorus.setDepth (0.35f);
    chorus.setCentreDelay (7.0f);
    chorus.setFeedback (0.2f);
    chorus.setMix (chorusAmt);
    chorus.process (ctx);

    // Delay (simple stereo feedback delay)
    if (delayAmt > 0.001f)
    {
        const float feedback = 0.35f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                const float in = data[i];
                const float dl = delayLine.popSample (ch);
                delayLine.pushSample (ch, in + dl * feedback);
                data[i] = in + dl * delayAmt;
            }
        }
    }

    // Reverb
    juce::dsp::Reverb::Parameters rp;
    rp.roomSize   = 0.6f;
    rp.damping    = 0.4f;
    rp.width      = 1.0f;
    rp.wetLevel   = reverbAmt * 0.5f;
    rp.dryLevel   = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    reverb.process (ctx);

    buffer.applyGain (gainLin);

    // Feed the editor's waveform scope with the final signal actually being output.
    if (buffer.getNumChannels() > 0)
    {
        const auto* scopeSource = buffer.getReadPointer (0);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            scopeBuffer[(size_t) scopeWritePos] = scopeSource[i];
            scopeWritePos = (scopeWritePos + 1) % scopeSize;
        }
    }
}

//==============================================================================
void EntropyAudioProcessor::generate (int category)
{
    Entropy::randomize (apvts, category, rng);
    lastCategory.setValue (category);
}

//==============================================================================
juce::AudioProcessorEditor* EntropyAudioProcessor::createEditor()
{
    return new EntropyAudioProcessorEditor (*this);
}

void EntropyAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    auto xml = state.createXml();
    if (xml != nullptr)
        xml->setAttribute ("lastCategory", (int) lastCategory.getValue());
    copyXmlToBinary (*xml, destData);
}

void EntropyAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            lastCategory.setValue (xml->getIntAttribute ("lastCategory", 0));
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
        }
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EntropyAudioProcessor();
}
