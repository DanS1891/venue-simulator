#include "VenueScene.h"
#include <BinaryData.h>

namespace
{
    constexpr float W = (float) VenueScene::sceneWidth;
    constexpr float H = (float) VenueScene::sceneHeight;
    constexpr float pi = juce::MathConstants<float>::pi;

    juce::Font font (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
    }

    float frac (double x) { return (float) (x - std::floor (x)); }
}

VenueScene::VenueScene()
{
    setOpaque (true);
    setInterceptsMouseClicks (false, false);
}

// Where things are in each picture. Must match Tools/draw_venues.py.
VenueScene::Layout VenueScene::makeLayout (int v)
{
    Layout l;
    const float vx = W * 0.5f;
    switch (v)
    {
        case 0: // warehouse
            l.stage = { vx, 160.0f }; l.glowRadius = 320.0f;
            l.screens = { { 400.0f, 108.0f, 240.0f, 88.0f } };
            l.beamOrigins = { { vx, 152.0f } }; l.beamsPerOrigin = 16; l.beamSpread = 2.7f; l.beamLength = 760.0f;
            l.crowdTop = 214.0f; l.hazeY = 120.0f;
            break;
        case 1: // industrial hall
            l.stage = { vx, 220.0f }; l.glowRadius = 260.0f;
            l.beamOrigins = { { 470.0f, 230.0f }, { 570.0f, 230.0f } }; l.beamsPerOrigin = 6; l.beamSpread = 2.4f; l.beamLength = 420.0f;
            l.strobeX = { 230.0f, 430.0f, 610.0f, 810.0f };
            l.crowdTop = 256.0f; l.hazeY = 150.0f;
            break;
        case 2: // basement
            l.stage = { vx, 212.0f }; l.glowRadius = 280.0f;
            l.screens = { { 440.0f, 207.0f, 160.0f, 3.0f } };
            l.beamOrigins = { { 480.0f, 212.0f }, { 560.0f, 212.0f } }; l.beamsPerOrigin = 5; l.beamSpread = 2.8f; l.beamLength = 260.0f;
            l.crowdTop = 236.0f; l.crowdScale = 1.15f; l.hazeY = 150.0f;
            break;
        case 3: // festival
            l.stage = { vx, 180.0f }; l.glowRadius = 360.0f;
            l.screens = { { 300.0f, 140.0f, 440.0f, 76.0f }, { 140.0f, 134.0f, 100.0f, 60.0f }, { 800.0f, 134.0f, 100.0f, 60.0f } };
            l.beamOrigins = { { 320.0f, 140.0f }, { 520.0f, 140.0f }, { 720.0f, 140.0f } };
            l.beamsPerOrigin = 5; l.beamSpread = 1.1f; l.beamLength = 520.0f;
            l.crowdTop = 254.0f; l.crowdScale = 0.9f; l.hazeY = 160.0f;
            break;
        case 4: // phone
            l.stage = { vx, 220.0f }; l.glowRadius = 260.0f; l.hasCrowd = false;
            l.screens = { { 448.0f, 62.0f, 144.0f, 290.0f } };
            break;
        case 5: // car
            l.stage = { vx + 145.0f, 330.0f }; l.glowRadius = 220.0f; l.hasCrowd = false;
            l.screens = { { vx + 66.0f, 306.0f, 158.0f, 48.0f } };
            break;
        default: // laptop
            l.stage = { vx, 185.0f }; l.glowRadius = 320.0f; l.hasCrowd = false;
            l.screens = { { vx - 215.0f, 72.0f, 430.0f, 226.0f } };
            break;
    }
    return l;
}

void VenueScene::setVenue (int v)
{
    if (v == venue)
        return;
    venue = v;
    layout = makeLayout (v);

    int size = 0;
    auto resName = juce::String (venues[v].id) + "_png";
    if (auto* data = BinaryData::getNamedResource (resName.toRawUTF8(), size))
        background = juce::ImageCache::getFromMemory (data, size);

    builtDensity = -1.0f;
    buildCrowd();
    repaint();
}

