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

    constexpr int panelH = 390;
}

//==============================================================================
VenueLookAndFeel::VenueLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha (0.85f));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::backgroundColourId, outline);
    setColour (juce::Label::textColourId, textDim);
    setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff26262c));
    setColour (juce::TooltipWindow::textColourId, juce::Colours::white);
    setColour (juce::TooltipWindow::outlineColourId, outline);
    setColour (juce::ComboBox::backgroundColourId, control);
    setColour (juce::ComboBox::outlineColourId, outline);
    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::ComboBox::arrowColourId, textDim);
    setColour (juce::PopupMenu::backgroundColourId, control);
    setColour (juce::PopupMenu::textColourId, juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, outline);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void VenueLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, juce::Slider& s)
{
    auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (5.0f);
    const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
    auto r = bounds.withSizeKeepingCentre (size, size);
    const auto c = r.getCentre();
    const float radius = size * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float alpha = s.isEnabled() ? 1.0f : 0.35f;

    g.setColour (control.withAlpha (alpha));
    g.fillEllipse (r.reduced (5.0f));

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, radius - 2.0f, radius - 2.0f, 0.0f, startAngle, endAngle, true);
    value.addCentredArc (c.x, c.y, radius - 2.0f, radius - 2.0f, 0.0f, startAngle, angle, true);
    const juce::PathStrokeType stroke (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (outline.withAlpha (alpha));
    g.strokePath (track, stroke);
    g.setColour (accent.withAlpha (alpha));
    g.strokePath (value, stroke);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -(radius - 8.0f), 3.0f, radius * 0.45f, 1.5f);
    g.setColour (juce::Colours::white.withAlpha (alpha));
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
    g.setFont (font (12.0f, true));
    auto col = b.getToggleState() ? (accent.getPerceivedBrightness() > 0.62f ? juce::Colours::black : juce::Colours::white)
                                  : textDim;
    g.setColour (col.withAlpha (b.isEnabled() ? 1.0f : 0.35f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (5, 2), juce::Justification::centred, 2, 0.9f);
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

void ColourSwatches::mouseMove (const juce::MouseEvent& e)
{
    const int i = juce::jlimit (0, numLightColours - 1, e.x / (dot + gap));
    const juce::String tips[numLightColours] = {
        "Venue colour: the light colour that suits this venue", "Red", "Green", "Blue", "Purple", "Pink", "Amber", "White",
        "Cycle: a new colour every bar" };
    setTooltip ("Light colour: " + tips[i]);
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
    g.drawText (lufsTxt + " LUFS", inner.removeFromTop (24.0f), juce::Justification::left);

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

    // Drag "you are here"
    scene.onDragStart = [this]
    {
        for (auto* id : { "distance", "side" })
            if (auto* prm = proc.apvts.getParameter (id)) prm->beginChangeGesture();
    };
    scene.onMarkerMoved = [this] (float d, float s)
    {
        if (auto* prm = proc.apvts.getParameter ("distance")) prm->setValueNotifyingHost (prm->convertTo0to1 (d));
        if (auto* prm = proc.apvts.getParameter ("side"))     prm->setValueNotifyingHost (prm->convertTo0to1 (s));
    };
    scene.onTimeOfDay = [this] (int i) { setChoice ("timeOfDay", i); };
    scene.onDragEnd = [this]
    {
        for (auto* id : { "distance", "side" })
            if (auto* prm = proc.apvts.getParameter (id)) prm->endChangeGesture();
    };

    for (int v = 0; v < numVenues; ++v)
    {
        // buttons are stored by venue index; resized() lays them out in venueButtonOrder
        auto* b = venueButtons.add (new juce::TextButton (venues[v].button));
        b->onClick = [this, v] { setChoice ("venue", v); };
        b->setTooltip (juce::String (venues[v].name) + ": " + venues[v].blurb);
        addAndMakeVisible (b);
    }

    const char* presetTips[] = { "Right up by the speakers: punchy, loud, mostly direct sound",
                                 "In the middle of the crowd: a balance of PA and room",
                                 "At the back or by the bar: more room, softer top end, narrower stereo" };
    for (int i = 0; i < numPositions; ++i)
    {
        auto* b = positionButtons.add (new juce::TextButton (positionNames[i]));
        b->onClick = [this, i] { setPosition (presetDistances[i], 0.0f); };
        b->setTooltip (juce::String (presetTips[i]) + ". Or drag YOU ARE HERE in the picture for anywhere in between.");
        addAndMakeVisible (b);
    }

    venueListen.onClick = [this] { setChoice ("listen", 0); };
    studioListen.onClick = [this] { setChoice ("listen", 1); };
    venueListen.setTooltip ("Hear your track in the venue");
    studioListen.setTooltip ("Hear your track exactly as it is, to compare (A/B)");
    addAndMakeVisible (venueListen);
    addAndMakeVisible (studioListen);

    levelMatch.setClickingTogglesState (true);
    levelMatch.setTooltip ("Keeps the venue as loud as your studio mix, so flicking VENUE / STUDIO is a fair comparison");
    levelMatchAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "levelMatch", levelMatch);
    addAndMakeVisible (levelMatch);

    swatches.onPick = [this] (int i) { setChoice ("lightColour", i); };
    swatches.setTooltip ("Light colour");
    addAndMakeVisible (swatches);

    meter.setTooltip ("LUFS: how loud the venue output is (the green zone is a typical club master).\n"
                      "PEAK: highest level (red = clipping).\n"
                      "PA SQUASH: how much the PA is flattening your kicks. Green is fine, red means the punch is going.");
    addAndMakeVisible (meter);

    showBox.addItemList ([] { juce::StringArray a; for (auto* n : lightShowNames) a.add (n); return a; }(), 1);
    showBox.setTooltip ("Light show style:\n" + juce::String (lightShowTips[0]) + "\n" + lightShowTips[1] + "\n"
                        + lightShowTips[2] + "\n" + lightShowTips[3] + "\n" + lightShowTips[4]);
    showAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "lightShow", showBox);
    addAndMakeVisible (showBox);

    strobeBox.addItemList ([] { juce::StringArray a; for (auto* n : strobeModeNames) a.add (n); return a; }(), 1);
    strobeBox.setTooltip ("Strobe (visual only):\nWhite: white flash on every beat\nColour: flash in the light colour\n"
                          "Colour burst: rapid colour flashes through the last beat of every bar");
    strobeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "strobeMode", strobeBox);
    addAndMakeVisible (strobeBox);

    darkness.setSliderStyle (juce::Slider::LinearHorizontal);
    darkness.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    darkness.setColour (juce::Slider::trackColourId, juce::Colour (0xff55555c));
    darkness.setColour (juce::Slider::thumbColourId, juce::Colours::white);
    darkness.setTooltip ("Darkness: turns the house lights down. All the way up = pitch black, "
                         "with only the light show and strobes. Great with the Dark show and a colour strobe.");
    darknessAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "darkness", darkness);
    addAndMakeVisible (darkness);

    auto setupLinear = [this] (juce::Slider& sl, const char* id, const juce::String& tip,
                               std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att)
    {
        sl.setSliderStyle (juce::Slider::LinearHorizontal);
        sl.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        sl.setColour (juce::Slider::trackColourId, juce::Colour (0xff55555c));
        sl.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        sl.setTooltip (tip);
        att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, sl);
        addAndMakeVisible (sl);
    };
    setupLinear (phones, "phones", "Phones: how many people in the crowd are holding their phones up to film the DJ (visual only)", phonesAttach);
    setupLinear (flashes, "flashes", "Camera flashes: how often the phones fire their flash at the DJ (visual only)", flashesAttach);

    poleBox.addItemList ([] { juce::StringArray a; for (auto* n : poleModeNames) a.add (n); return a; }(), 1);
    poleBox.setTooltip ("Pillar lights (Warehouse and Depot): lights where the pillars meet the roof, angled into the crowd.\n"
                        "All together: pulse on the beat\nRun: chase from the stage towards you\nRun & back: chase out and back\n"
                        "Flash: all hit on every beat\nAlternate: every other pillar swaps each beat\nRandom: a new random set every 8th note");
    poleAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "poleLights", poleBox);
    addAndMakeVisible (poleBox);

    loadCrowd.setTooltip ("Use your own crowd recording (WAV, MP3, FLAC or AIFF). It loops automatically, "
                          "plays into the room, and is remembered with your project.\n"
                          "Tip: save a file as Documents > Venue Simulator > Default Crowd.wav and every new "
                          "Venue Simulator uses it automatically.");
    loadCrowd.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Choose a crowd recording", juce::File(),
                                                       "*.wav;*.mp3;*.flac;*.aif;*.aiff;*.ogg");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (f.existsAsFile() && ! proc.loadCrowdFile (f))
                                      crowdFileLabel.setText ("Couldn't read that file", juce::dontSendNotification);
                              });
    };
    builtInCrowd.setTooltip ("Go back to the built-in crowd (roar, swells and whistles)");
    builtInCrowd.onClick = [this] { proc.clearCrowdFile(); };
    crowdFileLabel.setFont (font (11.5f));
    crowdFileLabel.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.8f));
    addAndMakeVisible (loadCrowd);
    addAndMakeVisible (builtInCrowd);
    addAndMakeVisible (crowdFileLabel);

    const char* ids[]   = { "crowd", "drive", "mix", "output" };
    const char* names[] = { "CROWD", "PA DRIVE", "MIX", "OUTPUT" };
    const char* tips[]  = { "Crowd: how packed the room is. More people = less reverb, softer highs, and more dancers in the picture",
                            "PA drive: how hard the sound system is pushed. More = gritty and squashed. Watch PA SQUASH in the meter",
                            "Mix: 100% = full venue. Lower it to blend your untouched track back in",
                            "Output: volume trim for the whole plugin" };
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
        k.label.setTooltip (tips[i]);
        addAndMakeVisible (k.slider);
        addAndMakeVisible (k.label);
    }

    // ---- mixer
    auto setupFader = [this] (juce::Slider& sl, const char* id, const juce::String& tip,
                              std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att)
    {
        sl.setSliderStyle (juce::Slider::LinearHorizontal);
        sl.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        sl.setColour (juce::Slider::trackColourId, juce::Colour (0xff55555c));
        sl.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        sl.setTooltip (tip);
        att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, sl);
        addAndMakeVisible (sl);
    };
    setupFader (musicFader, "musicLevel", "Music: the level of your track in the venue. Pull it down to hear more crowd. Double-click to reset", musicAttach);
    setupFader (crowdFader, "crowdNoise", "Crowd: how loud the crowd is (built-in roar and whistles, or your own recording). "
                                          "It plays into the room and stops when you stop Ableton", crowdAttach);
    musicFader.setDoubleClickReturnValue (true, 0.0);
    soloCrowd.setClickingTogglesState (true);
    soloCrowd.setTooltip ("Solo crowd: hear only the crowd in the room, with your music muted. Click again to bring the music back");
    soloAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "crowdSolo", soloCrowd);
    addAndMakeVisible (soloCrowd);
    for (auto* l : { &musicValue, &crowdValue, &darknessValue })
    {
        l->setFont (font (11.0f, true));
        l->setJustificationType (juce::Justification::centredRight);
        l->setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.8f));
        l->setInterceptsMouseClicks (false, false);
        addAndMakeVisible (l);
    }

    // ---- car route
    routeBox.addItemList ({ "City", "Bridge", "Both" }, 1);
    routeBox.setTooltip ("Car drive: through the city, over a suspension bridge, or both (switches every 16 bars). "
                         "One street light passes per bar, so the drive moves with your track");
    routeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "carRoute", routeBox);
    addChildComponent (routeBox);

    auto setupCarBox = [this] (juce::ComboBox& box, const char* id, const juce::StringArray& items, const juce::String& tip,
                               std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& att)
    {
        box.addItemList (items, 1);
        box.setTooltip (tip);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, box);
        addChildComponent (box);
    };
    setupCarBox (speedBox, "carSpeed", { "Cruise", "Fast", "Flat out" },
                 "Speed of the drive. It follows your tempo: at 150 BPM, Cruise is about 40 mph, Fast about 70 and Flat out about 100 mph", speedAttach);
    setupCarBox (streetBox, "streetLights", { "Steady", "Pulse", "Chase", "Strobe", "Colour" },
                 "Street lights: Steady, Pulse on the beat, Chase down the street, Strobe on the beat, or the light Colour you pick below",
                 streetAttach);
    setupCarBox (buildingBox, "buildingLights", { "Normal", "Pulse", "Wave", "Flicker", "Colour" },
                 "Building lights: Normal, Pulse on the beat, a Wave climbing the floors, random Flicker, or the light Colour you pick below",
                 buildingAttach);

    // ---- animation quality (saved with the project, not automatable)
    animBox.addItemList ({ "Smooth (30 fps)", "Eco (15 fps)", "Off (still picture)" }, 1);
    animBox.setTooltip ("Animation: how smoothly the picture moves. Eco halves the drawing work; Off shows a still picture. "
                        "The sound is exactly the same in every setting, and nothing is drawn while the plugin window is closed");
    animBox.onChange = [this]
    {
        setAnimMode (animBox.getSelectedItemIndex());
        proc.apvts.state.setProperty ("animMode", animMode, nullptr);
    };
    addAndMakeVisible (animBox);

    cpuLabel.setFont (font (11.0f, true));
    cpuLabel.setJustificationType (juce::Justification::centredRight);
    cpuLabel.setColour (juce::Label::textColourId, textDim);
    cpuLabel.setTooltip ("CPU use.\nAUDIO: how much of the audio time this plugin takes (affects playback; under 10% is easy going).\n"
                         "DISPLAY: how busy the animation keeps your computer's screen drawing. It only runs while this window is open. "
                         "If Ableton feels sluggish, set Animation to Eco or Off; the sound is identical");
    addAndMakeVisible (cpuLabel);
    animMode = juce::jlimit (0, 2, (int) proc.apvts.state.getProperty ("animMode", 0));
    animBox.setSelectedItemIndex (animMode, juce::dontSendNotification);

    // ---- support link
    supportButton.setTooltip ("Enjoying Venue Simulator? You can support it at buymeacoffee.com/dan189 (opens your browser)");
    supportButton.onClick = [] { juce::URL ("https://buymeacoffee.com/dan189").launchInDefaultBrowser(); };
    supportButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xffffdd00));
    addAndMakeVisible (supportButton);

    // ---- window size
    sizeBox.addItemList ({ "75%", "100%", "125%", "150%" }, 1);
    sizeBox.setTooltip ("Window size. You can also drag the bottom-right corner");
    sizeBox.onChange = [this]
    {
        const float scales[] = { 0.75f, 1.0f, 1.25f, 1.5f };
        const float sc = scales[juce::jlimit (0, 3, sizeBox.getSelectedItemIndex())];
        setSize (juce::roundToInt (baseW * sc), juce::roundToInt (baseH * sc));
    };
    addAndMakeVisible (sizeBox);

    // Move every control into the scaled panel (the tooltip window stays on the editor)
    for (auto* child : juce::Array<juce::Component*> (getChildren()))
    {
        if (child == &tooltips)
            continue;
        const bool visible = child->isVisible();
        removeChildComponent (child);
        content.addChildComponent (child);
        child->setVisible (visible);
    }
    content.painter = [this] (juce::Graphics& g) { paintPanel (g); };
    addAndMakeVisible (content);
    content.setBounds (0, 0, baseW, baseH);
    layoutContent();

    const float savedScale = juce::jlimit (0.6f, 1.8f, (float) (double) proc.apvts.state.getProperty ("uiScale", 1.0));
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (baseW * 0.6f), juce::roundToInt (baseH * 0.6f),
                     juce::roundToInt (baseW * 1.8f), juce::roundToInt (baseH * 1.8f));
    getConstrainer()->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (juce::roundToInt (baseW * savedScale), juce::roundToInt (baseH * savedScale));
    constructed = true;
    lastFrameMs = juce::Time::getMillisecondCounterHiRes();
    syncFromParameters();
    setAnimMode (animMode);
}

