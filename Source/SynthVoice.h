#pragma once

#include <JuceHeader.h>

//==============================================================================
// Plain parameter snapshot, refreshed once per audio block from the APVTS.
// The voices read from this — no atomics needed on the audio thread.
//==============================================================================
struct SynthParams
{
    int   osc1Wave = 2, osc2Wave = 2;   // 0 sine, 1 tri, 2 saw, 3 square
    float osc2Detune = 12.0f;           // cents
    float oscMix = 0.5f;                // 0 = osc1, 1 = osc2
    float subLevel = 0.0f;

    float cutoff = 4000.0f;             // Hz
    float reso = 0.2f;                  // 0..1
    float filtEnvAmt = 0.3f;            // 0..1

    float ampA = 0.01f, ampD = 0.2f, ampS = 0.8f, ampR = 0.4f;
    float filtA = 0.01f, filtD = 0.3f, filtS = 0.5f, filtR = 0.4f;

    float lfoRate = 0.5f;               // Hz — already resolved from free/tempo-synced by the processor
    float lfoToFilter = 0.0f;           // 0..1
    float lfoToPitch = 0.0f;            // 0..1

    int   unisonVoices = 1;             // 1..7 — osc1 becomes a detuned/panned stack above 1
    float unisonDetune = 15.0f;         // cents, spread applied to the outermost voices
    float unisonWidth = 0.6f;           // 0..1 stereo pan spread

    int   octaveShift = 0;              // -2..2 octaves
};

//==============================================================================
// polyBLEP anti-aliasing helper for saw / square edges.
//==============================================================================
static inline float polyBlep (float t, float dt)
{
    if (t < dt)            { t /= dt;                 return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt)     { t = (t - 1.0f) / dt;     return t * t + t + t + 1.0f; }
    return 0.0f;
}

//==============================================================================
// A single band-limited-ish oscillator (naive triangle/sine, polyBLEP saw/sq).
//==============================================================================
struct Oscillator
{
    float phase = 0.0f;
    int   wave  = 2;

    void reset() { phase = 0.0f; }

    float next (float freq, float sampleRate)
    {
        const float inc = freq / sampleRate;
        float v = 0.0f;

        switch (wave)
        {
            case 0: // sine
                v = std::sin (juce::MathConstants<float>::twoPi * phase);
                break;
            case 1: // triangle
                v = 2.0f * std::abs (2.0f * phase - 1.0f) - 1.0f;
                break;
            case 2: // saw
                v = 2.0f * phase - 1.0f;
                v -= polyBlep (phase, inc);
                break;
            case 3: // square
            {
                float s = phase < 0.5f ? 1.0f : -1.0f;
                s += polyBlep (phase, inc);
                float p2 = phase + 0.5f;
                if (p2 >= 1.0f) p2 -= 1.0f;
                s -= polyBlep (p2, inc);
                v = s;
                break;
            }
            default: break;
        }

        phase += inc;
        if (phase >= 1.0f) phase -= 1.0f;
        return v;
    }
};

//==============================================================================
struct SynthSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

//==============================================================================
struct SynthVoice : public juce::SynthesiserVoice
{
    SynthVoice (const SynthParams& p) : params (p) {}