void VenueScene::setState (int pos, float crowdDensity, juce::Colour lightColour, bool strobe, bool studio)
{
    position = pos;
    density = crowdDensity;
    light = lightColour;
    strobeOn = strobe;
    studioMode = studio;
    if (std::abs (density - builtDensity) > 0.04f)
        buildCrowd();
}

void VenueScene::setTempo (double b, double tempo, bool isPlaying, float e, float audioLevel)
{
    beat = b;
    bpm = tempo;
    playing = isPlaying;
    energy = e;
    level = audioLevel;
}

void VenueScene::buildCrowd()
{
    people.clear();
    builtDensity = density;
    if (venue < 0 || ! layout.hasCrowd)
        return;

    juce::Random rnd (venue * 7919 + 17);
    const int rows = 7 + juce::roundToInt (density * 7.0f);
    const float keep = 0.3f + 0.7f * density;

    for (int r = 0; r < rows; ++r)
    {
        const float t = (float) r / (float) juce::jmax (1, rows - 1);
        const float y = layout.crowdTop + t * (H - layout.crowdTop) * 1.05f;
        const float size = (6.0f + t * 26.0f) * layout.crowdScale;
        float x = -size + rnd.nextFloat() * size;
        while (x < W + size)
        {
            if (rnd.nextFloat() < keep)
            {
                Person p;
                p.x = x;
                p.y = y + (rnd.nextFloat() - 0.5f) * size * 0.6f;
                p.size = size * (0.85f + 0.3f * rnd.nextFloat());
                p.offset = rnd.nextFloat() * 0.12f;
                p.bounce = 0.5f + 0.5f * rnd.nextFloat();
                p.shade = t;
                const float a = rnd.nextFloat();
                p.arms = a < 0.62f ? 0 : (a < 0.78f ? 1 : (a < 0.94f ? 2 : 3));
                people.push_back (p);
            }
            x += size * (1.25f + 0.6f * rnd.nextFloat()) * (1.35f - 0.35f * density);
        }
    }
}

void VenueScene::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    if (venue < 0)
        return;

    const float f = frac (beat);
    const float beatEnv = std::exp (-f * 5.0f) * energy;                       // flash on every beat
    const float pulse = 0.5f + 0.5f * std::sin (2.0f * pi * (float) beat / 8.0f); // slow 2-bar sweep

    if (background.isValid())
        g.drawImage (background, getLocalBounds().toFloat(), juce::RectanglePlacement::fillDestination);

    // the stage wash
    {
        const auto c = layout.stage;
        juce::ColourGradient wash (light.withAlpha (juce::jlimit (0.0f, 1.0f, 0.16f + 0.4f * beatEnv)), c.x, c.y,
                                   light.withAlpha (0.0f), c.x + layout.glowRadius, c.y, true);
        g.setGradientFill (wash);
        g.fillEllipse (c.x - layout.glowRadius, c.y - layout.glowRadius, layout.glowRadius * 2.0f, layout.glowRadius * 2.0f);
    }

    drawScreens (g, beatEnv);
    if (venues[venue].checkMode)
        drawCheckModeExtras (g, beatEnv);
    else
        drawLights (g, beatEnv, pulse);

    if (layout.hasCrowd)
        drawCrowd (g, beatEnv);

    // strobe: a white hit on every beat
    if (strobeOn && ! venues[venue].checkMode && energy > 0.5f)
    {
        g.setColour (juce::Colours::white.withAlpha (0.38f * std::exp (-f * 16.0f) * energy));
        g.fillRect (getLocalBounds());
    }

    if (studioMode)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRect (getLocalBounds());
    }

    drawOverlay (g);
}

