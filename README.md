# ENTROPY 🎲🔫

Ein **Autogun-artiges Synth-Plugin**: Kategorie wählen (Strings, Saws, Pads …),
auf **GENERATE** drücken → ein neuer Zufalls-Sound in genau diesem Stil. Als
AU + VST3 + Standalone. Gebaut mit JUCE 8.

> Der C++-Code wurde gegen JUCE 8.0.4 kompiliert (volle Codegen, 0 Fehler / 0 Warnings).
> Das fertige AU/VST3-Binary baust du auf deinem Mac – siehe unten.

---

## Was du brauchst (Mac, einmalig)

- **Xcode** (aus dem App Store) + Command Line Tools:
  `xcode-select --install`
- **CMake**: `brew install cmake`
  (kein Homebrew? → cmake.org/download, .dmg installieren)

JUCE selbst musst du **nicht** installieren – das Projekt lädt es beim ersten
Build automatisch (dauert einmalig ein paar Minuten).

---

## Bauen (3 Befehle im Terminal)

```bash
cd Pfad/zu/Entropy

# 1) Konfigurieren (lädt beim ersten Mal JUCE herunter)
cmake -B build -G Xcode -DCMAKE_BUILD_TYPE=Release

# 2) Bauen
cmake --build build --config Release
```

Fertig. Dank `COPY_PLUGIN_AFTER_BUILD` landen die Plugins automatisch hier:

- **AU:**  `~/Library/Audio/Plug-Ins/Components/Entropy.component`
- **VST3:** `~/Library/Audio/Plug-Ins/VST3/Entropy.vst3`
- **Standalone-App** zum schnellen Testen ohne DAW: in `build/…/Entropy_artefacts/Release/Standalone/`

Danach im DAW die Plugins neu scannen. In **Logic** wird das AU beim ersten Start
automatisch validiert (auval).

---

## Benutzen

1. Plugin auf eine Instrumentenspur laden.
2. Oben **Kategorie** wählen.
3. **GENERATE** drücken – neuer Zufalls-Sound.
4. MIDI-Noten spielen. Gefällt der Sound nicht? Nochmal GENERATE.
5. Feinschliff mit den Reglern (Cutoff, Reso, Attack, Release, Reverb, Delay).

---

## Selbst erweitern

Das Herz des Plugins ist **`Source/Randomizer.h`**. Jede Kategorie ist dort ein
Block mit Wertebereichen (z. B. Strings = langsamer Attack, verstimmte Saws,
Chorus). Neue Kategorie? Zum `enum` + `categoryNames()` hinzufügen und einen
`case` im `switch` ergänzen. Fertig.

Weitere Bausteine:
- `Source/SynthVoice.h` – die Klang-Engine (Oszillatoren, Filter, Hüllkurven, LFO).
- `Source/PluginProcessor.*` – Parameter + globale Effekte (Chorus/Delay/Reverb).
- `Source/PluginEditor.*` – das UI.

---

## Mit Claude Code weitermachen

Öffne diesen Ordner in **Claude Code** auf dem Mac. Dort kann Claude nativ
kompilieren, das Plugin im DAW testen und den Sound iterativ tweaken – der
schnellste Loop für „bauen → anspielen → nachjustieren".

Guter Start-Prompt:
> „Das ist mein JUCE-Synth Entropy. Baue ihn (cmake -B build -G Xcode && cmake --build build),
> und lass uns den Sound der Kategorien verbessern – fang mit den Strings an."

---

## Aktuelle Kategorien

Strings · Saws · Pads · Bass · Pluck · Bells · Lead · Keys · Acid

*v0.1 – schlanker Prototyp. Viel Spaß beim Würfeln. 🎛️*
