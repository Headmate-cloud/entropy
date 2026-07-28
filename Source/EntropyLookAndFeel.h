#pragma once

#include <JuceHeader.h>

//==============================================================================
// ENTROPY chrome look — early-2000s trance / Y2K. Strictly monochrome:
// polished chrome, gunmetal and black. Everything is vector-drawn, no assets.
//==============================================================================
class EntropyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    // Shared palette so the editor can match the LookAndFeel.
    static juce::Colour chromeLight()  { return juce::Colour (0xfff2f4f8); }
    static juce::Colour chromeMid()    { return juce::Colour (0xffb9bdc7); }
    static juce::Colour gunmetal()     { return juce::Colour (0xff42454e); }
    static juce::Colour gunmetalDark() { return juce::Colour (0xff23252b); }
    static juce::Colour ink()          { return juce::Colour (0xff0a0a0c); }
    static juce::Colour textLight()    { return juce::Colour (0xffe6e8ee); }

    EntropyLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId,       textLight());
        setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);

        setColour (juce::ComboBox::backgroundColourId, gunmetalDark());
        setColour (juce::ComboBox::outlineColourId,    chromeMid());
        setColour (juce::ComboBox::textColourId,       textLight());
        setColour (juce::ComboBox::arrowColourId,      chromeLight());

        setColour (juce::Label::textColourId, textLight());

        setColour (juce::TextButton::textColourOnId,  juce::Colour (0xff14151a));
        setColour (juce::TextButton::textColourOffId, textLight());

        setColour (juce::PopupMenu::backgroundColourId, gunmetalDark());
        setColour (juce::PopupMenu::textColourId,       textLight());
        setColour (juce::PopupMenu::highlightedBackgroundColourId, gunmetal());
    }

    //==========================================================================
    // Vertical chrome gradient: light top, dark band in the middle, light bottom.
    static juce::ColourGradient chromeFill (juce::Rectangle<float> b)
    {
        juce::ColourGradient g (chromeLight(), b.getCentreX(), b.getY(),
                                juce::Colour (0xff2f323a), b.getCentreX(), b.getBottom(), false);
        g.addColour (0.30, juce::Colour (0xffd4d7de));
        g.addColour (0.50, juce::Colour (0xff595d67));
        g.addColour (0.55, juce::Colour (0xff30333b));
        g.addColour (0.80, juce::Colour (0xff9a9ea9));
        return g;
    }

    //==========================================================================
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                            float pos, float startAngle, float endAngle,
                            juce::Slider&) override
    {
        auto area = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
        // The value arc is drawn outside the disc (radius + 3.5, stroke 3.0 -> reaches
        // ~5px past the disc edge). Leave enough margin on all sides so it isn't clipped
        // by the slider component's own bounds — previously only 3px was reserved.
        const float dia = juce::jmin (area.getWidth(), area.getHeight()) - 12.0f;
        auto disc = juce::Rectangle<float> (dia, dia).withCentre (area.getCentre());
        auto centre = disc.getCentre();
        const float radius = dia * 0.5f;
        const float angle  = startAngle + pos * (endAngle - startAngle);

        // Value arc hugging the knob
        const float arcR = radius + 3.5f;
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (gunmetalDark());
        g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path valueArc;
        valueArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);
        g.setColour (chromeLight());
        g.strokePath (valueArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Dark socket behind the knob
        g.setColour (juce::Colour (0xff0c0d10));
        g.fillEllipse (disc.expanded (2.5f));

        // Polished chrome body: bright top, dark equator band, light lower sheen
        juce::ColourGradient body (chromeLight(), centre.x, disc.getY(),
                                   juce::Colour (0xff26292f), centre.x, disc.getBottom(), false);
        body.addColour (0.48, juce::Colour (0xff9a9ea8));
        body.addColour (0.52, juce::Colour (0xff44474e));
        body.addColour (0.85, juce::Colour (0xff70747c));
        g.setGradientFill (body);
        g.fillEllipse (disc);

        // Bevel rim: bright outer edge, thin dark inner line
        g.setColour (chromeLight().withAlpha (0.9f));
        g.drawEllipse (disc, 1.5f);
        g.setColour (juce::Colour (0xff0c0d10));
        g.drawEllipse (disc.reduced (2.0f), 1.0f);

        // Big glossy specular highlight near the top
        auto spec = disc.reduced (radius * 0.30f);
        spec = spec.withHeight (spec.getHeight() * 0.52f).withY (disc.getY() + radius * 0.16f);
        juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.6f), spec.getCentreX(), spec.getY(),
                                    juce::Colours::transparentBlack, spec.getCentreX(), spec.getBottom(), false);
        g.setGradientFill (gloss);
        g.fillEllipse (spec);

        // Engraved dark pointer
        const float pw = juce::jmax (2.2f, radius * 0.16f);
        juce::Path pointer;
        pointer.addRoundedRectangle (-pw * 0.5f, -radius * 0.80f, pw, radius * 0.52f, pw * 0.5f);
        g.setColour (juce::Colour (0xff141519));
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));
    }

    //==========================================================================
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                bool highlighted, bool down) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
        const float corner = bounds.getHeight() * 0.28f;

        const bool isToggle = button.getClickingTogglesState();
        const bool active   = isToggle ? button.getToggleState() : true; // Generate always "on"

        if (active)
        {
            // Glossy chrome
            juce::ColourGradient grad (chromeLight(), bounds.getCentreX(), bounds.getY(),
                                       juce::Colour (0xff70737d), bounds.getCentreX(), bounds.getBottom(), false);
            grad.addColour (0.48, juce::Colour (0xffc2c5cd));
            grad.addColour (0.52, juce::Colour (0xff8b8f99));
            g.setGradientFill (grad);
        }
        else
        {
            juce::ColourGradient grad (gunmetal(), bounds.getCentreX(), bounds.getY(),
                                       gunmetalDark(), bounds.getCentreX(), bounds.getBottom(), false);
            g.setGradientFill (grad);
        }
        if (down)             g.setOpacity (0.85f);
        else if (highlighted) g.setOpacity (0.95f);
        g.fillRoundedRectangle (bounds, corner);
        g.setOpacity (1.0f);

        // Bright top edge + chrome outline
        g.setColour (juce::Colours::white.withAlpha (active ? 0.55f : 0.20f));
        g.drawLine (bounds.getX() + corner, bounds.getY() + 1.2f,
                    bounds.getRight() - corner, bounds.getY() + 1.2f, 1.2f);
        g.setColour (chromeMid());
        g.drawRoundedRectangle (bounds, corner, 1.2f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool) override
    {
        const bool isToggle = button.getClickingTogglesState();
        const bool active   = isToggle ? button.getToggleState() : true;

        g.setColour (active ? juce::Colour (0xff14151a) : textLight());
        g.setFont (juce::Font (juce::FontOptions (juce::jmin (16.0f, button.getHeight() * 0.42f), juce::Font::bold)));
        g.drawText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, false);
    }
};
