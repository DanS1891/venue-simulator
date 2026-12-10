#include "PluginEditor.h"
#include <BinaryData.h>

namespace
{
    const juce::Colour panel { 0xff0f0f11 };
    const juce::Colour control { 0xff1c1c20 };
    const juce::Colour outline { 0xff34343a };
    const juce::Colour textDim { 0xff9a9aa2 };

    juce::Font font (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
    }
}

//==============================================================================
VenueLookAndFeel::VenueLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha (0.85f));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, textDim);
    setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::outlineWhenEditingColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
}

void VenueLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (6.0f);
    const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
    auto r = bounds.withSizeKeepingCentre (size, size);
    const auto c = r.getCentre();
    const float radius = size * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    g.setColour (control);
    g.fillEllipse (r.reduced (6.0f));

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, radius - 2.0f, radius - 2.0f, 0.0f, startAngle, endAngle, true);
    value.addCentredArc (c.x, c.y, radius - 2.0f, radius - 2.0f, 0.0f, startAngle, angle, true);
    const juce::PathStrokeType stroke (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (outline);
    g.strokePath (track, stroke);
    g.setColour (accent);
    g.strokePath (value, stroke);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -(radius - 9.0f), 3.0f, radius * 0.45f, 1.5f);
    g.setColour (juce::Colours::white);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

void VenueLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                             bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();

    if (on)
    {
        g.setColour (accent.withAlpha (0.25f));
        g.fillRoundedRectangle (r.expanded (2.0f), 6.0f);
        g.setColour (accent);
    }
    else
    {
        g.setColour (control.brighter (highlighted ? 0.25f : 0.0f).darker (down ? 0.2f : 0.0f));
    }
    g.fillRoundedRectangle (r, 5.0f);

    if (! on)
    {
        g.setColour (outline);
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
    }
}

void VenueLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (font (13.0f, true));
    g.setColour (b.getToggleState() ? juce::Colours::white : textDim);
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 2), juce::Justification::centred, 1);
}

//==============================================================================
VenueSimEditor::VenueSimEditor (VenueSimProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    for (int v = 0; v < numVenues; ++v)
    {
        int size = 0;
        auto resName = juce::String (venues[v].id) + "_png";
        if (auto* data = BinaryData::getNamedResource (resName.toRawUTF8(), size))
            pictures[(size_t) v] = juce::ImageCache::getFromMemory (data, size);

        auto* b = venueButtons.add (new juce::TextButton (venues[v].name));
        b->setClickingTogglesState (false);
        b->onClick = [this, v] { setChoice ("venue", v); };
        addAndMakeVisible (b);
    }

    for (int i = 0; i < numPositions; ++i)
    {
        auto* b = positionButtons.add (new juce::TextButton (positionNames[i]));
        b->setClickingTogglesState (false);
        b->onClick = [this, i] { setChoice ("position", i); };
        addAndMakeVisible (b);
    }

    const char* ids[]   = { "crowd", "drive", "mix", "output" };
    const char* names[] = { "CROWD", "PA DRIVE", "MIX", "OUTPUT" };
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha (0.85f));
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, true, 80, 18);
        k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                      juce::MathConstants<float>::pi * 2.75f, true);
        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k.slider);
        k.label.setText (names[i], juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        k.label.setFont (font (12.0f, true));
        addAndMakeVisible (k.slider);
        addAndMakeVisible (k.label);
    }

    knobs[0].slider.setTooltip ("How packed the room is. More people = less reverb and duller highs.");

    setSize (900, 600);
    syncFromParameters();
    startTimerHz (30);
}

VenueSimEditor::~VenueSimEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VenueSimEditor::setChoice (const juce::String& paramId, int index)
{
    if (auto* param = proc.apvts.getParameter (paramId))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 ((float) index));
        param->endChangeGesture();
    }
    syncFromParameters();
}

void VenueSimEditor::syncFromParameters()
{
    const int v = proc.getVenue();
    const int p = proc.getPosition();
    if (v == shownVenue && p == shownPosition)
        return;

    shownVenue = v;
    shownPosition = p;
    lnf.accent = juce::Colour (venues[v].accent);

    for (int i = 0; i < venueButtons.size(); ++i)
        venueButtons[i]->setToggleState (i == v, juce::dontSendNotification);
    for (int i = 0; i < positionButtons.size(); ++i)
        positionButtons[i]->setToggleState (i == p, juce::dontSendNotification);

    repaint();
}

void VenueSimEditor::timerCallback()
{
    syncFromParameters();
    pulse += 0.12f;
    repaint (0, 0, getWidth(), imageHeight);
}