void VenueSimEditor::setAnimMode (int mode)
{
    animMode = juce::jlimit (0, 2, mode);
    startTimerHz (animMode == 0 ? 30 : animMode == 1 ? 15 : 5);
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

void VenueSimEditor::setPosition (float distance, float side)
{
    const std::pair<const char*, float> values[] = { { "distance", distance }, { "side", side } };
    for (auto& [id, value] : values)
    {
        if (auto* param = proc.apvts.getParameter (id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (value));
            param->endChangeGesture();
        }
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
    const bool check = venues[v].checkMode;
    const bool studio = proc.apvts.getRawParameterValue ("listen")->load() > 0.5f;
    const int colour = (int) proc.apvts.getRawParameterValue ("lightColour")->load();
    const float distance = proc.getDistance();
    const float side = proc.getSide();

    if (v != shownVenue)
    {
        shownVenue = v;
        scene.setVenue (v);
        content.repaint();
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
        const bool near = std::abs (distance - presetDistances[i]) < 0.12f && std::abs (side) < 0.2f;
        positionButtons[i]->setToggleState (near && ! check, juce::dontSendNotification);
        positionButtons[i]->setEnabled (! check);
    }
    // Phone / car / laptop: hide everything that doesn't apply
    const bool poles = ! check && scene.hasPillarLights();
    const bool car = juce::String (venues[v].id) == "car";
    if (check != checkModeShown || poles != polesShown || car != carShown)
    {
        checkModeShown = check;
        polesShown = poles;
        carShown = car;
        knobs[0].slider.setVisible (! check);
        knobs[0].label.setVisible (! check);
        for (auto* c : std::initializer_list<juce::Component*> { &showBox, &strobeBox, &darkness, &loadCrowd, &builtInCrowd,
                                                                 &crowdFileLabel, &swatches, &phones, &flashes,
                                                                 &musicFader, &crowdFader, &soloCrowd, &musicValue,
                                                                 &crowdValue, &darknessValue })
            c->setVisible (! check);
        routeBox.setVisible (car);
        speedBox.setVisible (car);
        streetBox.setVisible (car);
        buildingBox.setVisible (car);
        swatches.setVisible (! check || car);
        swatches.setTopLeftPosition (22, sceneH + (car ? 282 : 170));
        for (auto* b : positionButtons)
            b->setVisible (! check);
        poleBox.setVisible (poles);
        repaint();
    }
    venueListen.setToggleState (! studio, juce::dontSendNotification);
    studioListen.setToggleState (studio, juce::dontSendNotification);

    const auto name = proc.getCrowdFileName();
    const auto labelText = name.isEmpty() ? juce::String ("Built-in crowd")
                         : proc.isUsingDefaultCrowd() ? juce::String ("Default crowd (Documents > Venue Simulator)")
                                                      : "Your recording: " + name;
    if (crowdFileLabel.getText() != labelText && crowdFileLabel.getText() != "Couldn't read that file")
        crowdFileLabel.setText (labelText, juce::dontSendNotification);
    builtInCrowd.setToggleState (name.isEmpty(), juce::dontSendNotification);

    const float mdb = proc.apvts.getRawParameterValue ("musicLevel")->load();
    musicValue.setText (soloCrowd.getToggleState() ? juce::String ("MUTED") : mdb <= -39.9f ? juce::String ("OFF")
                        : (mdb > 0.0f ? "+" : "") + juce::String (mdb, 1) + " dB", juce::dontSendNotification);
    crowdValue.setText (juce::String (juce::roundToInt (proc.apvts.getRawParameterValue ("crowdNoise")->load() * 100.0f)) + "%",
                        juce::dontSendNotification);
    darknessValue.setText (juce::String (juce::roundToInt (proc.apvts.getRawParameterValue ("darkness")->load() * 100.0f)) + "%",
                           juce::dontSendNotification);
}

void VenueSimEditor::timerCallback()
{
    syncFromParameters();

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
    if (animMode == 2)
        beat = 16.05;   // still picture: a moment just after the kick
    const float target = playing ? 1.0f : 0.2f;
    energy += (target - energy) * (float) juce::jmin (1.0, dt * 3.0);

    renderFrameForTest (beat, playing);
    if (animMode != 2)
        scene.advance ((float) dt);
    scene.setTempo (beat, bpm, playing, energy, proc.meterLevel.load());
    scene.repaint();
    meter.repaint();

    if (++cpuCounter % 6 == 0)
    {
        const float audioPct = proc.cpuAudio.load() * 100.0f;
        const float fps = animMode == 0 ? 30.0f : animMode == 1 ? 15.0f : 5.0f;
        const float displayPct = scene.paintMs * fps / 10.0f;   // ms per second / 1000 * 100
        auto colourFor = [] (float pct, float warn, float bad)
        {
            return pct < warn ? juce::Colour (0xff4cff8a) : pct < bad ? juce::Colour (0xffffb020) : juce::Colour (0xffff4040);
        };
        cpuLabel.setText ("CPU  audio " + juce::String (audioPct, 1) + "%   display " + juce::String (juce::roundToInt (displayPct)) + "%",
                          juce::dontSendNotification);
        cpuLabel.setColour (juce::Label::textColourId, colourFor (juce::jmax (audioPct * 3.0f, displayPct), 30.0f, 60.0f));
    }
}

void VenueSimEditor::renderFrameForTest (double beat, bool playing)
{
    syncFromParameters();
    VenueScene::Look look;
    look.distance = proc.getDistance();
    look.side = proc.getSide();
    look.density = proc.apvts.getRawParameterValue ("crowd")->load();
    look.darkness = proc.apvts.getRawParameterValue ("darkness")->load();
    look.light = currentLightColour (beat);
    look.show = (int) proc.apvts.getRawParameterValue ("lightShow")->load();
    look.strobe = (int) proc.apvts.getRawParameterValue ("strobeMode")->load();
    look.studio = studioListen.getToggleState();
    look.phones = proc.apvts.getRawParameterValue ("phones")->load();
    look.flashes = proc.apvts.getRawParameterValue ("flashes")->load();
    look.poles = (int) proc.apvts.getRawParameterValue ("poleLights")->load();
    look.carRoute = (int) proc.apvts.getRawParameterValue ("carRoute")->load();
    look.timeOfDay = (int) proc.apvts.getRawParameterValue ("timeOfDay")->load();
    look.carSpeed = (int) proc.apvts.getRawParameterValue ("carSpeed")->load();
    look.streetLights = (int) proc.apvts.getRawParameterValue ("streetLights")->load();
    look.buildingLights = (int) proc.apvts.getRawParameterValue ("buildingLights")->load();
    look.atPreset = false;
    for (float pd : presetDistances)
        if (std::abs (look.distance - pd) < 0.01f && std::abs (look.side) < 0.01f)
            look.atPreset = true;
    scene.setLook (look);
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
}

void VenueSimEditor::paintPanel (juce::Graphics& g)
{
    g.fillAll (panel);
    const auto accent = juce::Colour (venues[juce::jmax (0, shownVenue)].accent);
    g.setColour (accent);
    g.fillRect (0, sceneH, baseW, 2);

    g.setColour (textDim);
    g.setFont (font (11.0f, true));
    g.drawText ("VENUE", 22, sceneH + 12, 200, 14, juce::Justification::left);
    g.drawText ("CHECK ON", 630, sceneH + 12, 200, 14, juce::Justification::left);
    g.drawText ("LISTEN", 846, sceneH + 88, 200, 14, juce::Justification::left);
    if (! checkModeShown)
    {
        g.drawText ("WHERE YOU'RE STANDING", 22, sceneH + 88, 300, 14, juce::Justification::left);
        g.drawText ("LIGHT COLOUR", 22, sceneH + 152, 200, 14, juce::Justification::left);
        g.drawText ("SHOW", 22, sceneH + 208, 100, 14, juce::Justification::left);
        g.drawText ("STROBE", 170, sceneH + 208, 100, 14, juce::Justification::left);
        g.drawText ("DARKNESS", 318, sceneH + 208, 100, 14, juce::Justification::left);
        g.drawText ("MIXER", 22, sceneH + 264, 200, 14, juce::Justification::left);
        g.drawText ("MUSIC", 22, sceneH + 286, 60, 14, juce::Justification::left);
        g.drawText ("CROWD", 22, sceneH + 318, 60, 14, juce::Justification::left);
        g.drawText ("PHONES", 486, sceneH + 208, 100, 14, juce::Justification::left);
        g.drawText ("FLASHES", 596, sceneH + 208, 100, 14, juce::Justification::left);
        if (polesShown)
            g.drawText ("PILLAR LIGHTS", 706, sceneH + 208, 120, 14, juce::Justification::left);
        g.drawText ("ANIMATION", 486, sceneH + 264, 120, 14, juce::Justification::left);
        g.drawText ("SIZE", 646, sceneH + 264, 80, 14, juce::Justification::left);

        g.setFont (font (10.5f));
        g.setColour (textDim.withAlpha (0.6f));
        g.drawText ("or click / drag in the crowd to stand anywhere", 180, sceneH + 88, 280, 14, juce::Justification::left);
    }
    else
    {
        g.setFont (font (12.0f));
        g.setColour (textDim.withAlpha (0.8f));
        g.drawText ("Checking how your track translates off the big rig. Flick VENUE / STUDIO to compare.",
                    22, sceneH + 100, 440, 16, juce::Justification::left);
        g.setColour (textDim);
        g.setFont (font (11.0f, true));
        g.drawText ("ANIMATION", 486, sceneH + 264, 120, 14, juce::Justification::left);
        g.drawText ("SIZE", 646, sceneH + 264, 80, 14, juce::Justification::left);
        if (carShown)
        {
            g.drawText ("CAR ROUTE", 22, sceneH + 152, 120, 14, juce::Justification::left);
            g.drawText ("SPEED", 170, sceneH + 152, 120, 14, juce::Justification::left);
            g.drawText ("STREET LIGHTS", 22, sceneH + 208, 140, 14, juce::Justification::left);
            g.drawText ("BUILDING LIGHTS", 170, sceneH + 208, 140, 14, juce::Justification::left);
            g.drawText ("LIGHT COLOUR (for Colour modes)", 22, sceneH + 264, 260, 14, juce::Justification::left);
        }
    }

    g.setFont (font (11.5f));
    g.setColour (textDim.withAlpha (0.7f));
    g.drawText ("Put it last on the master. Flick VENUE / STUDIO to compare. Switch it off before you export. Hover for help.",
                22, baseH - 24, 700, 16, juce::Justification::left);
}

void VenueSimEditor::resized()
{
    // scale the whole design-size panel to fit the window
    const float sc = (float) getWidth() / (float) baseW;
    content.setTransform (juce::AffineTransform::scale (sc));
    if (constructed)
        proc.apvts.state.setProperty ("uiScale", sc, nullptr);
    const float scales[] = { 0.75f, 1.0f, 1.25f, 1.5f };
    int nearest = -1;
    for (int i = 0; i < 4; ++i)
        if (std::abs (scales[i] - sc) < 0.02f) nearest = i;
    if (nearest >= 0) sizeBox.setSelectedItemIndex (nearest, juce::dontSendNotification);
    else sizeBox.setText (juce::String (juce::roundToInt (sc * 100.0f)) + "%", juce::dontSendNotification);
}

void VenueSimEditor::layoutContent()
{
    scene.setBounds (0, 0, VenueScene::sceneWidth, sceneH);

    const int m = 22;
    const int vy = sceneH + 30;
    for (int slot = 0; slot < numVenues; ++slot)
    {
        auto* b = venueButtons[venueButtonOrder[slot]];
        if (slot < numRealVenues)
            b->setBounds (m + slot * 98, vy, 92, 40);
        else
            b->setBounds (630 + (slot - numRealVenues) * 132, vy, 124, 40);
    }

    for (int i = 0; i < numPositions; ++i)
        positionButtons[i]->setBounds (m + i * 150, sceneH + 106, 142, 34);

    swatches.setBounds (m, sceneH + 170, numLightColours * (ColourSwatches::dot + ColourSwatches::gap), ColourSwatches::dot);
    showBox.setBounds (m, sceneH + 226, 140, 26);
    strobeBox.setBounds (170, sceneH + 226, 140, 26);
    darkness.setBounds (314, sceneH + 226, 140, 26);

    darknessValue.setBounds (394, sceneH + 206, 60, 16);
    musicFader.setBounds (70, sceneH + 280, 190, 26);
    musicValue.setBounds (262, sceneH + 284, 52, 16);
    soloCrowd.setBounds (322, sceneH + 280, 148, 28);
    crowdFader.setBounds (70, sceneH + 312, 190, 26);
    crowdValue.setBounds (262, sceneH + 316, 52, 16);
    loadCrowd.setBounds (322, sceneH + 312, 84, 28);
    builtInCrowd.setBounds (410, sceneH + 312, 60, 28);
    crowdFileLabel.setBounds (m, sceneH + 340, 450, 18);
    loadCrowd.setButtonText ("LOAD...");

    animBox.setBounds (486, sceneH + 282, 150, 26);
    cpuLabel.setBounds (760, baseH - 28, 258, 20);
    sizeBox.setBounds (646, sceneH + 282, 90, 26);
    supportButton.setBounds (746, sceneH + 282, 80, 26);
    supportButton.setButtonText ("SUPPORT");
    routeBox.setBounds (m, sceneH + 170, 140, 26);
    speedBox.setBounds (170, sceneH + 170, 140, 26);
    streetBox.setBounds (m, sceneH + 226, 140, 26);
    buildingBox.setBounds (170, sceneH + 226, 140, 26);

    phones.setBounds (482, sceneH + 226, 104, 26);
    flashes.setBounds (592, sceneH + 226, 104, 26);
    poleBox.setBounds (706, sceneH + 226, 120, 26);

    const int kx = 486, kw = 68;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int x = kx + (int) i * kw;
        knobs[i].label.setBounds (x - 4, sceneH + 88, kw + 8, 14);
        knobs[i].slider.setBounds (x, sceneH + 104, kw, 96);
    }

    venueListen.setBounds (846, sceneH + 106, 84, 34);
    studioListen.setBounds (934, sceneH + 106, 84, 34);
    levelMatch.setBounds (846, sceneH + 146, 172, 26);
    meter.setBounds (846, sceneH + 180, 172, 112);
}