void VenueScene::drawScreens (juce::Graphics& g, float beatEnv)
{
    const float scroll = frac (beat / 2.0);
    for (auto r : layout.screens)
    {
        if (r.getHeight() < 6.0f) // a light strip (basement booth)
        {
            g.setColour (light.withAlpha (0.6f + 0.4f * beatEnv));
            g.fillRect (r);
            continue;
        }

        g.setColour (light.withMultipliedBrightness (0.35f + 0.6f * beatEnv).withAlpha (0.9f));
        g.fillRect (r);

        // moving bars on the screen
        g.saveState();
        g.reduceClipRegion (r.toNearestInt());
        const float bw = r.getWidth() / 8.0f;
        for (int i = -1; i < 9; ++i)
        {
            const float x = r.getX() + ((float) i + scroll) * bw;
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.fillRect (x, r.getY(), bw * 0.45f, r.getHeight());
        }
        g.restoreState();

        // glow around the screen
        g.setColour (light.withAlpha (0.12f + 0.2f * beatEnv));
        g.drawRect (r.expanded (2.0f), 2.0f);
    }
}

void VenueScene::drawLights (juce::Graphics& g, float beatEnv, float pulse)
{
    // beams (lasers / moving heads), sweeping over two bars
    const int n = layout.beamsPerOrigin;
    for (size_t o = 0; o < layout.beamOrigins.size(); ++o)
    {
        const auto origin = layout.beamOrigins[o];
        for (int i = 0; i < n; ++i)
        {
            const float spreadPos = n > 1 ? (float) i / (float) (n - 1) - 0.5f : 0.0f;
            const float sweep = 0.22f * std::sin (2.0f * pi * (float) beat / 8.0f + (float) i * 0.45f + (float) o * 1.3f);
            const float angle = layout.beamCentre + spreadPos * layout.beamSpread + sweep;
            const juce::Point<float> tip (origin.x + std::cos (angle) * layout.beamLength,
                                          origin.y + std::sin (angle) * layout.beamLength);
            const juce::Point<float> end = tip;

            const auto perp = juce::Point<float> (-(end.y - origin.y), end.x - origin.x) / end.getDistanceFrom (origin);
            const float wTip = venue == 3 ? 16.0f : 5.0f;
            juce::Path beam;
            beam.startNewSubPath (origin + perp * 0.8f);
            beam.lineTo (end + perp * wTip);
            beam.lineTo (end - perp * wTip);
            beam.lineTo (origin - perp * 0.8f);
            beam.closeSubPath();

            const auto c = (i % 4 == 3) ? light.interpolatedWith (juce::Colours::white, 0.6f) : light;
            const float a = (0.12f + 0.3f * beatEnv + 0.08f * pulse) * (venue == 3 ? 0.8f : 1.0f);
            g.setGradientFill (juce::ColourGradient (c.withAlpha (juce::jlimit (0.0f, 1.0f, a)), origin.x, origin.y,
                                                     c.withAlpha (0.0f), end.x, end.y, false));
            g.fillPath (beam);
        }
    }

    // overhead strobes / spots in the hall: cones that hit on the beat, alternating
    const int beatIndex = (int) std::floor (beat);
    for (size_t i = 0; i < layout.strobeX.size(); ++i)
    {
        const float x = layout.strobeX[i];
        const float hit = ((beatIndex + (int) i) % 2 == 0) ? beatEnv : beatEnv * 0.25f;
        juce::Path cone;
        cone.startNewSubPath (x - 7.0f, 6.0f);
        cone.lineTo (x + 7.0f, 6.0f);
        cone.lineTo (x + 130.0f, H);
        cone.lineTo (x - 130.0f, H);
        cone.closeSubPath();
        const auto c = light.interpolatedWith (juce::Colours::white, 0.55f);
        g.setGradientFill (juce::ColourGradient (c.withAlpha (0.08f + 0.4f * hit), x, 0.0f, c.withAlpha (0.0f), x, H, false));
        g.fillPath (cone);
        g.setColour (juce::Colours::white.withAlpha (0.3f + 0.7f * hit));
        g.fillEllipse (x - 6.0f, 1.0f, 12.0f, 8.0f);
    }

    // haze catching the light
    const float hy = layout.hazeY;
    {
        juce::ColourGradient haze (light.withAlpha (0.0f), 0.0f, hy - 80.0f, light.withAlpha (0.0f), 0.0f, hy + 120.0f, false);
        haze.addColour (0.5, light.withAlpha (0.06f + 0.1f * beatEnv));
        g.setGradientFill (haze);
        g.fillRect (0.0f, hy - 80.0f, W, 200.0f);
    }
}

