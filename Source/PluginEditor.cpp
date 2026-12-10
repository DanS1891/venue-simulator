#include "PluginEditor.h"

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
    setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TooltipWindow::backgroundColourId, control);
    setColour (juce::TooltipWindow::textColourId, juce::Colours::white);
    setColour (juce::TooltipWindow::outlineColourId, outline);
}

void VenueLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (5.0f);
    const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
    auto r = bounds.withSizeKeepingCentre (size, size);
    const auto c = r.getCentre();
    const float radius = size * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    g.setColour (control);
    g.fillEllipse (r.reduced (5.0f));

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, radius - 2.0f, radius - 2.0f, 0.0f, startAngle, endAngle, true);
    value.addCentredArc (c.x, c.y, radius - 2.0f, radius - 2.0f, 0.0f, startAngle, angle, true);
    const juce::PathStrokeType stroke (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (outline);
    g.strokePath (track, stroke);
    g.setColour (accent);
    g.strokePath (value, stroke);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -(radius - 8.0f), 3.0f, radius * 0.45f, 1.5f);
    g.setColour (juce::Colours::white);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

void VenueLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                             bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const float alpha = b.isEnabled() ? 1.0f : 0.35f;

    if (on)
    {
        g.setColour (accent.withAlpha (0.25f * alpha));
        g.fillRoundedRectangle (r.expanded (2.0f), 6.0f);
        g.setColour (accent.withAlpha (alpha));
    }
    else
    {
        g.setColour (control.brighter (highlighted ? 0.25f : 0.0f).darker (down ? 0.2f : 0.0f).withAlpha (alpha));
    }
    g.fillRoundedRectangle (r, 5.0f);

    if (! on)
    {
        g.setColour (outline.withAlpha (alpha));
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
    }
}

void VenueLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (font (12.5f, true));
    auto col = b.getToggleState() ? (accent.getPerceivedBrightness() > 0.62f ? juce::Colours::black : juce::Colours::white)
                                  : textDim;
    g.setColour (col.withAlpha (b.isEnabled() ? 1.0f : 0.35f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 2), juce::Justification::centred, 1);
}

//==============================================================================
void ColourSwatches::paint (juce::Graphics& g)
{
    for (int i = 0; i < numLightColours; ++i)
    {
        auto r = juce::Rectangle<float> ((float) (i * (dot + gap)), 0.0f, (float) dot, (float) dot).reduced (3.0f);

        if (i == 0)
        {
            g.setColour (venueColour);
            g.fillEllipse (r);
            g.setColour (juce::Colours::black.withAlpha (0.7f));
            g.setFont (font (10.0f, true));
            g.drawText ("V", r, juce::Justification::centred);
        }
        else if (i == numLightColours - 1)
        {
            // rainbow wheel for "cycle"
            for (int s = 0; s < 6; ++s)
            {
                juce::Path seg;
                seg.addPieSegment (r, (float) s / 6.0f * juce::MathConstants<float>::twoPi,
                                   (float) (s + 1) / 6.0f * juce::MathConstants<float>::twoPi, 0.0f);
                g.setColour (juce::Colour::fromHSV ((float) s / 6.0f, 0.85f, 1.0f, 1.0f));
                g.fillPath (seg);
            }
        }
        else
        {
            g.setColour (juce::Colour (lightColourValues[i]));
            g.fillEllipse (r);
        }

        if (i == selected)
        {
            g.setColour (juce::Colours::white);
            g.drawEllipse (r.expanded (2.5f), 2.0f);
        }
    }
}

void ColourSwatches::mouseUp (const juce::MouseEvent& e)
{
    const int i = e.x / (dot + gap);
    if (i >= 0 && i < numLightColours && onPick)
        onPick (i);
}

