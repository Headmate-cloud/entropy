<div align="center">

<img src="Design/entropy_panel.png" alt="Entropy" width="380">

# ENTROPY

**A random sound generator synth — pick a vibe, hit GENERATE, discover a patch you've never heard before.**

Free · Open source · Built with [JUCE 8](https://juce.com) · macOS (AU · VST3 · Standalone)

</div>

---

## What is it?

Entropy is a "happy accident" machine. Choose a category — **Strings, Saws, Pads, Bass, Pluck, Bells, Lead, Keys, Acid** — press **GENERATE**, and it rolls a random patch that stays inside that sonic territory. Not gone at the sound you got? Roll again. Found something close? Fine-tune it with the knobs.

The goal isn't just randomness — it's random sounds that are actually *usable* and have their own character, so your tracks don't sound like everyone else's.

> [!NOTE]
> Entropy is early and actively being improved. Ideas and feedback are very welcome — open an issue or drop a suggestion.

<!-- Tip: drag an in-DAW screenshot in here on GitHub to show it in action. -->

## Features

- 🎲 **One-click patch generation** per sound category
- 🎛️ Hands-on controls: Cutoff, Reso, Attack, Release, Reverb, Delay, Unison, Width
- ⏱️ **Tempo-synced** LFO / delay
- 📈 Live waveform scope
- 💿 Chrome / Y2K egg-shaped UI

## Download & Install (macOS)

Grab the latest build from the [**Releases page**](../../releases/latest).

1. Unzip the download
2. Copy `Entropy.component` → `~/Library/Audio/Plug-Ins/Components/`
3. Copy `Entropy.vst3` → `~/Library/Audio/Plug-Ins/VST3/`
4. Rescan plugins in your DAW

**First launch shows a macOS warning?** That's normal — Entropy isn't signed with a paid Apple developer certificate (it's free and open source). Right-click the app/plugin → **Open**, or go to **System Settings → Privacy & Security** and click **Open Anyway**. You only need to do this once.

> Currently macOS (Apple Silicon). A universal Intel + Apple Silicon build — and Windows — are on the roadmap.

## Build from source

You'll need Xcode + Command Line Tools (`xcode-select --install`) and CMake (`brew install cmake`). JUCE is fetched automatically on the first configure.

```bash
cd Entropy
cmake -B build -G Xcode -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

`COPY_PLUGIN_AFTER_BUILD` installs the AU/VST3 into your plugin folders automatically.

## Feedback & contributing

This is a work in progress and I'd love your input:

- What would make it genuinely useful in *your* workflow?
- What would take the sounds from "random" to "usable and unique"?
- Anything about the UI or flow you'd change?

Open an [issue](../../issues) or start a discussion — all ideas welcome. 🙏

## How it works (for the curious)

The heart of Entropy is [`Source/Randomizer.h`](Source/Randomizer.h): each category is a block of parameter ranges (e.g. *Strings* = slow attack, detuned saws, chorus). Adding a category is just a new `enum` entry + a `case`. The synth engine lives in `Source/SynthVoice.h`, effects and parameters in `Source/PluginProcessor.*`, and the UI in `Source/PluginEditor.*`.

---

<div align="center">
<sub>Made with JUCE · Roll the dice. 🎛️</sub>
</div>