void VenueSimEditor::paint (juce::Graphics& g)
{
    const int v = juce::jmax (0, shownVenue);
    const auto& venue = venues[v];
    const auto accent = juce::Colour (venue.accent);
    const int w = getWidth();

    g.fillAll (panel);

    // The venue picture
    const auto imgArea = juce::Rectangle<int> (0, 0, w, imageHeight);
    if (pictures[(size_t) v].isValid())
        g.drawImage (pictures[(size_t) v], imgArea.toFloat(), juce::RectanglePlacement::fillDestination);

    // Shading so the text reads well
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.65f), 0.0f, 0.0f,
                                             juce::Colours::transparentBlack, 0.0f, 70.0f, false));
    g.fillRect (0, 0, w, 70);
    g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, 0.0f, (float) imageHeight - 150.0f,
                                             juce::Colours::black.withAlpha (0.9f), 0.0f, (float) imageHeight, false));
    g.fillRect (0, imageHeight - 150, w, 150);

    g.setColour (juce::Colours::white.withAlpha (0.9f));
    g.setFont (font (14.0f, true));
    g.drawText ("VENUE SIMULATOR", 22, 16, 300, 20, juce::Justification::left);
    g.setColour (accent);
    g.fillRect (22, 38, 34, 3);

    g.setColour (juce::Colours::white);
    g.setFont (font (36.0f, true));
    g.drawText (venue.name, 22, imageHeight - 92, 560, 42, juce::Justification::left);
    g.setColour (juce::Colours::white.withAlpha (0.7f));
    g.setFont (font (14.0f));
    g.drawText (venue.blurb, 24, imageHeight - 46, 600, 20, juce::Justification::left);

    // "You are here" marker in the crowd
    const int p = juce::jmax (0, shownPosition);
    const float markerY[] = { 215.0f, 270.0f, 330.0f };
    const float mx = (float) w - 170.0f;
    const float my = markerY[p];
    const float glow = 0.5f + 0.5f * std::sin (pulse);

    g.setColour (accent.withAlpha (0.25f + 0.25f * glow));
    g.fillEllipse (mx - 22.0f - 6.0f * glow, my - 22.0f - 6.0f * glow, 44.0f + 12.0f * glow, 44.0f + 12.0f * glow);
    g.setColour (juce::Colours::white);
    g.drawEllipse (mx - 13.0f, my - 13.0f, 26.0f, 26.0f, 2.0f);
    g.setColour (accent);
    g.fillEllipse (mx - 7.0f, my - 7.0f, 14.0f, 14.0f);

    g.setFont (font (12.0f, true));
    g.setColour (juce::Colours::white);
    g.drawText ("YOU ARE HERE", (int) mx + 22, (int) my - 16, 140, 16, juce::Justification::left);
    g.setColour (juce::Colours::white.withAlpha (0.7f));
    g.drawText (positionNames[p], (int) mx + 22, (int) my, 140, 16, juce::Justification::left);

    // Control panel
    g.setColour (accent);
    g.fillRect (0, imageHeight, w, 2);

    g.setColour (textDim);
    g.setFont (font (11.0f, true));
    g.drawText ("VENUE", 22, imageHeight + 12, 200, 14, juce::Justification::left);
    g.drawText ("WHERE YOU'RE STANDING", 22, imageHeight + 92, 300, 14, juce::Justification::left);

    g.setFont (font (12.0f));
    g.setColour (textDim.withAlpha (0.7f));
    g.drawText ("Put it last on the master. Listen only, then switch it off before you export.",
                22, getHeight() - 30, 430, 16, juce::Justification::left);
}

void VenueSimEditor::resized()
{
    const int w = getWidth();
    const int margin = 22, gap = 10;

    // Venue buttons across the full width
    const int vy = imageHeight + 30;
    const int vbw = (w - 2 * margin - gap * (numVenues - 1)) / numVenues;
    for (int i = 0; i < venueButtons.size(); ++i)
        venueButtons[i]->setBounds (margin + i * (vbw + gap), vy, vbw, 42);

    // Position buttons on the left
    const int py = imageHeight + 110;
    const int pbw = 132;
    for (int i = 0; i < positionButtons.size(); ++i)
        positionButtons[i]->setBounds (margin + i * (pbw + 8), py, pbw, 38);

    // Knobs on the right
    const int kx = margin + 3 * (pbw + 8) + 24;
    const int kw = (w - margin - kx) / (int) knobs.size();
    const int ky = imageHeight + 88;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int x = kx + (int) i * kw;
        knobs[i].label.setBounds (x, ky, kw, 16);
        knobs[i].slider.setBounds (x + (kw - 90) / 2, ky + 16, 90, 108);
    }
}