//==============================================================================
void LoudnessMeter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (control);
    g.fillRoundedRectangle (r, 6.0f);

    auto inner = r.reduced (10.0f, 8.0f);
    g.setColour (textDim);
    g.setFont (font (10.5f, true));
    g.drawText ("LOUDNESS", inner.removeFromTop (14.0f), juce::Justification::left);

    g.setColour (juce::Colours::white);
    g.setFont (font (20.0f, true));
    const auto lufsTxt = lufs <= -69.0f ? juce::String ("--") : juce::String (lufs, 1);
    auto valueRow = inner.removeFromTop (24.0f);
    g.drawText (lufsTxt + " LUFS", valueRow, juce::Justification::left);

    // bar from -30 to 0 LUFS, with schranz club-master zone (-8 to -5) marked
    auto bar = inner.removeFromTop (8.0f);
    g.setColour (outline);
    g.fillRoundedRectangle (bar, 3.0f);
    auto toX = [&] (float db) { return bar.getX() + bar.getWidth() * juce::jlimit (0.0f, 1.0f, (db + 30.0f) / 30.0f); };
    g.setColour (juce::Colour (0xff4cff8a).withAlpha (0.25f));
    g.fillRect (juce::Rectangle<float> (toX (-8.0f), bar.getY(), toX (-5.0f) - toX (-8.0f), bar.getHeight()));
    g.setColour (accent);
    g.fillRoundedRectangle (bar.withWidth (toX (lufs) - bar.getX()), 3.0f);
    g.setColour (juce::Colours::white);
    g.fillRect (toX (peakDb) - 1.0f, bar.getY() - 2.0f, 2.0f, bar.getHeight() + 4.0f);

    inner.removeFromTop (6.0f);
    g.setFont (font (11.0f, true));
    auto row = inner.removeFromTop (14.0f);
    g.setColour (textDim);
    g.drawText ("PEAK", row, juce::Justification::left);
    g.setColour (peakDb > -0.3f ? juce::Colour (0xffff4040) : juce::Colours::white);
    g.drawText (peakDb <= -69.0f ? juce::String ("--") : juce::String (peakDb, 1) + " dB", row, juce::Justification::right);

    row = inner.removeFromTop (14.0f);
    g.setColour (textDim);
    g.drawText ("PA SQUASH", row, juce::Justification::left);
    g.setColour (squashDb < 2.0f ? juce::Colour (0xff4cff8a) : squashDb < 4.0f ? juce::Colour (0xffffb020) : juce::Colour (0xffff4040));
    g.drawText (juce::String (squashDb, 1) + " dB", row, juce::Justification::right);

    row = inner.removeFromTop (14.0f);
    g.setColour (textDim);
    g.drawText ("LEVEL MATCH", row, juce::Justification::left);
    g.setColour (juce::Colours::white.withAlpha (0.8f));
    g.drawText (matching ? (matchDb >= 0.0f ? "+" : "") + juce::String (matchDb, 1) + " dB" : juce::String ("OFF"),
                row, juce::Justification::right);
}

//==============================================================================
VenueSimEditor::VenueSimEditor (VenueSimProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (scene);

    for (int v = 0; v < numVenues; ++v)
    {
        auto* b = venueButtons.add (new juce::TextButton (venues[v].button));
        b->onClick = [this, v] { setChoice ("venue", v); };
        b->setTooltip (venues[v].blurb);
        addAndMakeVisible (b);
    }

    for (int i = 0; i < numPositions; ++i)
    {
        auto* b = positionButtons.add (new juce::TextButton (positionNames[i]));
        b->onClick = [this, i] { setChoice ("position", i); };
        addAndMakeVisible (b);
    }

    venueListen.onClick = [this] { setChoice ("listen", 0); };
    studioListen.onClick = [this] { setChoice ("listen", 1); };
    venueListen.setTooltip ("Hear your track in the venue");
    studioListen.setTooltip ("Hear your track as it is now, to compare");
    addAndMakeVisible (venueListen);
    addAndMakeVisible (studioListen);

    levelMatch.setClickingTogglesState (true);
    levelMatch.setTooltip ("Keeps the venue as loud as your studio mix, so A/B is a fair comparison");
    levelMatchAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "levelMatch", levelMatch);
    addAndMakeVisible (levelMatch);

    strobe.setClickingTogglesState (true);
    strobe.setTooltip ("White flash on every beat (visual only)");
    strobeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "strobe", strobe);
    addAndMakeVisible (strobe);

    swatches.onPick = [this] (int i) { setChoice ("lightColour", i); };
    addAndMakeVisible (swatches);
    addAndMakeVisible (meter);

    const char* ids[]   = { "crowd", "crowdNoise", "drive", "mix", "output" };
    const char* names[] = { "CROWD", "CROWD NOISE", "PA DRIVE", "MIX", "OUTPUT" };
    const char* tips[]  = { "How packed the room is: more people = less reverb, duller highs, more dancers",
                            "Crowd roar, swells and whistles, played into the room",
                            "How hard the sound system is pushed",
                            "100% = full venue. Lower to blend your dry track back in",
                            "Volume trim" };
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha (0.85f));
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, true, 70, 18);
        k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                      juce::MathConstants<float>::pi * 2.75f, true);
        k.slider.setTooltip (tips[i]);
        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k.slider);
        k.label.setText (names[i], juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        k.label.setFont (font (11.0f, true));
        addAndMakeVisible (k.slider);
        addAndMakeVisible (k.label);
    }

    setSize (VenueScene::sceneWidth, sceneH + 300);
    lastFrameMs = juce::Time::getMillisecondCounterHiRes();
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

