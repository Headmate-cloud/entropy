#include "PluginEditor.h"
#include "Randomizer.h"
#include "TempoSync.h"
#include "BinaryData.h"

//==============================================================================
EntropyAudioProcessorEditor::EntropyAudioProcessorEditor (EntropyAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), scope (p)
{
    setLookAndFeel (&lookAndFeel);

    // Category selector
    categoryBox.addItemList (Entropy::categoryNames(), 1);
    categoryBox.setSelectedItemIndex ((int) processor.lastCategory.getValue(), juce::dontSendNotification);
    categoryBox.onChange = [this]
    {
        processor.lastCategory.setValue (categoryBox.getSelectedItemIndex());
    };
    addAndMakeVisible (categoryBox);

    // Mini octave shifter, sits right next to the category box.
    octaveBox.addItemList ({ "Oct -2", "Oct -1", "Oct 0", "Oct +1", "Oct +2" }, 1);
    octaveAttach = std::make_unique<ComboAttach> (processor.apvts, "octave", octaveBox);
    addAndMakeVisible (octaveBox);

    // Waveform selector — drives the primary (unison) oscillator. Osc2 stays under the
    // randomiser's control for textural variety between the two oscillators.
    waveLabel.setText ("Wave", juce::dontSendNotification);
    waveLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (waveLabel);

    waveBox.addItemList ({ "Sine", "Triangle", "Saw", "Square" }, 1);
    waveAttach = std::make_unique<ComboAttach> (processor.apvts, "osc1wave", waveBox);
    addAndMakeVisible (waveBox);

    // Generate button — the star of the show
    generateButton.onClick = [this]
    {
        processor.generate (categoryBox.getSelectedItemIndex());
    };
    addAndMakeVisible (generateButton);

    // SYNC toggle + note-division box. lfoSync/delaySync are two separate parameters
    // under the hood, but one control pair is enough for the user — both are driven
    // together rather than exposing four separate widgets.
    syncButton.setClickingTogglesState (true);
    syncButton.setToggleState (processor.apvts.getRawParameterValue ("delaysync")->load() > 0.5f,
                                juce::dontSendNotification);
    syncButton.onClick = [this]
    {
        const bool on = syncButton.getToggleState();
        setBoolParam ("lfosync", on);
        setBoolParam ("delaysync", on);
    };
    addAndMakeVisible (syncButton);

    syncDivBox.addItemList (TempoSync::divisionNames(), 1);
    syncDivBox.setSelectedItemIndex ((int) processor.apvts.getRawParameterValue ("delaysyncdiv")->load(),
                                      juce::dontSendNotification);
    syncDivBox.onChange = [this]
    {
        const int idx = syncDivBox.getSelectedItemIndex();
        setChoiceParam ("lfosyncdiv", idx);
        setChoiceParam ("delaysyncdiv", idx);
    };
    addAndMakeVisible (syncDivBox);

    addAndMakeVisible (scope);

    makeKnob (cutoff,   "cutoff",    "Cutoff");
    makeKnob (reso,     "reso",      "Reso");
    makeKnob (attack,   "ampA",      "Attack");
    makeKnob (release,  "ampR",      "Release");
    makeKnob (reverb,   "reverb",    "Reverb");
    makeKnob (delay,    "delay",     "Delay");
    makeKnob (unison,   "unison",    "Unison");
    makeKnob (uniWidth, "uniwidth",  "Width");

    background = juce::ImageCache::getFromMemory (BinaryData::entropy_panel_png,
                                                  BinaryData::entropy_panel_pngSize);

    setSize (509, 646);
}

EntropyAudioProcessorEditor::~EntropyAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void EntropyAudioProcessorEditor::setBoolParam (const char* id, bool value)
{
    if (auto* param = processor.apvts.getParameter (id))
        param->setValueNotifyingHost (value ? 1.0f : 0.0f);
}

void EntropyAudioProcessorEditor::setChoiceParam (const char* id, int index)
{
    if (auto* param = processor.apvts.getParameter (id))
        param->setValueNotifyingHost (processor.apvts.getParameterRange (id).convertTo0to1 ((float) index));
}

void EntropyAudioProcessorEditor::makeKnob (Knob& k, const juce::String& paramID, const juce::String& text)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    // Set directly on the slider (not just the LookAndFeel) — the text box Label bakes
    // its background colour in at creation time, before the slider has a parent to
    // resolve our custom LookAndFeel through, otherwise it keeps JUCE's opaque white default.
    k.slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 58, 13);
    addAndMakeVisible (k.slider);

    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    addAndMakeVisible (k.label);

    k.attach = std::make_unique<SliderAttach> (processor.apvts, paramID, k.slider);
}

//==============================================================================
void EntropyAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);

    if (background.isValid())
        g.drawImage (background, getLocalBounds().toFloat(),
                     juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);
}

void EntropyAudioProcessorEditor::resized()
{
    // Everything sits on the empty brushed-metal face of the egg background image.
    // Positions are relative to the cropped panel (see makeKnob/paint) — the window
    // now touches the egg artwork exactly, so these are ~65/75px less than they were
    // when the canvas still had black padding around the egg.

    // Octave sits alone up top, small and centred.
    octaveBox.setBounds      (222, 206,  66, 22);

    // Category + waveform side by side, centred as a group.
    categoryBox.setBounds    (132, 236, 110, 24);
    waveLabel.setBounds      (248, 236,  42, 24);
    waveBox.setBounds        (296, 236,  82, 24);

    // The scope is the centrepiece now — big, and sits above Generate rather than below
    // the sync row.
    scope.setBounds          (110, 266, 290, 78);

    // Generate is sized to its own text, flanked by Tempo Sync (left) and the division
    // box (right) in one compact row — frees up a lot of vertical room for the knobs.
    syncButton.setBounds     (129, 356,  82, 24);
    generateButton.setBounds (219, 356,  88, 24);
    syncDivBox.setBounds     (315, 356,  66, 24);

    auto layoutRow = [this] (int centreY, int cellH, int cellW, std::initializer_list<Knob*> knobs)
    {
        const int total  = cellW * (int) knobs.size();
        int x = (getWidth() - total) / 2;
        const int y = centreY - cellH / 2;
        for (auto* k : knobs)
        {
            juce::Rectangle<int> cell (x, y, cellW, cellH);
            k->label.setBounds (cell.removeFromTop (15));
            // Less horizontal inset than vertical: keeps the value-text box wide enough
            // to avoid truncation (e.g. "4.00 kHz") while cells still sit closer together.
            k->slider.setBounds (cell.reduced (5, 9));
            x += cellW;
        }
    };

    layoutRow (432, 80, 62, { &cutoff, &reso,  &attack, &release });
    // Measured against the artwork: the usable flat width at row 2's value-text height is
    // only ~200px (vs ~250px for row 1) — the egg genuinely narrows that much lower down.
    // Tucked right under row 1 and sized to what actually fits there without touching
    // the chrome border; this is as close to row 1's size as the shape allows.
    layoutRow (516, 80, 48, { &reverb, &delay, &unison, &uniWidth });
}