    void prepare (double sampleRate, int blockSize, int numChannels)
    {
        juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) blockSize, (juce::uint32) numChannels };
        filter.prepare (spec);
        filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        ampADSR.setSampleRate (sampleRate);
        filtADSR.setSampleRate (sampleRate);
    }

    bool canPlaySound (juce::SynthesiserSound* s) override
    {
        return dynamic_cast<SynthSound*> (s) != nullptr;
    }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int) override
    {
        baseFreq = (float) juce::MidiMessage::getMidiNoteInHertz (midiNote);
        level    = velocity;
        for (auto& o : uni) o.reset();
        // Stagger unison phases so repeated notes don't beat identically each time; voice 0 stays
        // anchored at phase 0 as the centre reference.
        for (size_t i = 1; i < uni.size(); ++i)
            uni[i].phase = rng.nextFloat() * 0.5f;
        osc2.reset(); sub.reset();
        filter.reset();
        lfoPhase = 0.0f;

        // Analog-style drift: two slow, unrelated sine wanderers per voice (randomised
        // rate + phase so voices don't drift in lockstep) give a subtle organic
        // instability in pitch and filter cutoff — Entropy's signature warmth.
        driftPhase1 = rng.nextFloat();
        driftPhase2 = rng.nextFloat();
        driftInc1 = (0.05f + rng.nextFloat() * 0.15f) / (float) getSampleRate();
        driftInc2 = (0.11f + rng.nextFloat() * 0.19f) / (float) getSampleRate();

        updateFromParams();
        ampADSR.noteOn();
        filtADSR.noteOn();
    }

    void stopNote (float, bool allowTailOff) override
    {
        ampADSR.noteOff();
        filtADSR.noteOff();
        if (! allowTailOff)
            clearCurrentNote();
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void updateFromParams()
    {
        updateUnison();
        osc2.wave = params.osc2Wave;
        sub.wave  = 0; // sub is always a sine
        detuneRatio = std::pow (2.0f, params.osc2Detune / 1200.0f);

        ampADSR.setParameters  ({ params.ampA,  params.ampD,  params.ampS,  params.ampR });
        filtADSR.setParameters ({ params.filtA, params.filtD, params.filtS, params.filtR });

        filter.setResonance (juce::jmap (params.reso, 0.0f, 1.0f, 0.5f, 6.0f));

        lfoInc = params.lfoRate / (float) getSampleRate();
        octaveMult = std::pow (2.0f, (float) params.octaveShift);
    }

    // Lays out the unison stack: voice count, symmetric detune spread (in cents) and
    // equal-power pan spread across the chosen width. With 1 voice this is a no-op —
    // identical to the plain single osc1 this replaced.
    void updateUnison()
    {
        const int n = juce::jlimit (1, (int) uni.size(), params.unisonVoices);
        for (size_t i = 0; i < uni.size(); ++i)
        {
            uni[i].wave = params.osc1Wave;

            if (n <= 1)
            {
                uniRatio[i] = 1.0f;
                uniPan[i]   = 0.0f;
                continue;
            }

            const float t      = (float) i / (float) (n - 1); // 0..1 across active voices
            const float spread = t * 2.0f - 1.0f;              // -1..1
            uniRatio[i] = std::pow (2.0f, (spread * params.unisonDetune) / 1200.0f);
            uniPan[i]   = spread * params.unisonWidth;
        }
    }

    void renderNextBlock (juce::AudioBuffer<float>& out, int startSample, int numSamples) override
    {
        if (! ampADSR.isActive())
            return;

        updateFromParams();
        const float sr = (float) getSampleRate();

        for (int i = 0; i < numSamples; ++i)
        {
            const float ampEnv  = ampADSR.getNextSample();
            const float filtEnv = filtADSR.getNextSample();

            float lfo = std::sin (juce::MathConstants<float>::twoPi * lfoPhase);
            lfoPhase += lfoInc;
            if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;

            const float pitchMod = std::pow (2.0f, params.lfoToPitch * lfo * 0.08f);

            driftPhase1 += driftInc1; if (driftPhase1 >= 1.0f) driftPhase1 -= 1.0f;
            driftPhase2 += driftInc2; if (driftPhase2 >= 1.0f) driftPhase2 -= 1.0f;
            const float drift = 0.5f * std::sin (juce::MathConstants<float>::twoPi * driftPhase1)
                               + 0.5f * std::sin (juce::MathConstants<float>::twoPi * driftPhase2);

            const float f = baseFreq * pitchMod * octaveMult * std::pow (2.0f, drift * 2.5f / 1200.0f);

            // Osc1's role is now a unison stack: 1 voice is identical to the old single
            // oscillator, >1 voices fan out in detune (cents) and pan (equal-power) for a
            // supersaw-style spread.
            const int n = juce::jlimit (1, (int) uni.size(), params.unisonVoices);
            float uniL, uniR;
            if (n <= 1)
            {
                uniL = uniR = uni[0].next (f, sr);
            }
            else
            {
                uniL = 0.0f; uniR = 0.0f;
                for (int v = 0; v < n; ++v)
                {
                    const float s   = uni[(size_t) v].next (f * uniRatio[(size_t) v], sr);
                    const float pan = uniPan[(size_t) v];
                    uniL += s * std::sqrt (0.5f * (1.0f - pan));
                    uniR += s * std::sqrt (0.5f * (1.0f + pan));
                }
                const float norm = 1.0f / std::sqrt ((float) n);
                uniL *= norm; uniR *= norm;
            }

            float o2 = osc2.next (f * detuneRatio, sr);
            float sb = sub.next  (f * 0.5f, sr);   // sub is a sine one octave down

            float mixL = uniL * (1.0f - params.oscMix) + o2 * params.oscMix + sb * params.subLevel;
            float mixR = uniR * (1.0f - params.oscMix) + o2 * params.oscMix + sb * params.subLevel;

            // Filter cutoff modulated by its envelope and the LFO (in octaves).
            float cutoff = params.cutoff
                         * std::pow (2.0f, params.filtEnvAmt * filtEnv * 4.0f)
                         * std::pow (2.0f, params.lfoToFilter * lfo * 2.0f)
                         * std::pow (2.0f, drift * 0.05f); // same analog drift, subtle filter wobble
            cutoff = juce::jlimit (20.0f, 20000.0f, cutoff);
            filter.setCutoffFrequency (cutoff);

            const float gain = ampEnv * level * 0.25f;
            const float sampleL = filter.processSample (0, mixL) * gain;
            const float sampleR = filter.processSample (1, mixR) * gain;

            if (out.getNumChannels() > 0) out.addSample (0, startSample + i, sampleL);
            if (out.getNumChannels() > 1) out.addSample (1, startSample + i, sampleR);

            if (! ampADSR.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

private:
    const SynthParams& params;

    std::array<Oscillator, 7> uni;              // unison stack, replaces the old single osc1
    std::array<float, 7> uniRatio { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
    std::array<float, 7> uniPan  { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    Oscillator osc2, sub;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::ADSR ampADSR, filtADSR;
    juce::Random rng;

    float baseFreq = 440.0f;
    float level = 1.0f;
    float detuneRatio = 1.0f;
    float lfoPhase = 0.0f, lfoInc = 0.0f;
    float octaveMult = 1.0f;

    // Analog drift wanderers (see startNote).
    float driftPhase1 = 0.0f, driftPhase2 = 0.0f;
    float driftInc1 = 0.0f, driftInc2 = 0.0f;
};