juce::Colour VenueSimEditor::currentLightColour (double beat) const
{
    const int c = juce::jlimit (0, numLightColours - 1, (int) proc.apvts.getRawParameterValue ("lightColour")->load());
    if (c == 0)
        return juce::Colour (venues[proc.getVenue()].accent);
    if (c == numLightColours - 1)
    {
        const double bar = std::floor (beat / 4.0);
        return juce::Colour::fromHSV ((float) std::fmod (bar * 0.137, 1.0), 0.85f, 1.0f, 1.0f);
    }
    return juce::Colour (lightColourValues[c]);
}

void VenueSimEditor::syncFromParameters()
{
    const int v = proc.getVenue();
    const int p = proc.getPosition();
    const bool check = venues[v].checkMode;
    const bool studio = proc.apvts.getRawParameterValue ("listen")->load() > 0.5f;
    const int colour = (int) proc.apvts.getRawParameterValue ("lightColour")->load();

    if (v != shownVenue)
    {
        shownVenue = v;
        scene.setVenue (v);
        repaint();
    }

    lnf.accent = juce::Colour (venues[v].accent);
    swatches.venueColour = lnf.accent;
    if (swatches.selected != colour)
    {
        swatches.selected = colour;
        swatches.repaint();
    }

    for (int i = 0; i < venueButtons.size(); ++i)
        venueButtons[i]->setToggleState (i == v, juce::dontSendNotification);
    for (int i = 0; i < positionButtons.size(); ++i)
    {
        positionButtons[i]->setToggleState (i == p && ! check, juce::dontSendNotification);
        positionButtons[i]->setEnabled (! check);
    }
    knobs[0].slider.setEnabled (! check);
    knobs[1].slider.setEnabled (! check);
    venueListen.setToggleState (! studio, juce::dontSendNotification);
    studioListen.setToggleState (studio, juce::dontSendNotification);
}

void VenueSimEditor::timerCallback()
{
    syncFromParameters();

    // Work out where we are in the music
    const double now = juce::Time::getMillisecondCounterHiRes();
    const double dt = juce::jlimit (0.0, 0.2, (now - lastFrameMs) / 1000.0);
    lastFrameMs = now;

    const double bpm = proc.hostBpm.load();
    const bool playing = proc.hostPlaying.load() && (now - proc.hostTimeMs.load()) < 500.0;
    double beat;
    if (playing)
    {
        beat = proc.hostPpq.load() + (now - proc.hostTimeMs.load()) / 1000.0 * bpm / 60.0;
        idleBeat = beat;
    }
    else
    {
        idleBeat += dt * bpm / 60.0 * 0.5; // gentle sway while stopped
        beat = idleBeat;
    }
    const float target = playing ? 1.0f : 0.2f;
    energy += (target - energy) * (float) juce::jmin (1.0, dt * 3.0);

    const int v = proc.getVenue();
    scene.setState (proc.getPosition(), proc.apvts.getRawParameterValue ("crowd")->load(),
                    currentLightColour (beat), strobe.getToggleState(),
                    studioListen.getToggleState());
    scene.setTempo (beat, bpm, playing, energy, proc.meterLevel.load());
    scene.repaint();

    meter.lufs = proc.meterLufs.load();
    meter.peakDb = proc.meterPeakDb.load();
    meter.squashDb = proc.meterSquashDb.load();
    meter.matchDb = proc.meterMatchDb.load();
    meter.matching = levelMatch.getToggleState();
    meter.accent = juce::Colour (venues[v].accent);
    meter.repaint();
}