void VenueScene::drawCrowd (juce::Graphics& g, float beatEnv)
{
    const auto lit = light.withMultipliedBrightness (0.5f);
    for (const auto& p : people)
    {
        const float f = frac (beat + p.offset);
        const float jump = std::sin (pi * f) * p.bounce * energy;          // down on the kick, up between
        const float headR = p.size * 0.48f;
        const float hy = p.y - jump * p.size * 0.35f;

        // nearer the stage (higher up the picture) = more lit by the stage
        const float shade = 1.0f - p.shade;
        const auto body = juce::Colours::black.interpolatedWith (lit, 0.12f * shade + 0.1f * beatEnv * shade);

        g.setColour (body);
        if (p.arms != 0)
        {
            // pumping fists on the beat
            const float pump = (1.0f - f) * (1.0f - f) * energy;
            const float armW = p.size * 0.26f;
            auto drawArm = [&] (float side)
            {
                const float sx = p.x + side * p.size * 0.6f;
                const float sy = hy + headR * 2.2f;
                const float tx = p.x + side * p.size * 0.75f;
                const float ty = hy - p.size * (0.9f + 0.6f * pump);
                g.drawLine (sx, sy, tx, ty, armW);
                g.fillEllipse (tx - armW * 0.7f, ty - armW * 0.7f, armW * 1.4f, armW * 1.4f);
            };
            if (p.arms & 1) drawArm (-1.0f);
            if (p.arms & 2) drawArm (1.0f);
        }

        // head, shoulders, body
        g.fillEllipse (p.x - headR, hy - headR, headR * 2.0f, headR * 2.0f);
        const float shoulderY = hy + headR * 1.6f;
        g.fillRoundedRectangle (p.x - p.size, shoulderY, p.size * 2.0f, H - shoulderY + 10.0f, p.size * 0.6f);

        // rim light on the head from the stage
        if (shade > 0.3f)
        {
            g.setColour (light.withAlpha (0.10f * shade + 0.16f * beatEnv * shade));
            g.drawEllipse (p.x - headR, hy - headR, headR * 2.0f, headR * 2.0f, juce::jmax (0.8f, headR * 0.15f));
        }
    }
}

void VenueScene::drawCheckModeExtras (juce::Graphics& g, float beatEnv)
{
    if (layout.screens.empty())
        return;
    const auto r = layout.screens.front();

    // a little level visualiser on the screen, bouncing with the beat
    const int bars = venue == 5 ? 12 : 16;
    const float bw = r.getWidth() / (float) bars;
    const float base = r.getBottom() - (venue == 4 ? 30.0f : 6.0f);
    const float maxH = (venue == 4 ? 140.0f : r.getHeight() * 0.7f);
    for (int i = 0; i < bars; ++i)
    {
        const float wobble = 0.5f + 0.5f * std::sin ((float) beat * 2.0f * pi * 0.5f + (float) i * 0.9f);
        const float h = maxH * juce::jlimit (0.05f, 1.0f, (0.2f + 0.8f * level) * (0.35f + 0.65f * wobble) * (0.5f + 0.5f * beatEnv + 0.3f));
        g.setColour (juce::Colours::white.withAlpha (0.75f));
        g.fillRect (r.getX() + i * bw + bw * 0.2f, base - h, bw * 0.6f, h);
    }
}

