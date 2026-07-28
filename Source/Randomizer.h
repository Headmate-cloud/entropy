#pragma once

#include <JuceHeader.h>
#include "TempoSync.h"

//==============================================================================
// The category-based randomiser. Each category constrains the random parameter
// draw to a sonic "territory" (Strings, Saws, Pads, ...). Add or tweak a
// category by editing the switch below — that is the heart of the plugin.
//==============================================================================
namespace Entropy
{
    enum Category { Strings = 0, Saws, Pads, Bass, Pluck, Bells, Lead, Keys, Acid, NumCategories };

    inline juce::StringArray categoryNames()
    {
        return { "Strings", "Saws", "Pads", "Bass", "Pluck", "Bells", "Lead", "Keys", "Acid" };
    }

    // Indices into TempoSync::divisionNames(): 0=1/1 1=1/2 2=1/4 3=1/8 4=1/8D 5=1/16 6=1/16D 7=1/32

    // Waves: 0 sine, 1 triangle, 2 saw, 3 square
    inline void randomize (juce::AudioProcessorValueTreeState& s, int category, juce::Random& rng)
    {
        auto r = [&] (float a, float b) { return a + rng.nextFloat() * (b - a); };
        auto pick = [&] (std::initializer_list<int> opts)
        {
            const int* p = opts.begin();
            return p[rng.nextInt ((int) opts.size())];
        };

        auto set = [&] (const char* id, float value)
        {
            if (auto* param = s.getParameter (id))
                param->setValueNotifyingHost (s.getParameterRange (id).convertTo0to1 (value));
        };

        int   o1, o2;
        float detune, oscMix, sub, cutoff, reso, filtEnv;
        float aA, aD, aS, aR, fA, fD, fS, fR;
        float lfoRate, lfoFilter, lfoPitch, chorus, reverb, delay;
        int   unison; float uniDetune, uniWidth;
        bool  lfoSync, delaySync; int lfoDiv, delayDiv;

        // sensible neutral defaults, overridden per category
        lfoRate = r (0.2f, 1.0f); lfoFilter = 0.0f; lfoPitch = 0.0f;
        chorus = 0.0f; reverb = 0.2f; delay = 0.0f;
        unison = 1; uniDetune = 15.0f; uniWidth = 0.5f;
        lfoSync = false; delaySync = false; lfoDiv = 2; delayDiv = 4;

        switch (category)
        {
            case Strings:
                o1 = 2; o2 = 2; detune = r (8, 25); oscMix = 0.5f; sub = r (0.0f, 0.2f);
                cutoff = r (600, 2600); reso = r (0.1f, 0.3f); filtEnv = r (0.1f, 0.3f);
                aA = r (0.15f, 0.6f); aD = r (0.2f, 0.5f); aS = r (0.7f, 0.9f); aR = r (0.4f, 1.3f);
                fA = r (0.2f, 0.6f); fD = 0.4f; fS = 0.6f; fR = 0.6f;
                lfoRate = r (0.2f, 0.6f); lfoFilter = r (0.0f, 0.15f); lfoPitch = r (0.0f, 0.04f);
                chorus = r (0.4f, 0.8f); reverb = r (0.3f, 0.6f); delay = r (0.0f, 0.2f);
                unison = pick ({ 1, 2, 3 }); uniDetune = r (8, 20); uniWidth = r (0.3f, 0.6f);
                delaySync = true; delayDiv = 4; // 1/8 dotted
                break;

            case Saws:
                o1 = 2; o2 = pick ({ 2, 3 }); detune = r (2, 15); oscMix = r (0.3f, 0.6f); sub = r (0.0f, 0.3f);
                cutoff = r (2000, 9000); reso = r (0.2f, 0.5f); filtEnv = r (0.2f, 0.5f);
                aA = r (0.001f, 0.02f); aD = r (0.1f, 0.3f); aS = r (0.6f, 0.9f); aR = r (0.1f, 0.4f);
                fA = 0.01f; fD = r (0.1f, 0.35f); fS = r (0.3f, 0.6f); fR = 0.3f;
                lfoFilter = r (0.0f, 0.2f);
                chorus = r (0.0f, 0.3f); reverb = r (0.1f, 0.3f); delay = r (0.0f, 0.3f);
                unison = pick ({ 3, 5, 7 }); uniDetune = r (12, 30); uniWidth = r (0.5f, 0.9f);
                delaySync = true; delayDiv = pick ({ 3, 4 }); // 1/8 or 1/8 dotted
                break;

            case Pads:
                o1 = 2; o2 = pick ({ 1, 2 }); detune = r (5, 20); oscMix = 0.5f; sub = r (0.0f, 0.25f);
                cutoff = r (400, 1800); reso = r (0.1f, 0.3f); filtEnv = r (0.2f, 0.5f);
                aA = r (0.4f, 1.5f); aD = r (0.4f, 1.0f); aS = r (0.7f, 0.95f); aR = r (0.8f, 2.5f);
                fA = r (0.5f, 1.5f); fD = 0.6f; fS = 0.6f; fR = 1.0f;
                lfoRate = r (0.1f, 0.5f); lfoFilter = r (0.05f, 0.3f); lfoPitch = r (0.0f, 0.03f);
                chorus = r (0.3f, 0.7f); reverb = r (0.5f, 0.85f); delay = r (0.1f, 0.4f);
                unison = pick ({ 2, 4 }); uniDetune = r (10, 25); uniWidth = r (0.4f, 0.7f);
                lfoSync = true; lfoDiv = 0; // slow 1/1 evolving movement
                delaySync = true; delayDiv = pick ({ 0, 1 }); // long trance-pad echoes
                break;

            case Bass:
                o1 = pick ({ 2, 3 }); o2 = pick ({ 0, 2 }); detune = r (0, 6); oscMix = r (0.2f, 0.5f); sub = r (0.3f, 0.7f);
                cutoff = r (300, 1500); reso = r (0.2f, 0.5f); filtEnv = r (0.3f, 0.7f);
                aA = r (0.001f, 0.01f); aD = r (0.1f, 0.35f); aS = r (0.4f, 0.8f); aR = r (0.05f, 0.25f);
                fA = 0.001f; fD = r (0.08f, 0.3f); fS = r (0.1f, 0.4f); fR = 0.2f;
                lfoFilter = r (0.15f, 0.35f); // rolling trance bassline pulse
                chorus = 0.0f; reverb = r (0.0f, 0.15f); delay = 0.0f;
                unison = 1; // stays tight/mono for punch
                lfoSync = true; lfoDiv = 5; // 1/16 rolling pulse
                break;

            case Pluck:
                o1 = 2; o2 = pick ({ 2, 3 }); detune = r (0, 10); oscMix = r (0.3f, 0.6f); sub = r (0.0f, 0.3f);
                cutoff = r (1500, 7000); reso = r (0.2f, 0.5f); filtEnv = r (0.4f, 0.8f);
                aA = 0.001f; aD = r (0.1f, 0.4f); aS = r (0.0f, 0.2f); aR = r (0.1f, 0.4f);
                fA = 0.001f; fD = r (0.05f, 0.25f); fS = 0.0f; fR = 0.2f;
                chorus = r (0.0f, 0.3f); reverb = r (0.15f, 0.4f); delay = r (0.1f, 0.4f);
                unison = pick ({ 1, 2, 3 }); uniDetune = r (5, 15); uniWidth = r (0.3f, 0.5f);
                delaySync = true; delayDiv = pick ({ 3, 4 });
                break;

            case Bells:
                o1 = pick ({ 0, 1 }); o2 = pick ({ 0, 3 }); detune = r (0, 8); oscMix = r (0.3f, 0.6f); sub = 0.0f;
                cutoff = r (3000, 12000); reso = r (0.1f, 0.3f); filtEnv = r (0.1f, 0.4f);
                aA = 0.001f; aD = r (0.5f, 1.5f); aS = r (0.0f, 0.2f); aR = r (0.4f, 1.5f);
                fA = 0.001f; fD = r (0.3f, 1.0f); fS = 0.2f; fR = 0.5f;
                lfoPitch = r (0.0f, 0.02f);
                chorus = r (0.0f, 0.3f); reverb = r (0.4f, 0.75f); delay = r (0.1f, 0.4f);
                delaySync = true; delayDiv = pick ({ 0, 1 });
                break;

            case Lead:
                o1 = 2; o2 = pick ({ 2, 3 }); detune = r (3, 12); oscMix = r (0.3f, 0.6f); sub = r (0.0f, 0.3f);
                cutoff = r (2500, 9000); reso = r (0.25f, 0.55f); filtEnv = r (0.2f, 0.5f);
                aA = r (0.001f, 0.03f); aD = r (0.15f, 0.4f); aS = r (0.6f, 0.9f); aR = r (0.1f, 0.4f);
                fA = r (0.001f, 0.05f); fD = 0.25f; fS = 0.5f; fR = 0.3f;
                lfoRate = r (4.0f, 7.0f); lfoPitch = r (0.0f, 0.03f); lfoFilter = r (0.0f, 0.15f);
                chorus = r (0.0f, 0.3f); reverb = r (0.15f, 0.4f); delay = r (0.2f, 0.45f);
                // The classic trance supersaw lead: wide detuned unison stack + dotted-8th delay.
                unison = pick ({ 5, 6, 7 }); uniDetune = r (15, 35); uniWidth = r (0.6f, 0.9f);
                delaySync = true; delayDiv = 4; // 1/8 dotted
                break;

            case Acid:
                // TB-303-style: single skinny oscillator (no unison), screaming resonance,
                // fast filter envelope for the classic squelchy sweep.
                o1 = pick ({ 2, 3 }); o2 = o1; detune = r (0, 3); oscMix = 0.0f; sub = r (0.0f, 0.15f);
                cutoff = r (300, 1200); reso = r (0.75f, 0.95f); filtEnv = r (0.6f, 0.95f);
                aA = 0.001f; aD = r (0.15f, 0.35f); aS = r (0.0f, 0.3f); aR = r (0.05f, 0.2f);
                fA = 0.001f; fD = r (0.1f, 0.3f); fS = r (0.0f, 0.2f); fR = r (0.1f, 0.3f);
                lfoFilter = r (0.05f, 0.15f);
                chorus = 0.0f; reverb = r (0.0f, 0.15f); delay = r (0.05f, 0.2f);
                unison = 1; // mono acid line — width would ruin the squelch
                lfoSync = true; lfoDiv = 5; // subtle 1/16 wobble on top of the envelope sweep
                delaySync = true; delayDiv = pick ({ 3, 5 });
                break;

            case Keys:
            default:
                o1 = pick ({ 0, 2 }); o2 = pick ({ 1, 2 }); detune = r (2, 10); oscMix = r (0.3f, 0.6f); sub = r (0.0f, 0.3f);
                cutoff = r (1500, 6000); reso = r (0.15f, 0.35f); filtEnv = r (0.3f, 0.6f);
                aA = 0.005f; aD = r (0.3f, 0.8f); aS = r (0.3f, 0.7f); aR = r (0.2f, 0.6f);
                fA = 0.005f; fD = r (0.2f, 0.6f); fS = r (0.2f, 0.5f); fR = 0.4f;
                lfoFilter = r (0.0f, 0.1f);
                chorus = r (0.1f, 0.4f); reverb = r (0.2f, 0.5f); delay = r (0.1f, 0.3f);
                break;
        }

        set ("osc1wave", (float) o1);
        set ("osc2wave", (float) o2);
        set ("detune",   detune);
        set ("oscmix",   oscMix);
        set ("sublevel", sub);
        set ("cutoff",   cutoff);
        set ("reso",     reso);
        set ("filtenv",  filtEnv);
        set ("ampA", aA); set ("ampD", aD); set ("ampS", aS); set ("ampR", aR);
        set ("filtA", fA); set ("filtD", fD); set ("filtS", fS); set ("filtR", fR);
        set ("lforate",  lfoRate);
        set ("lfofilter", lfoFilter);
        set ("lfopitch",  lfoPitch);
        set ("chorus",   chorus);
        set ("reverb",   reverb);
        set ("delay",    delay);

        set ("unison",    (float) unison);
        set ("unidetune", uniDetune);
        set ("uniwidth",  uniWidth);

        set ("lfosync",      lfoSync ? 1.0f : 0.0f);
        set ("lfosyncdiv",   (float) lfoDiv);
        set ("delaysync",    delaySync ? 1.0f : 0.0f);
        set ("delaysyncdiv", (float) delayDiv);
    }
}