void VenueSimEditor::renderFrameForTest (double beat, bool playing)
{
    syncFromParameters();
    scene.setState (proc.getPosition(), proc.apvts.getRawParameterValue ("crowd")->load(),
                    currentLightColour (beat), strobe.getToggleState(), studioListen.getToggleState());
    scene.setTempo (beat, proc.hostBpm.load(), playing, playing ? 1.0f : 0.2f, 0.6f);
    meter.lufs = proc.meterLufs.load();
    meter.peakDb = proc.meterPeakDb.load();
    meter.squashDb = proc.meterSquashDb.load();
    meter.matchDb = proc.meterMatchDb.load();
    meter.matching = levelMatch.getToggleState();
    meter.accent = juce::Colour (venues[proc.getVenue()].accent);
}

void VenueSimEditor::paint (juce::Graphics& g)
{
    g.fillAll (panel);
    const auto accent = juce::Colour (venues[juce::jmax (0, shownVenue)].accent);
    g.setColour (accent);
    g.fillRect (0, sceneH, getWidth(), 2);

    g.setColour (textDim);
    g.setFont (font (11.0f, true));
    g.drawText ("VENUE", 22, sceneH + 12, 200, 14, juce::Justification::left);
    g.drawText ("CHECK ON", 630, sceneH + 12, 200, 14, juce::Justification::left);
    g.drawText ("WHERE YOU'RE STANDING", 22, sceneH + 88, 300, 14, juce::Justification::left);
    g.drawText ("LIGHTS", 22, sceneH + 156, 200, 14, juce::Justification::left);
    g.drawText ("LISTEN", 846, sceneH + 88, 200, 14, juce::Justification::left);

    g.setFont (font (11.5f));
    g.setColour (textDim.withAlpha (0.7f));
    g.drawText ("Put it last on the master. Flick VENUE / STUDIO to compare, and switch it off before you export.",
                22, getHeight() - 26, 620, 16, juce::Justification::left);
}

void VenueSimEditor::resized()
{
    scene.setBounds (0, 0, VenueScene::sceneWidth, sceneH);

    const int m = 22;
    // venue + check-on buttons
    const int vy = sceneH + 30;
    for (int i = 0; i < numRealVenues; ++i)
        venueButtons[i]->setBounds (m + i * 148, vy, 140, 40);
    for (int i = numRealVenues; i < numVenues; ++i)
        venueButtons[i]->setBounds (630 + (i - numRealVenues) * 132, vy, 124, 40);

    // positions
    for (int i = 0; i < numPositions; ++i)
        positionButtons[i]->setBounds (m + i * 150, sceneH + 106, 142, 34);

    // lights
    swatches.setBounds (m, sceneH + 176, numLightColours * (ColourSwatches::dot + ColourSwatches::gap), ColourSwatches::dot);
    strobe.setBounds (m + 316, sceneH + 175, 126, 28);

    // knobs
    const int kx = 486, kw = 68;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int x = kx + (int) i * kw;
        knobs[i].label.setBounds (x - 4, sceneH + 88, kw + 8, 14);
        knobs[i].slider.setBounds (x, sceneH + 104, kw, 96);
    }

    // listen A/B, level match, meter
    venueListen.setBounds (846, sceneH + 106, 84, 34);
    studioListen.setBounds (934, sceneH + 106, 84, 34);
    levelMatch.setBounds (846, sceneH + 146, 172, 26);
    meter.setBounds (846, sceneH + 180, 172, 112);
}