void VenueScene::drawOverlay (juce::Graphics& g)
{
    const auto& v = venues[venue];
    const auto accent = light;
    const int w = getWidth();
    const int h = getHeight();

    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.65f), 0.0f, 0.0f,
                                             juce::Colours::transparentBlack, 0.0f, 70.0f, false));
    g.fillRect (0, 0, w, 70);
    g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, 0.0f, (float) h - 150.0f,
                                             juce::Colours::black.withAlpha (0.9f), 0.0f, (float) h, false));
    g.fillRect (0, h - 150, w, 150);

    g.setColour (juce::Colours::white.withAlpha (0.9f));
    g.setFont (font (14.0f, true));
    g.drawText ("VENUE SIMULATOR", 22, 16, 300, 20, juce::Justification::left);
    g.setColour (accent);
    g.fillRect (22, 38, 34, 3);

    // tempo readout
    {
        const auto txt = juce::String (juce::roundToInt (bpm)) + " BPM";
        g.setColour (juce::Colours::white);
        g.setFont (font (16.0f, true));
        g.drawText (txt, w - 222, 14, 200, 20, juce::Justification::right);
        g.setFont (font (11.0f, true));
        g.setColour (playing ? juce::Colour (0xff4cff8a) : juce::Colours::white.withAlpha (0.5f));
        g.drawText (playing ? "SYNCED TO ABLETON" : "STOPPED - PRESS PLAY", w - 222, 34, 200, 14, juce::Justification::right);
        // beat dots
        const int beatInBar = ((int) std::floor (beat) % 4 + 4) % 4;
        for (int i = 0; i < 4; ++i)
        {
            g.setColour (i == beatInBar && playing ? accent : juce::Colours::white.withAlpha (0.25f));
            g.fillEllipse ((float) (w - 22 - (4 - i) * 14), 52.0f, 8.0f, 8.0f);
        }
    }

    g.setColour (juce::Colours::white);
    g.setFont (font (38.0f, true));
    g.drawText (v.name, 22, h - 94, 640, 44, juce::Justification::left);
    g.setColour (juce::Colours::white.withAlpha (0.7f));
    g.setFont (font (14.0f));
    g.drawText (v.blurb, 24, h - 46, 700, 20, juce::Justification::left);

    if (studioMode)
    {
        auto badge = juce::Rectangle<float> ((float) w / 2.0f - 150.0f, 20.0f, 300.0f, 34.0f);
        g.setColour (juce::Colours::white);
        g.fillRoundedRectangle (badge, 6.0f);
        g.setColour (juce::Colours::black);
        g.setFont (font (14.0f, true));
        g.drawText ("LISTENING TO: YOUR STUDIO MIX", badge, juce::Justification::centred);
    }

    // "You are here" marker
    if (! v.checkMode)
    {
        const float markerY[] = { 232.0f, 292.0f, 360.0f };
        const float mx = (float) w - 190.0f;
        const float my = markerY[juce::jlimit (0, 2, position)];
        const float glowAmt = 0.5f + 0.5f * std::sin ((float) beat * 2.0f * pi);

        g.setColour (accent.withAlpha (0.25f + 0.25f * glowAmt));
        g.fillEllipse (mx - 22.0f - 6.0f * glowAmt, my - 22.0f - 6.0f * glowAmt, 44.0f + 12.0f * glowAmt, 44.0f + 12.0f * glowAmt);
        g.setColour (juce::Colours::white);
        g.drawEllipse (mx - 13.0f, my - 13.0f, 26.0f, 26.0f, 2.0f);
        g.setColour (accent);
        g.fillEllipse (mx - 7.0f, my - 7.0f, 14.0f, 14.0f);

        g.setFont (font (12.0f, true));
        g.setColour (juce::Colours::white);
        g.drawText ("YOU ARE HERE", (int) mx + 22, (int) my - 16, 160, 16, juce::Justification::left);
        g.setColour (juce::Colours::white.withAlpha (0.75f));
        g.drawText (positionNames[juce::jlimit (0, 2, position)], (int) mx + 22, (int) my, 160, 16, juce::Justification::left);
    }
}
