# ENTROPY – Higgsfield-Panel in Claude Code einbetten

Ziel: das echte Chrome-Ei-Bild als **Hintergrund** ins Plugin einbetten und die
bestehenden (funktionierenden) Regler passgenau darauf ausrichten.

## Das Panel-Bild (direkter Download-Link)
```
https://d8j0ntlcm91z4.cloudfront.net/user_3G8kSSrlT6IxXo1TpdLqV4d2YLF/hf_20260727_185443_eee524f1-fe1c-4b86-b2d3-b98f785780ad.png
```
Format 928×1152 (4:5), monochrom. Chrome-Ei mit Logo, Fläche innen leer für die Controls.

---

## So geht's

### 1. Claude Code im Plugin-Ordner öffnen
```bash
cd ~/Desktop/Brandons-Cowork/Entropy
claude
```

### 2. Diesen Prompt komplett einfügen
---
> Ich will das UI von Entropy auf ein eingebettetes Hintergrundbild umstellen.
>
> **1. Bild holen:** Lade
> `https://d8j0ntlcm91z4.cloudfront.net/user_3G8kSSrlT6IxXo1TpdLqV4d2YLF/hf_20260727_185443_eee524f1-fe1c-4b86-b2d3-b98f785780ad.png`
> herunter und speichere es als `Design/entropy_panel.png`.
>
> **2. Bild einbetten:** In `CMakeLists.txt` per `juce_add_binary_data` ein Target
> (z.B. `EntropyData`) mit `Design/entropy_panel.png` anlegen und ans Plugin linken.
> Danach ist das Bild über `BinaryData::entropy_panel_png` /
> `BinaryData::entropy_panel_pngSize` verfügbar.
>
> **3. Hintergrund zeichnen:** In `PluginEditor.cpp` die aktuell **handgezeichnete Ei-Grafik
> entfernen** (die `makeEgg`/`drawChromeDivider`-Zeichnung und das Code-Logo) und stattdessen
> das eingebettete Bild als Vollflächen-Hintergrund zeichnen:
> `auto img = juce::ImageCache::getFromMemory (BinaryData::entropy_panel_png, BinaryData::entropy_panel_pngSize);`
> und in `paint()` mit `g.drawImage (img, getLocalBounds().toFloat(), juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);`.
>
> **4. Fenstergröße** an das Bildverhältnis (4:5) anpassen, z.B. `setSize (560, 700)`.
>
> **5. Regler ausrichten:** Die bestehenden Controls (Kategorie-Dropdown, GENERATE, Tempo Sync,
> Visualizer, 8 Knobs: Cutoff, Reso, Attack, Release, Reverb, Delay, Unison, Width) bleiben
> funktional. Positioniere sie in `resized()` so, dass sie **sauber auf der leeren Fläche im Ei
> sitzen**. Das ist der Feinschliff-Teil: bauen, anschauen, Positionen nachjustieren, wiederholen,
> bis es aufs Bild passt.
>
> **6. Die Chrome-`EntropyLookAndFeel` für die Regler beibehalten** (die passt farblich zum Bild) –
> nur bei Bedarf Feintuning.
>
> Bau nach jedem Schritt (`cmake --build build --config Release`) und zeig mir das Ergebnis,
> dann richten wir die Regler zusammen exakt aus.
---

## Warum Claude Code für diesen Teil?
Das Ausrichten der Regler aufs Bild ist Millimeterarbeit: bauen → anschauen → verschieben →
wieder bauen. Auf deinem Mac siehst du das Ergebnis nach jedem Bau sofort – deshalb geht dieser
Feinschliff dort am schnellsten. Das Bild kann Claude Code über den Link oben selbst laden.
