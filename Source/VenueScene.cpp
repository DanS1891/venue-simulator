#include "VenueScene.h"
#include <BinaryData.h>
#include <cstring>
#include <algorithm>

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
    int beatInBar (double beat) { return ((int) std::floor (beat) % 4 + 4) % 4; }

    void beamPath (juce::Graphics& g, juce::Point<float> from, juce::Point<float> to,
                   float wFrom, float wTo, juce::Colour c, float alpha)
    {
        const float len = to.getDistanceFrom (from);
        if (len < 1.0f)
            return;
        const auto perp = juce::Point<float> (-(to.y - from.y), to.x - from.x) / len;
        juce::Path p;
        p.startNewSubPath (from + perp * wFrom);
        p.lineTo (to + perp * wTo);
        p.lineTo (to - perp * wTo);
        p.lineTo (from - perp * wFrom);
        p.closeSubPath();
        g.setGradientFill (juce::ColourGradient (c.withAlpha (juce::jlimit (0.0f, 1.0f, alpha)), from.x, from.y,
                                                 c.withAlpha (0.0f), to.x, to.y, false));
        g.fillPath (p);
    }
}

VenueScene::VenueScene()
{
    setOpaque (true);
}

bool VenueScene::is (const char* id) const
{
    return venue >= 0 && std::strcmp (venues[venue].id, id) == 0;
}

// Where things are in each picture. Must match Tools/draw_venues.py.
VenueScene::Layout VenueScene::makeLayout (int v)
{
    Layout l;
    const float vx = W * 0.5f;
    const juce::String id (venues[v].id);

    if (id == "warehouse")
    {
        l.stage = { vx, 160.0f }; l.glowRadius = 320.0f;
        l.screens = { { 400.0f, 108.0f, 240.0f, 88.0f } };
        l.beamOrigins = { { vx, 152.0f } }; l.beamsPerOrigin = 16; l.beamSpread = 2.7f; l.beamLength = 760.0f;
        l.trussY = 40.0f; l.crowdTop = 214.0f; l.hazeY = 120.0f;
        l.dj = { vx, 196.0f }; l.djScale = 1.3f;
        // pillars, same formula as Tools/draw_venues.py (warehouse); the near three are on screen
        int row = 0;
        for (int i = 6; i >= 4; --i, ++row)
        {
            const float t = std::pow ((float) i / 7.0f, 1.6f);
            const float off = 190.0f + (1.0f - t) * W * 0.55f;
            const float w = 6.0f + (1.0f - t) * 38.0f;
            const float top = juce::jmax (16.0f, 168.0f - 76.0f - (1.0f - t) * 168.0f + 14.0f);
            for (float side : { -1.0f, 1.0f })
                l.poles.push_back ({ { vx + side * (off - w * 0.5f - 6.0f), top },
                                     { vx - side * off * 0.15f, 330.0f + (1.0f - t) * 60.0f }, 1.0f - t, 2 - row });
        }
        l.poleRows = 3;
    }
    else if (id == "hall")
    {
        l.stage = { vx, 220.0f }; l.glowRadius = 260.0f;
        l.beamOrigins = { { 470.0f, 230.0f }, { 570.0f, 230.0f } }; l.beamsPerOrigin = 6; l.beamSpread = 2.4f; l.beamLength = 420.0f;
        l.strobeX = { 230.0f, 430.0f, 610.0f, 810.0f };
        l.trussY = 6.0f; l.crowdTop = 256.0f; l.hazeY = 150.0f;
        l.dj = { vx, 228.0f }; l.djScale = 1.1f;
    }
    else if (id == "basement")
    {
        l.stage = { vx, 212.0f }; l.glowRadius = 280.0f;
        l.screens = { { 440.0f, 207.0f, 160.0f, 3.0f } };
        l.beamOrigins = { { 480.0f, 212.0f }, { 560.0f, 212.0f } }; l.beamsPerOrigin = 5; l.beamSpread = 2.8f; l.beamLength = 260.0f;
        l.trussY = 118.0f; l.crowdTop = 236.0f; l.crowdScale = 1.15f; l.hazeY = 150.0f;
        l.dj = { vx, 207.0f }; l.djScale = 1.35f;
    }
    else if (id == "festival")
    {
        l.stage = { vx, 180.0f }; l.glowRadius = 360.0f;
        l.screens = { { 300.0f, 140.0f, 440.0f, 76.0f }, { 140.0f, 134.0f, 100.0f, 60.0f }, { 800.0f, 134.0f, 100.0f, 60.0f } };
        l.beamOrigins = { { 320.0f, 140.0f }, { 520.0f, 140.0f }, { 720.0f, 140.0f } };
        l.beamsPerOrigin = 5; l.beamSpread = 1.1f; l.beamLength = 520.0f;
        l.trussY = 100.0f; l.crowdTop = 254.0f; l.crowdScale = 0.9f; l.hazeY = 160.0f;
        l.dj = { vx, 216.0f }; l.djScale = 1.5f;
    }
    else if (id == "bunker")
    {
        l.stage = { vx, 212.0f }; l.glowRadius = 240.0f;
        l.screens = { { 450.0f, 206.0f, 140.0f, 3.0f } };
        l.beamOrigins = { { vx, 208.0f } }; l.beamsPerOrigin = 7; l.beamSpread = 2.6f; l.beamLength = 300.0f;
        l.strobeX = { 300.0f, 740.0f };
        l.trussY = 70.0f; l.crowdTop = 236.0f; l.crowdScale = 1.1f; l.hazeY = 170.0f;
        l.dj = { vx, 206.0f }; l.djScale = 1.3f;
    }
    else if (id == "depot")
    {
        l.stage = { vx, 205.0f }; l.glowRadius = 380.0f;
        l.screens = { { 490.0f, 206.0f, 60.0f, 28.0f } };
        l.beamOrigins = { { 450.0f, 160.0f }, { 520.0f, 160.0f }, { 590.0f, 160.0f } };
        l.beamsPerOrigin = 5; l.beamSpread = 1.9f; l.beamLength = 300.0f;
        l.trussY = 30.0f; l.crowdTop = 250.0f; l.hazeY = 200.0f;
        l.dj = { vx, 236.0f }; l.djScale = 0.9f;
        // pillars, same formula as depot_pillars() in Tools/draw_venues.py
        for (int k = 0; k < 5; ++k)
        {
            const float u = std::pow (1.0f - (float) k / 5.0f, 1.6f);
            const float off = 95.0f + u * 390.0f;
            const float w = 10.0f + u * 46.0f;
            const float top = 172.0f - u * 150.0f;
            for (float side : { -1.0f, 1.0f })
                l.poles.push_back ({ { vx + side * (off - w * 0.5f - 4.0f - u * 6.0f), top + 6.0f + u * 9.0f },
                                     { vx - side * off * 0.12f, 300.0f + u * 110.0f }, u, k });
        }
        l.poleRows = 5;
    }
    else if (id == "phone")
    {
        l.stage = { vx, 220.0f }; l.glowRadius = 260.0f; l.hasCrowd = false;
        l.screens = { { 448.0f, 62.0f, 144.0f, 290.0f } };
    }
    else if (id == "car")
    {
        l.stage = { vx + 145.0f, 330.0f }; l.glowRadius = 220.0f; l.hasCrowd = false;
        l.screens = { { vx + 66.0f, 306.0f, 158.0f, 48.0f } };
    }
    else // laptop
    {
        l.stage = { vx, 185.0f }; l.glowRadius = 320.0f; l.hasCrowd = false;
        l.screens = { { vx - 215.0f, 72.0f, 430.0f, 226.0f } };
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
    resetWalkers();
    repaint();
}

void VenueScene::resetWalkers()
{
    walkers.clear();
    if (! layout.hasCrowd)
        return;
    juce::Random rnd (venue * 31 + 5);
    for (int i = 0; i < 7; ++i)
    {
        Walker w;
        w.x = rnd.nextFloat() * W;
        w.t = 0.15f + 0.8f * rnd.nextFloat();
        w.phase = rnd.nextFloat() * 6.28f;
        if (i < 4)      // walking across
        {
            w.vx = (rnd.nextBool() ? 1.0f : -1.0f) * (14.0f + 18.0f * rnd.nextFloat());
            w.vt = 0.0f;
        }
        else            // pushing to the front, or heading back to the bar
        {
            w.vx = (rnd.nextFloat() - 0.5f) * 6.0f;
            w.vt = (rnd.nextBool() ? 1.0f : -1.0f) * (0.025f + 0.03f * rnd.nextFloat());
        }
        walkers.push_back (w);
    }
}

void VenueScene::advance (float seconds)
{
    clock += seconds;
    for (auto& w : walkers)
    {
        w.x += w.vx * seconds * (0.35f + w.t);          // nearer = moves faster on screen
        w.t += w.vt * seconds;
        if (w.x < -40.0f) w.x = W + 40.0f;
        if (w.x > W + 40.0f) w.x = -40.0f;
        if (w.t < 0.05f || w.t > 0.98f)
        {
            w.vt = -w.vt;
            w.t = juce::jlimit (0.05f, 0.98f, w.t);
        }
    }
}

void VenueScene::setLook (const Look& l)
{
    const auto keepDistance = look.distance, keepSide = look.side;
    look = l;
    if (dragging)
    {
        // while dragging, the marker follows the mouse, not the parameters
        look.distance = keepDistance;
        look.side = keepSide;
    }
    if (std::abs (look.density - builtDensity) > 0.04f)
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
    builtDensity = look.density;
    if (venue < 0 || ! layout.hasCrowd)
        return;

    juce::Random rnd (venue * 7919 + 17);
    const float density = look.density;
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
                p.phoneRank = rnd.nextFloat();
                p.id = (int) people.size();
                people.push_back (p);
            }
            x += size * (1.25f + 0.6f * rnd.nextFloat()) * (1.35f - 0.35f * density);
        }
    }
}

//==============================================================================
void VenueScene::paint (juce::Graphics& g)
{
    const auto paintStart = juce::Time::getHighResolutionTicks();
    paintScene (g);
    const float ms = (float) (juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - paintStart) * 1000.0);
    paintMs += (ms - paintMs) * 0.1f;
}

void VenueScene::paintScene (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    if (venue < 0)
        return;

    const bool check = venues[venue].checkMode;
    const float f = frac (beat);
    const float beatEnv = std::exp (-f * 5.0f) * energy;
    const float pulse = 0.5f + 0.5f * std::sin (2.0f * pi * (float) beat / 8.0f);
    const int show = check ? 0 : juce::jlimit (0, numLightShows - 1, look.show);
    const float dark = check ? 0.0f : look.darkness;

    if (is ("car"))
        drawCarDrive (g, beatEnv);
    else if (background.isValid())
        g.drawImage (background, getLocalBounds().toFloat(), juce::RectanglePlacement::fillDestination);

    // daylight / sunset over the open-air festival
    crowdBase = juce::Colours::black;
    if (is ("festival") && look.timeOfDay < 2)
    {
        const bool day = look.timeOfDay == 0;
        juce::ColourGradient sky (day ? juce::Colour (0xff5f9ad6) : juce::Colour (0xff3a2558), 0.0f, 0.0f,
                                  day ? juce::Colour (0xffcfe3f2) : juce::Colour (0xffff9a5a), 0.0f, 254.0f, false);
        if (! day) sky.addColour (0.55, juce::Colour (0xffc5506a));
        g.setGradientFill (sky);
        g.saveState();
        g.excludeClipRegion ({ 226, 96, 588, 164 });     // keep the stage structure
        g.setOpacity (day ? 0.82f : 0.7f);
        g.fillRect (0.0f, 0.0f, W, 254.0f);
        g.restoreState();
        if (day)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffff8e0), 170.0f, 60.0f, juce::Colour (0x00fff8e0), 230.0f, 60.0f, true));
            g.fillEllipse (110.0f, 0.0f, 120.0f, 120.0f);
            g.setColour (juce::Colour (0xff7d8a72).withAlpha (0.55f));      // the field
            g.fillRect (0.0f, 254.0f, W, H - 254.0f);
        }
        else
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffc070), 820.0f, 240.0f, juce::Colour (0x00ff9050), 900.0f, 240.0f, true));
            g.fillEllipse (740.0f, 160.0f, 160.0f, 160.0f);
        }
        crowdBase = day ? juce::Colour (0xff2c2a2e) : juce::Colour (0xff1a1216);
    }

    // house lights down
    if (dark > 0.0f)
    {
        g.setColour (juce::Colours::black.withAlpha (juce::jlimit (0.0f, 1.0f, std::pow (dark, 0.8f))));
        g.fillRect (getLocalBounds());
    }

    // stage wash
    const float washScale[] = { 1.0f, 0.7f, 0.55f, 0.35f, 0.12f };
    if (! is ("car"))
    {
        const auto c = layout.stage;
        const float a = (0.16f + 0.4f * beatEnv) * washScale[show] * (1.0f - 0.9f * dark)
                        * (is ("festival") && look.timeOfDay == 0 ? 0.4f : 1.0f);
        juce::ColourGradient wash (look.light.withAlpha (juce::jlimit (0.0f, 1.0f, a)), c.x, c.y,
                                   look.light.withAlpha (0.0f), c.x + layout.glowRadius, c.y, true);
        g.setGradientFill (wash);
        g.fillEllipse (c.x - layout.glowRadius, c.y - layout.glowRadius, layout.glowRadius * 2.0f, layout.glowRadius * 2.0f);
    }

    float crowdLight = 1.0f;
    if (check)
    {
        drawScreens (g, beatEnv, 1.0f, look.light);
        drawCheckModeExtras (g, beatEnv);
    }
    else
    {
        switch (show)
        {
            case 1:  drawScreens (g, beatEnv, 0.6f * (1.0f - 0.85f * dark), look.light); drawLasers (g, beatEnv); crowdLight = 0.8f; break;
            case 2:  drawScreens (g, beatEnv, 0.5f * (1.0f - 0.85f * dark), look.light); drawScanners (g, beatEnv); crowdLight = 1.0f; break;
            case 3:
            {
                const int b = beatInBar (beat);
                const float hit = (b == 0 || b == 2) ? std::exp (-f * 6.0f) * energy : 0.0f;
                drawScreens (g, hit, (0.35f + 0.65f * hit) * (1.0f - 0.7f * dark), look.light.interpolatedWith (juce::Colours::white, hit));
                drawBlinders (g, hit);
                crowdLight = 0.25f + hit;
                break;
            }
            case 4:  drawDarkShow (g, beatEnv); crowdLight = 0.2f; break;
            default: drawScreens (g, beatEnv, 1.0f - 0.85f * dark, look.light); drawClassic (g, beatEnv, pulse); break;
        }
    }

    if (! check)
    {
        drawPillarLights (g, beatEnv);
        drawDJ (g, beatEnv);
    }

    if (layout.hasCrowd)
        drawCrowd (g, beatEnv, crowdLight * (1.0f - 0.8f * dark));

    if (! check)
        drawStrobe (g);

    if (look.studio)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRect (getLocalBounds());
    }

    drawOverlay (g);
}

void VenueScene::drawScreens (juce::Graphics& g, float beatEnv, float screenLevel, juce::Colour c)
{
    const float scroll = frac (beat / 2.0);
    for (auto r : layout.screens)
    {
        if (r.getHeight() < 6.0f) // a light strip on the booth
        {
            g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, (0.6f + 0.4f * beatEnv) * screenLevel)));
            g.fillRect (r);
            continue;
        }

        g.setColour (c.withMultipliedBrightness ((0.35f + 0.6f * beatEnv) * screenLevel).withAlpha (0.9f));
        g.fillRect (r);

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

        g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, (0.12f + 0.2f * beatEnv) * screenLevel)));
        g.drawRect (r.expanded (2.0f), 2.0f);
    }
}

// Classic: beams sweeping over two bars, overhead cones, haze
void VenueScene::drawClassic (juce::Graphics& g, float beatEnv, float pulse)
{
    const int n = layout.beamsPerOrigin;
    const bool festival = is ("festival");
    for (size_t o = 0; o < layout.beamOrigins.size(); ++o)
    {
        const auto origin = layout.beamOrigins[o];
        for (int i = 0; i < n; ++i)
        {
            const float spreadPos = n > 1 ? (float) i / (float) (n - 1) - 0.5f : 0.0f;
            const float sweep = 0.22f * std::sin (2.0f * pi * (float) beat / 8.0f + (float) i * 0.45f + (float) o * 1.3f);
            const float angle = layout.beamCentre + spreadPos * layout.beamSpread + sweep;
            const juce::Point<float> end (origin.x + std::cos (angle) * layout.beamLength,
                                          origin.y + std::sin (angle) * layout.beamLength);
            const auto c = (i % 4 == 3) ? look.light.interpolatedWith (juce::Colours::white, 0.6f) : look.light;
            const float a = (0.12f + 0.3f * beatEnv + 0.08f * pulse) * (festival ? 0.8f : 1.0f);
            beamPath (g, origin, end, 0.8f, festival ? 16.0f : 5.0f, c, a);
        }
    }

    const int b = (int) std::floor (beat);
    for (size_t i = 0; i < layout.strobeX.size(); ++i)
    {
        const float x = layout.strobeX[i];
        const float hit = ((b + (int) i) % 2 == 0) ? beatEnv : beatEnv * 0.25f;
        const auto c = look.light.interpolatedWith (juce::Colours::white, 0.55f);
        beamPath (g, { x, layout.trussY }, { x, H }, 7.0f, 130.0f, c, 0.08f + 0.4f * hit);
        g.setColour (juce::Colours::white.withAlpha (0.3f + 0.7f * hit));
        g.fillEllipse (x - 6.0f, layout.trussY - 4.0f, 12.0f, 8.0f);
    }

    juce::ColourGradient haze (look.light.withAlpha (0.0f), 0.0f, layout.hazeY - 80.0f,
                               look.light.withAlpha (0.0f), 0.0f, layout.hazeY + 120.0f, false);
    haze.addColour (0.5, look.light.withAlpha (0.06f + 0.1f * beatEnv));
    g.setGradientFill (haze);
    g.fillRect (0.0f, layout.hazeY - 80.0f, W, 200.0f);
}

// Lasers: thin, bright, fast. The fan flips every beat; a laser sheet on beat 4.
void VenueScene::drawLasers (juce::Graphics& g, float beatEnv)
{
    auto origins = layout.beamOrigins;
    if (origins.empty())
        origins.push_back (layout.stage);

    const int n = origins.size() > 1 ? 9 : 18;
    const float flip = ((int) std::floor (beat) % 2 == 0) ? 1.0f : -1.0f;
    const auto alt = look.light.withRotatedHue (0.5f);

    for (size_t o = 0; o < origins.size(); ++o)
    {
        const auto origin = origins[o];
        for (int i = 0; i < n; ++i)
        {
            const float pos = (float) i / (float) (n - 1) - 0.5f;
            const float wobble = 0.35f * std::sin (2.0f * pi * (float) beat / 2.0f + (float) i * 0.5f) * flip;
            const float angle = layout.beamCentre + pos * layout.beamSpread * 1.15f + wobble;
            const float len = layout.beamLength * 1.3f;
            const juce::Point<float> end (origin.x + std::cos (angle) * len, origin.y + std::sin (angle) * len);
            const auto c = (i % 3 == 0) ? alt : look.light;
            g.setGradientFill (juce::ColourGradient (c.withAlpha (juce::jlimit (0.0f, 1.0f, 0.45f + 0.45f * beatEnv)), origin.x, origin.y,
                                                     c.withAlpha (0.0f), end.x, end.y, false));
            g.drawLine ({ origin, end }, 1.6f);
        }
        g.setColour (juce::Colours::white.withAlpha (juce::jlimit (0.0f, 1.0f, 0.5f + 0.5f * beatEnv)));
        g.fillEllipse (origin.x - 3.0f, origin.y - 3.0f, 6.0f, 6.0f);
    }

    // laser sheet over the crowd on beat 4 of each bar
    if (beatInBar (beat) == 3)
    {
        const auto origin = origins.front();
        const float a = 0.3f * beatEnv + 0.12f;
        g.setColour (look.light.withAlpha (juce::jlimit (0.0f, 1.0f, a)));
        for (int i = 0; i <= 30; ++i)
        {
            const float x = W * (float) i / 30.0f;
            const float y = layout.crowdTop - 12.0f + 6.0f * std::sin ((float) i * 0.7f + (float) beat * 4.0f);
            g.drawLine (origin.x, origin.y, x, y, 1.0f);
        }
    }
}

// Scanners: moving heads on the roof, chasing across the crowd.
void VenueScene::drawScanners (juce::Graphics& g, float beatEnv)
{
    const int count = 6;
    const int b = (int) std::floor (beat);
    for (int k = 0; k < count; ++k)
    {
        const float fx = W * (0.12f + 0.76f * (float) k / (float) (count - 1));
        const float fy = layout.trussY;
        const float tx = fx + 240.0f * std::sin (2.0f * pi * (float) beat / 4.0f + (float) k * pi / 3.0f);
        const bool active = ((b + k) % 3) == 0;
        const float a = active ? 0.18f + 0.4f * beatEnv : 0.07f + 0.05f * beatEnv;
        const auto c = (k % 2 == 0) ? look.light : look.light.interpolatedWith (juce::Colours::white, 0.4f);
        beamPath (g, { fx, fy }, { tx, H }, 4.0f, 60.0f, c, a);
        g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, a * 0.6f)));
        g.fillEllipse (tx - 70.0f, H - 40.0f, 140.0f, 34.0f);
        g.setColour (juce::Colour (0xff222226));
        g.fillRoundedRectangle (fx - 9.0f, fy - 6.0f, 18.0f, 12.0f, 3.0f);
        g.setColour (c.withAlpha (juce::jlimit (0.0f, 1.0f, 0.5f + 0.5f * (active ? beatEnv : 0.2f))));
        g.fillEllipse (fx - 4.0f, fy, 8.0f, 6.0f);
    }
}

// Blinders: big warm white hits on beats 1 and 3, dark in between.
void VenueScene::drawBlinders (juce::Graphics& g, float hit)
{
    const juce::Colour warm (0xfffff1d6);
    for (int k = 0; k < 6; ++k)
    {
        const float x = layout.stage.x + ((float) k - 2.5f) * 70.0f;
        const float y = layout.stage.y - 6.0f;
        const float r = 30.0f + 110.0f * hit;
        juce::ColourGradient gl (warm.withAlpha (juce::jlimit (0.0f, 1.0f, 0.9f * hit + 0.05f)), x, y, warm.withAlpha (0.0f), x + r, y, true);
        g.setGradientFill (gl);
        g.fillEllipse (x - r, y - r, r * 2.0f, r * 2.0f);
        g.setColour (warm.withAlpha (juce::jlimit (0.0f, 1.0f, 0.25f + 0.75f * hit)));
        g.fillEllipse (x - 5.0f, y - 5.0f, 10.0f, 10.0f);
    }
    if (hit > 0.01f)
    {
        g.setColour (warm.withAlpha (0.22f * hit));
        g.fillRect (getLocalBounds());
    }
}

// Dark: one slow beam and flickering stage LEDs. Let the strobe do the talking.
void VenueScene::drawDarkShow (juce::Graphics& g, float beatEnv)
{
    const auto o = layout.stage;
    const float angle = layout.beamCentre + 0.7f * std::sin (2.0f * pi * (float) beat / 16.0f);
    const juce::Point<float> end (o.x + std::cos (angle) * 520.0f, o.y + std::sin (angle) * 520.0f);
    beamPath (g, o, end, 1.0f, 10.0f, look.light, 0.08f + 0.12f * beatEnv);

    juce::Random rnd ((juce::int64) std::floor (beat * 4.0));
    for (int k = 0; k < 10; ++k)
    {
        if (rnd.nextFloat() > 0.4f)
            continue;
        const float x = o.x - 120.0f + 24.0f * (float) k + 6.0f;
        g.setColour (look.light.withAlpha (juce::jlimit (0.0f, 1.0f, 0.4f + 0.5f * beatEnv)));
        g.fillEllipse (x, o.y - 2.0f, 4.0f, 4.0f);
    }
}

void VenueScene::drawStrobe (juce::Graphics& g)
{
    if (look.strobe == 0 || energy < 0.5f)
        return;

    const float f = frac (beat);
    if (look.strobe == 1)
    {
        g.setColour (juce::Colours::white.withAlpha (0.38f * std::exp (-f * 16.0f) * energy));
        g.fillRect (getLocalBounds());
    }
    else if (look.strobe == 2)
    {
        g.setColour (look.light.withAlpha (0.5f * std::exp (-f * 14.0f) * energy));
        g.fillRect (getLocalBounds());
    }
    else
    {
        // colour burst: rapid 16ths through the last beat of every bar
        if (beatInBar (beat) == 3)
        {
            const float f4 = frac (beat * 4.0);
            const bool altHit = ((int) std::floor (beat * 4.0)) % 2 == 1;
            const auto c = altHit ? look.light.withRotatedHue (0.5f) : look.light;
            g.setColour (c.withAlpha (0.55f * std::exp (-f4 * 10.0f) * energy));
            g.fillRect (getLocalBounds());
        }
        else if (beatInBar (beat) == 0)
        {
            g.setColour (look.light.withAlpha (0.3f * std::exp (-f * 12.0f) * energy));
            g.fillRect (getLocalBounds());
        }
    }
}

void VenueScene::drawPerson (juce::Graphics& g, const Person& p, float beatEnv, float lightAmount, bool walking, float walkBob)
{
    const float f = frac (beat + p.offset);
    const float jump = walking ? walkBob : std::sin (pi * f) * p.bounce * energy;   // down on the kick, up between
    const float headR = p.size * 0.48f;
    const float hy = p.y - jump * p.size * 0.35f;

    const float shade = 1.0f - p.shade;   // nearer the stage = more lit
    const auto lit = look.light.withMultipliedBrightness (0.5f);
    const auto body = crowdBase.interpolatedWith (lit, juce::jlimit (0.0f, 1.0f,
                                                            (0.12f * shade + 0.1f * beatEnv * shade) * lightAmount));
    g.setColour (body);

    const bool hasPhone = ! walking && p.phoneRank < look.phones * 0.4f;
    const float armW = p.size * 0.26f;
    const float shoulderY = hy + headR * 2.2f;

    if (hasPhone)
    {
        // arm straight up holding a phone towards the DJ
        const float side = (p.id % 2 == 0) ? 1.0f : -1.0f;
        const float sway = 0.08f * p.size * std::sin ((float) beat * pi * 0.5f + (float) p.id);
        const float px = p.x + side * p.size * 0.45f + sway;
        const float py = hy - p.size * 1.35f;
        g.drawLine (p.x + side * p.size * 0.6f, shoulderY, px, py + p.size * 0.3f, armW);
        drawPhone (g, p, px, py, side);
        g.setColour (body);
    }
    else if (! walking && p.arms != 0)
    {
        const float pump = (1.0f - f) * (1.0f - f) * energy;
        auto drawArm = [&] (float side)
        {
            const float sx = p.x + side * p.size * 0.6f;
            const float tx = p.x + side * p.size * 0.75f;
            const float ty = hy - p.size * (0.9f + 0.6f * pump);
            g.drawLine (sx, shoulderY, tx, ty, armW);
            g.fillEllipse (tx - armW * 0.7f, ty - armW * 0.7f, armW * 1.4f, armW * 1.4f);
        };
        if (p.arms & 1) drawArm (-1.0f);
        if (p.arms & 2) drawArm (1.0f);
    }

    g.fillEllipse (p.x - headR, hy - headR, headR * 2.0f, headR * 2.0f);
    const float bodyTop = hy + headR * 1.6f;
    // bodies only need to reach the row in front (no need to paint down to the floor every time)
    g.fillRoundedRectangle (p.x - p.size, bodyTop, p.size * 2.0f, juce::jmin (H - bodyTop + 10.0f, p.size * 3.4f), p.size * 0.6f);

    if (shade > 0.55f && lightAmount > 0.1f)
    {
        g.setColour (look.light.withAlpha (juce::jlimit (0.0f, 1.0f, (0.06f * shade + 0.10f * beatEnv * shade) * lightAmount)));
        g.drawEllipse (p.x - headR, hy - headR, headR * 2.0f, headR * 2.0f, juce::jmax (0.8f, headR * 0.15f));
    }
}

const juce::Image& VenueScene::phoneSprite (float size)
{
    const auto colour = look.light.interpolatedWith (juce::Colours::white, 0.55f);
    if (colour != phoneSpriteColour)
    {
        for (auto& img : phoneSprites)
            img = {};
        phoneSpriteColour = colour;
    }

    const int bucket = juce::jlimit (0, numPhoneSizes - 1, juce::roundToInt (size / 3.0f));
    auto& img = phoneSprites[(size_t) bucket];
    if (img.isNull())
    {
        const float sz = (float) bucket * 3.0f + 3.0f;
        const float w = juce::jmax (2.0f, sz * 0.42f), h = juce::jmax (3.0f, sz * 0.66f);
        const int dim = juce::jmax (8, (int) std::ceil (h * 3.0f));
        img = juce::Image (juce::Image::ARGB, dim, dim, true);
        juce::Graphics g (img);
        const float c = (float) dim * 0.5f;
        auto r = juce::Rectangle<float> (c - w * 0.5f, c - h * 0.5f, w, h);
        if (sz >= 9.0f)
        {
            juce::ColourGradient halo (colour.withAlpha (0.18f), c, c, colour.withAlpha (0.0f), c + h * 1.4f, c, true);
            g.setGradientFill (halo);
            g.fillEllipse (c - h * 1.4f, c - h * 1.4f, h * 2.8f, h * 2.8f);
        }
        g.setColour (juce::Colour (0xff0a0a0c));
        g.fillRoundedRectangle (r.expanded (0.8f), w * 0.15f);
        g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.95f), c, r.getY(),
                                                 colour.withMultipliedBrightness (0.5f).withAlpha (0.95f), c, r.getBottom(), false));
        g.fillRoundedRectangle (r.reduced (w * 0.08f), w * 0.12f);
    }
    return img;
}

void VenueScene::drawPhone (juce::Graphics& g, const Person& p, float px, float py, float)
{
    const auto& sprite = phoneSprite (p.size);
    g.drawImageAt (sprite, juce::roundToInt (px) - sprite.getWidth() / 2, juce::roundToInt (py) - sprite.getHeight() / 2);

    // camera flash, pointing at the DJ
    if (look.flashes > 0.0f)
    {
        const float slotPos = clock * 2.5f + (float) (p.id % 17) * 0.37f;
        const int slot = (int) std::floor (slotPos);
        juce::Random rnd ((juce::int64) slot * 7919 + p.id * 104729);
        if (rnd.nextFloat() < look.flashes * 0.12f)
        {
            if (flashSprite.isNull())
            {
                flashSprite = juce::Image (juce::Image::ARGB, 64, 64, true);
                juce::Graphics fg (flashSprite);
                fg.setGradientFill (juce::ColourGradient (juce::Colours::white, 32.0f, 32.0f,
                                                          juce::Colours::white.withAlpha (0.0f), 64.0f, 32.0f, true));
                fg.fillEllipse (0.0f, 0.0f, 64.0f, 64.0f);
            }
            const float env = std::exp (-(slotPos - (float) slot) * 7.0f);
            const float h = juce::jmax (3.0f, p.size * 0.66f);
            const auto target = layout.djScale > 0.0f ? layout.dj : layout.stage;
            const auto from = juce::Point<float> (px, py);
            const auto dir = (target - from) / juce::jmax (1.0f, target.getDistanceFrom (from));
            const auto to = from + dir * (50.0f + p.size * 6.0f);
            g.setColour (juce::Colours::white.withAlpha (0.3f * env));
            g.drawLine ({ from, to }, juce::jmax (1.0f, p.size * 0.25f));
            const float fr = h * (1.0f + 1.6f * env);
            g.setOpacity (0.95f * env);
            g.drawImage (flashSprite, { px - fr, py - fr, fr * 2.0f, fr * 2.0f });
            g.setOpacity (1.0f);
        }
    }
}

void VenueScene::drawCrowd (juce::Graphics& g, float beatEnv, float lightAmount)
{
    // walkers, sorted front-of-crowd to back so they slot in between the rows
    std::vector<Person> walking;
    for (size_t i = 0; i < walkers.size(); ++i)
    {
        const auto& w = walkers[i];
        Person p;
        p.size = (6.0f + w.t * 26.0f) * layout.crowdScale;
        p.x = w.x;
        p.y = layout.crowdTop + w.t * (H - layout.crowdTop) * 1.05f;
        p.offset = 0.0f; p.bounce = 0.0f; p.shade = w.t; p.arms = 0; p.phoneRank = 1.0f; p.id = 100000 + (int) i;
        walking.push_back (p);
    }
    std::sort (walking.begin(), walking.end(), [] (const Person& a, const Person& b) { return a.y < b.y; });

    size_t wi = 0;
    auto drawWalker = [&] (size_t i)
    {
        const auto& w = walkers[(size_t) (walking[i].id - 100000)];
        const float bob = std::abs (std::sin (clock * 6.0f + w.phase)) * 0.25f;
        drawPerson (g, walking[i], beatEnv, lightAmount, true, bob);
    };
    for (const auto& p : people)
    {
        while (wi < walking.size() && walking[wi].y < p.y)
            drawWalker (wi++);
        drawPerson (g, p, beatEnv, lightAmount, false, 0.0f);
    }
    while (wi < walking.size())
        drawWalker (wi++);
}

void VenueScene::drawDJ (juce::Graphics& g, float beatEnv)
{
    if (layout.djScale <= 0.0f)
        return;

    const float s = layout.djScale;
    const auto d = layout.dj;
    const float f = frac (beat);
    const int bar = (int) std::floor (beat / 4.0);
    const float nod = std::exp (-f * 6.0f) * 2.6f * s * energy;
    const float sway = 1.5f * s * std::sin (2.0f * pi * (float) beat / 4.0f) * energy;
    const float x = d.x + sway;
    const bool fistUp = energy > 0.5f && (bar % 8 == 7);
    const bool handOnEar = ! fistUp && (bar % 4 == 1);

    g.saveState();
    g.reduceClipRegion (juce::Rectangle<int> (0, 0, (int) W, (int) d.y + 2));

    const float seen = 1.0f - juce::jlimit (0.0f, 1.0f, look.darkness);      // darker room = harder to see the DJ
    const auto rim = look.light.withAlpha ((0.55f + 0.3f * beatEnv) * seen * seen);
    juce::Path body;
    body.addRoundedRectangle (x - 9.0f * s, d.y - 23.0f * s + nod * 0.4f, 18.0f * s, 26.0f * s, 4.0f * s);
    const float headY = d.y - 29.0f * s + nod;
    body.addEllipse (x - 5.0f * s, headY - 5.0f * s, 10.0f * s, 10.0f * s);

    // arms
    juce::Path arms;
    const juce::PathStrokeType armStroke (3.2f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    arms.startNewSubPath (x - 8.0f * s, d.y - 19.0f * s + nod * 0.4f);
    arms.lineTo (x - 15.0f * s, d.y - 9.0f * s);
    arms.lineTo (x - 13.0f * s, d.y - 1.0f * s);                 // left hand on the mixer
    arms.startNewSubPath (x + 8.0f * s, d.y - 19.0f * s + nod * 0.4f);
    if (fistUp)
        arms.lineTo (x + 13.0f * s, d.y - 47.0f * s);
    else if (handOnEar)
        arms.lineTo (x + 6.0f * s, headY + 1.0f * s);
    else
    {
        arms.lineTo (x + 16.0f * s, d.y - 9.0f * s);
        arms.lineTo (x + 14.0f * s, d.y - 1.0f * s);
    }
    juce::Path armOutline;
    armStroke.createStrokedPath (armOutline, arms);
    body.addPath (armOutline);

    g.setColour (juce::Colours::black.withAlpha (0.4f + 0.6f * seen));
    g.fillPath (body);
    g.setColour (rim);
    g.strokePath (body, juce::PathStrokeType (0.9f));

    // headphones
    g.setColour (juce::Colour (0xff111114));
    g.drawEllipse (x - 6.0f * s, headY - 6.0f * s, 12.0f * s, 12.0f * s, 1.4f * s);
    g.restoreState();

    // mixer lights blinking on the deck
    for (int k = 0; k < 6; ++k)
    {
        const bool on = ((int) std::floor (beat * 2.0) + k) % 3 == 0;
        g.setColour (look.light.withAlpha ((on ? 0.9f : 0.25f) * (0.25f + 0.75f * seen)));
        g.fillEllipse (d.x - 18.0f * s + (float) k * 7.0f * s, d.y + 2.0f * s, 2.2f * s, 2.2f * s);
    }
}

// Lights where the pillars meet the roof, angled into the crowd, running in sequences
void VenueScene::drawPillarLights (juce::Graphics& g, float beatEnv)
{
    const int mode = look.poles;
    if (mode == 0 || layout.poles.empty() || energy < 0.05f)
        return;

    const int n = layout.poleRows;
    const float f = frac (beat);
    const int step = (int) std::floor (beat * 2.0);          // eighth notes
    auto runLevel = [] (int active, int row)
    {
        const int dist = std::abs (active - row);
        return dist == 0 ? 1.0f : dist == 1 ? 0.22f : 0.04f;
    };

    for (const auto& p : layout.poles)
    {
        float lvl = 0.0f;
        switch (mode)
        {
            case 1: lvl = 0.55f + 0.45f * beatEnv; break;                                        // all together
            case 2: lvl = runLevel ((n - 1) - (step % n), p.row); break;                         // run: stage -> us
            case 3:                                                                                // run & back
            {
                const int period = juce::jmax (1, 2 * n - 2);
                const int pos = step % period;
                lvl = runLevel (pos < n ? (n - 1) - pos : pos - (n - 1) + 0, p.row);
                break;
            }
            case 4: lvl = std::exp (-f * 9.0f); break;                                           // flash
            case 5: lvl = (((int) std::floor (beat) + p.row) % 2 == 0) ? 0.6f + 0.4f * beatEnv : 0.05f; break;  // alternate
            default:                                                                               // random
            {
                juce::Random rnd ((juce::int64) step * 131 + p.row * 17 + (p.fixture.x < W * 0.5f ? 0 : 7));
                lvl = rnd.nextFloat() < 0.45f ? 1.0f : 0.04f;
                break;
            }
        }
        lvl *= energy;

        const auto c = mode == 4 ? look.light.interpolatedWith (juce::Colours::white, 0.6f) : look.light;
        const float wFrom = 2.0f + 5.0f * p.near, wTo = 34.0f + 70.0f * p.near;
        beamPath (g, p.fixture, p.aim, wFrom, wTo, c, 0.38f * lvl);
        const float r = 4.0f + 9.0f * p.near;
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (juce::jlimit (0.0f, 1.0f, 0.15f + 0.85f * lvl)),
                                                 p.fixture.x, p.fixture.y, c.withAlpha (0.0f), p.fixture.x + r * 2.5f, p.fixture.y, true));
        g.fillEllipse (p.fixture.x - r * 2.5f, p.fixture.y - r * 2.5f, r * 5.0f, r * 5.0f);
    }
}

void VenueScene::drawCheckModeExtras (juce::Graphics& g, float beatEnv)
{
    if (layout.screens.empty())
        return;
    const auto r = layout.screens.front();
    const bool phone = is ("phone"), car = is ("car");

    const int bars = car ? 12 : 16;
    const float bw = r.getWidth() / (float) bars;
    const float base = r.getBottom() - (phone ? 30.0f : 6.0f);
    const float maxH = phone ? 140.0f : r.getHeight() * 0.7f;
    for (int i = 0; i < bars; ++i)
    {
        const float wobble = 0.5f + 0.5f * std::sin ((float) beat * pi + (float) i * 0.9f);
        const float h = maxH * juce::jlimit (0.05f, 1.0f, (0.2f + 0.8f * level) * (0.35f + 0.65f * wobble) * (0.8f + 0.5f * beatEnv));
        g.setColour (juce::Colours::white.withAlpha (0.75f));
        g.fillRect (r.getX() + (float) i * bw + bw * 0.2f, base - h, bw * 0.6f, h);
    }
}

//==============================================================================
// Car mode: a night drive through the city, or over a suspension bridge.
// One street light passes per bar, so the drive moves with your track.
void VenueScene::drawCarDrive (juce::Graphics& g, float beatEnv)
{
    const float vx = W * 0.5f, vy = 165.0f, fl = 320.0f, camH = 1.3f;
    // metres per beat: at 150 BPM, Cruise ~ 40 mph, Fast ~ 70 mph, Flat out ~ 100 mph
    const double metresPerBeat[] = { 7.5, 12.5, 18.0 };
    const double mpb = metresPerBeat[juce::jlimit (0, 2, look.carSpeed)];
    const double travel = beat * mpb;
    const float f = frac (beat);
    const int sMode = look.streetLights, bMode = look.buildingLights;
    auto sx = [&] (float X, float Z) { return vx + X * fl / Z; };
    auto sy = [&] (float Y, float Z) { return vy + (camH - Y) * fl / Z; };
    const float zNear = 2.5f, zFar = 420.0f;

    int route = juce::jlimit (0, 2, look.carRoute);
    if (route == 2)
        route = ((int) std::floor (beat / 64.0)) % 2;          // both: switch every 16 bars
    const bool bridge = route == 1;

    const int tod = juce::jlimit (0, 2, look.timeOfDay);
    const bool day = tod == 0, evening = tod == 1;
    const float nightLights = day ? 0.12f : evening ? 0.8f : 1.0f;     // how much the lamps/windows show

    // sky
    if (day)
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a86c8), 0.0f, 0.0f, juce::Colour (0xffbcd8ee), 0.0f, vy, false));
    else if (evening)
    {
        juce::ColourGradient sky (juce::Colour (0xff2a1f4a), 0.0f, 0.0f, juce::Colour (0xffffb36a), 0.0f, vy, false);
        sky.addColour (0.6, juce::Colour (0xffc05a3a));
        g.setGradientFill (sky);
    }
    else
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff04060f), 0.0f, 0.0f, juce::Colour (0xff1a1430), 0.0f, vy, false));
    g.fillRect (0.0f, 0.0f, W, vy + 1.0f);
    if (day)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffffbe8), 760.0f, 60.0f, juce::Colour (0x00fffbe8), 820.0f, 60.0f, true));
        g.fillEllipse (700.0f, 0.0f, 120.0f, 120.0f);
    }
    else if (evening)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffd080), 420.0f, vy - 6.0f, juce::Colour (0x00ff9040), 500.0f, vy - 6.0f, true));
        g.fillEllipse (340.0f, vy - 86.0f, 160.0f, 160.0f);
    }
    if (tod == 2)
    {
        juce::Random rnd (77);
        for (int i = 0; i < 90; ++i)
        {
            g.setColour (juce::Colours::white.withAlpha (0.2f + 0.5f * rnd.nextFloat()));
            g.fillEllipse (rnd.nextFloat() * W, rnd.nextFloat() * (vy - 40.0f), 1.4f, 1.4f);
        }
    }

    // distant skyline with lit windows
    {
        juce::Random rnd (bridge ? 11 : 12);
        float x = -10.0f;
        while (x < W)
        {
            const float bw = 14.0f + rnd.nextFloat() * 40.0f;
            const float bh = (bridge ? 20.0f : 8.0f) + rnd.nextFloat() * (bridge ? 70.0f : 40.0f);
            g.setColour (day ? juce::Colour (0xff7d8ea3) : evening ? juce::Colour (0xff3a2a3c) : juce::Colour (0xff0b0b14));
            g.fillRect (x, vy - bh, bw, bh + 1.0f);
            for (float wy = vy - bh + 4.0f; wy < vy - 2.0f; wy += 5.0f)
                for (float wx = x + 3.0f; wx < x + bw - 3.0f; wx += 5.0f)
                    if (rnd.nextFloat() < 0.3f * (day ? 0.0f : evening ? 0.5f : 1.0f))
                    {
                        g.setColour (juce::Colour (rnd.nextFloat() < 0.8f ? 0xffffd28a : 0xff9fd8ff).withAlpha (0.7f));
                        g.fillRect (wx, wy, 1.6f, 1.8f);
                    }
            x += bw + rnd.nextFloat() * 6.0f;
        }
    }

    // ground: water (bridge) or pavement (city)
    if (bridge)
    {
        if (day)
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6f9cc4), 0.0f, vy, juce::Colour (0xff2c5578), 0.0f, H, false));
        else if (evening)
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb0685a), 0.0f, vy, juce::Colour (0xff1c1830), 0.0f, H, false));
        else
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0c1020), 0.0f, vy, juce::Colour (0xff02040a), 0.0f, H, false));
        g.fillRect (0.0f, vy, W, H - vy);
        // shimmering reflections of the skyline
        juce::Random rnd (5);
        for (int i = 0; i < 70; ++i)
        {
            const float x = rnd.nextFloat() * W;
            const float len = 10.0f + rnd.nextFloat() * 50.0f;
            const float a = 0.12f + 0.25f * (0.5f + 0.5f * std::sin (clock * (1.5f + rnd.nextFloat() * 2.0f) + (float) i));
            g.setColour ((day ? juce::Colours::white : juce::Colour (rnd.nextFloat() < 0.8f ? 0xffffc070 : 0xff80c8ff)).withAlpha (a));
            g.fillRect (x, vy + 3.0f + rnd.nextFloat() * 12.0f, 1.5f, len);
        }
    }
    else
    {
        g.setColour (day ? juce::Colour (0xff6a6d73) : evening ? juce::Colour (0xff2b2628) : juce::Colour (0xff0d0d10));
        g.fillRect (0.0f, vy, W, H - vy);
    }

    // road surface
    const float roadL = -5.5f, roadR = 9.0f;
    {
        juce::Path road;
        road.startNewSubPath (sx (roadL, zNear), sy (0, zNear));
        road.lineTo (sx (roadL, zFar), sy (0, zFar));
        road.lineTo (sx (roadR, zFar), sy (0, zFar));
        road.lineTo (sx (roadR, zNear), sy (0, zNear));
        road.closeSubPath();
        if (day)
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff5a5c62), 0.0f, vy, juce::Colour (0xff3a3b40), 0.0f, H, false));
        else
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff17171b), 0.0f, vy, juce::Colour (0xff0a0a0c), 0.0f, H, false));
        g.fillPath (road);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        for (float X : { roadL + 0.3f, roadR - 0.3f })
            g.drawLine (sx (X, zNear), sy (0, zNear), sx (X, zFar), sy (0, zFar), 1.5f);
    }
    // centre-line dashes rushing towards us
    for (int k = 0; k < 40; ++k)
    {
        const float z0 = 9.0f * (float) k - (float) std::fmod (travel, 9.0);
        if (z0 < zNear || z0 > 200.0f)
            continue;
        const float z1 = z0 + 3.0f;
        juce::Path dash;
        dash.startNewSubPath (sx (1.65f, z0), sy (0, z0));
        dash.lineTo (sx (1.95f, z0), sy (0, z0));
        dash.lineTo (sx (1.95f, z1), sy (0, z1));
        dash.lineTo (sx (1.65f, z1), sy (0, z1));
        dash.closeSubPath();
        g.setColour (juce::Colours::white.withAlpha (0.8f));
        g.fillPath (dash);
    }

    if (bridge)
    {
        // suspension towers and cables
        const float span = 150.0f, towerH = 70.0f;
        for (int k = 0; k < 5; ++k)
        {
            const float zt = span * (float) k + 60.0f - (float) std::fmod (travel, (double) span);
            for (float X : { -8.0f, 12.0f })
            {
                // main cable from this tower back to the previous one (drawn as a sag)
                juce::Path cable;
                bool started = false;
                for (int i = 0; i <= 30; ++i)
                {
                    const float z = zt - span + span * (float) i / 30.0f;
                    if (z < zNear) continue;
                    const float u = ((float) i / 30.0f - 0.5f) * 2.0f;
                    const float Y = 8.0f + (towerH - 8.0f) * u * u;
                    const juce::Point<float> pt (sx (X, z), sy (Y, z));
                    if (! started) { cable.startNewSubPath (pt); started = true; } else cable.lineTo (pt);
                    if (i % 3 == 0)
                        g.setColour (juce::Colour (0xff8a90a8).withAlpha (0.25f)),
                        g.drawLine (pt.x, pt.y, sx (X, z), sy (0.8f, z), juce::jmax (0.5f, 3.0f / z));
                }
                g.setColour (juce::Colour (0xffb0b8d0).withAlpha (0.6f));
                g.strokePath (cable, juce::PathStrokeType (1.6f));
                if (zt > zNear && zt < zFar)
                {
                    const float w = juce::jmax (1.5f, 2.2f * fl / zt);
                    g.setColour (juce::Colour (0xff1c1e28));
                    g.fillRect (sx (X, zt) - w * 0.5f, sy (towerH, zt), w, sy (0, zt) - sy (towerH, zt));
                    g.setColour (juce::Colour (0xffff3030).withAlpha (0.5f + 0.5f * beatEnv));   // aircraft warning light
                    g.fillEllipse (sx (X, zt) - 2.0f, sy (towerH, zt) - 4.0f, 4.0f, 4.0f);
                }
            }
            if (zt > zNear && zt < zFar)
            {
                g.setColour (juce::Colour (0xff1c1e28));
                g.fillRect (sx (-8.0f, zt), sy (towerH - 2.0f, zt), sx (12.0f, zt) - sx (-8.0f, zt), juce::jmax (1.5f, 2.0f * fl / zt));
            }
        }
        // railings
        g.setColour (juce::Colour (0xff60667a).withAlpha (0.8f));
        for (float X : { -6.0f, 10.0f })
            g.drawLine (sx (X, zNear), sy (1.1f, zNear), sx (X, zFar), sy (1.1f, zFar), 2.0f);
    }
    else
    {
        // buildings lining the street, far to near, with lit windows and the odd neon sign
        for (int side = 0; side < 2; ++side)
        {
            const float X = side == 0 ? -10.0f : 14.0f;
            const int first = (int) std::floor (travel / 16.0);
            for (int j = first + 26; j >= first; --j)
            {
                const float z1 = 16.0f * (float) j - (float) travel;
                const float z2 = z1 + 14.0f;
                if (z2 < zNear || z1 > zFar)
                    continue;
                const float za = juce::jmax (zNear, z1);
                juce::Random rnd ((juce::int64) j * 7919 + side * 31);
                const float h = 12.0f + rnd.nextFloat() * 45.0f;
                juce::Path facade;
                facade.startNewSubPath (sx (X, za), sy (0, za));
                facade.lineTo (sx (X, za), sy (h, za));
                facade.lineTo (sx (X, z2), sy (h, z2));
                facade.lineTo (sx (X, z2), sy (0, z2));
                facade.closeSubPath();
                const float shadeRnd = rnd.nextFloat();
                if (day)
                    g.setColour (juce::Colour (0xff7a7f88).interpolatedWith (juce::Colour (0xffa4a9b2), shadeRnd));
                else if (evening)
                    g.setColour (juce::Colour (0xff2a2630).interpolatedWith (juce::Colour (0xff3a3240), shadeRnd));
                else
                    g.setColour (juce::Colour (0xff101016).interpolatedWith (juce::Colour (0xff1a1a24), shadeRnd));
                g.fillPath (facade);
                if (za > 140.0f)
                    continue;
                int floorIdx = 0;
                for (float wy = 3.0f; wy < h - 2.0f; wy += 3.5f, ++floorIdx)
                    for (float wz = z1 + 1.5f; wz < z2 - 1.0f; wz += 3.0f)
                    {
                        const float roll = rnd.nextFloat();
                        const float tint = rnd.nextFloat(), tint2 = rnd.nextFloat();
                        bool lit = roll < 0.38f * (day ? 1.0f : evening ? 0.55f : 1.0f);
                        float a = 0.75f;
                        if (day && bMode == 0)
                        {
                            // daytime: glass that reflects the sky instead of lit rooms
                            const float xa = sx (X, wz - 0.6f), xb = sx (X, wz + 0.6f);
                            if (wz > zNear + 0.5f)
                            {
                                g.setColour (juce::Colour (0xff9fc4e0).withAlpha (0.45f));
                                g.fillRect (juce::jmin (xa, xb), sy (wy + 1.6f, wz), std::abs (xb - xa), juce::jmax (1.0f, 1.6f * fl / wz));
                            }
                            continue;
                        }
                        juce::Colour c (tint < 0.75f ? 0xffffc67a : (tint2 < 0.5f ? 0xffaee0ff : 0xffff7ad0));
                        switch (bMode)
                        {
                            case 1: a *= 0.35f + 0.65f * beatEnv; break;                                    // pulse
                            case 2:                                                                         // wave up the building
                            {
                                const int floorsUp = (int) std::floor (beat * 4.0) % 12;
                                lit = roll < 0.6f && (floorIdx % 12) == floorsUp;
                                if (! lit && roll < 0.2f) { lit = true; a = 0.25f; }
                                break;
                            }
                            case 3:                                                                         // flicker
                            {
                                juce::Random fl ((juce::int64) std::floor (beat * 2.0) * 977 + j * 131 + floorIdx * 17 + (int) wz);
                                lit = fl.nextFloat() < 0.38f;
                                break;
                            }
                            case 4: if (lit) { c = look.light.interpolatedWith (c, 0.25f); a *= 0.45f + 0.55f * beatEnv; } break;
                            default: break;
                        }
                        if (! lit || wz < zNear + 0.5f)
                            continue;
                        const float xa = sx (X, wz - 0.6f), xb = sx (X, wz + 0.6f);
                        g.setColour (c.withAlpha (a));
                        g.fillRect (juce::jmin (xa, xb), sy (wy + 1.6f, wz), std::abs (xb - xa), juce::jmax (1.0f, 1.6f * fl / wz));
                    }
                if (rnd.nextFloat() < 0.3f && z1 > zNear)
                {
                    // neon sign at street level, pulsing with the beat
                    const juce::Colour neon (rnd.nextBool() ? 0xffff3fa4 : 0xff3fd8ff);
                    const float zc = z1 + 5.0f, xa = sx (X, zc), xb = sx (X, zc + 4.0f);
                    g.setColour (neon.withAlpha ((0.55f + 0.45f * beatEnv) * (day ? 0.4f : 1.0f)));
                    g.fillRect (juce::jmin (xa, xb), sy (4.5f, zc), std::abs (xb - xa), juce::jmax (1.5f, 1.0f * fl / zc));
                }
            }
        }
    }

    // street lights: one per bar on each side, each casting a pool of light
    {
        const float spacing = (float) (mpb * 2.0);                 // one street light every 2 beats
        const float poleH = bridge ? 6.0f : 8.0f;
        const juce::Colour baseLamp = bridge ? juce::Colour (0xffe8f2ff) : juce::Colour (0xffffb35a);
        const int firstLamp = (int) std::floor (travel / spacing);
        for (int k = (int) (400.0f / spacing) + 1; k >= 0; --k)
        {
            for (int side = 0; side < 2; ++side)
            {
                const float X = side == 0 ? (bridge ? -6.0f : -7.0f) : (bridge ? 10.0f : 11.0f);
                const int lampIdx = firstLamp + k;
                const float z = spacing * (float) lampIdx + (side == 0 ? 0.0f : spacing * 0.5f) - (float) travel;
                if (z < zNear || z > 400.0f)
                    continue;
                float level = 1.0f;
                juce::Colour lamp = baseLamp;
                switch (sMode)
                {
                    case 1: level = 0.3f + 0.7f * beatEnv; break;                                                  // pulse
                    case 2: level = ((lampIdx + (int) std::floor (beat * 2.0)) % 4 == 0) ? 1.0f : 0.12f; break;   // chase
                    case 3: level = 0.08f + 0.92f * std::exp (-f * 14.0f) * energy; lamp = juce::Colours::white; break; // strobe
                    case 4: lamp = look.light; level = 0.4f + 0.6f * beatEnv; break;                              // colour
                    default: break;
                }
                if (sMode == 0 || sMode == 1)
                    level *= nightLights;          // ordinary street lights are off in the day
                const float armX = X + (side == 0 ? 1.6f : -1.6f);
                g.setColour (juce::Colour (0xff22242c));
                g.drawLine (sx (X, z), sy (0, z), sx (X, z), sy (poleH, z), juce::jmax (0.8f, 0.25f * fl / z));
                g.drawLine (sx (X, z), sy (poleH, z), sx (armX, z), sy (poleH, z), juce::jmax (0.6f, 0.15f * fl / z));
                const float r = juce::jlimit (1.5f, 9.0f, 1.4f * fl / z);
                const auto c = juce::Point<float> (sx (armX, z), sy (poleH - 0.2f, z));
                g.setGradientFill (juce::ColourGradient (lamp.withAlpha (0.9f * level), c.x, c.y, lamp.withAlpha (0.0f), c.x + r * 3.0f, c.y, true));
                g.fillEllipse (c.x - r * 3.0f, c.y - r * 3.0f, r * 6.0f, r * 6.0f);
                // light pool on the road
                const float px = sx (armX, z), py = sy (0, z);
                const float pw = juce::jmin (160.0f, 5.0f * fl / z), ph = juce::jmin (40.0f, 1.2f * fl / z);
                g.setGradientFill (juce::ColourGradient (lamp.withAlpha (0.16f * level), px, py, lamp.withAlpha (0.0f), px + pw, py, true));
                g.fillEllipse (px - pw, py - ph, pw * 2.0f, ph * 2.0f);
            }
        }
    }

    // speed streaks when going flat out
    if (look.carSpeed == 2 && energy > 0.5f)
    {
        juce::Random rnd ((juce::int64) std::floor (clock * 20.0f));
        for (int i = 0; i < 14; ++i)
        {
            const float ang = rnd.nextFloat() * juce::MathConstants<float>::twoPi;
            const float r0 = 180.0f + rnd.nextFloat() * 120.0f, r1 = r0 + 60.0f + rnd.nextFloat() * 120.0f;
            g.setColour (juce::Colours::white.withAlpha (0.05f + 0.05f * rnd.nextFloat()));
            g.drawLine (vx + std::cos (ang) * r0, vy + std::sin (ang) * r0 * 0.6f,
                        vx + std::cos (ang) * r1, vy + std::sin (ang) * r1 * 0.6f, 1.2f);
        }
    }

    // oncoming traffic (on the right: we're driving on the left)
    for (int m = 0; m < 3; ++m)
    {
        double zc = std::fmod ((double) m * 140.0 + 300.0 - travel * 1.8, 420.0);
        if (zc < 0.0) zc += 420.0;
        const float z = (float) zc + zNear;
        if (z > 300.0f)
            continue;
        for (float dx : { -0.75f, 0.75f })
        {
            const auto c = juce::Point<float> (sx (4.6f + dx, z), sy (0.7f, z));
            const float r = juce::jlimit (1.5f, 7.0f, 0.9f * fl / z);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (day ? 0.4f : 0.95f), c.x, c.y,
                                                     juce::Colour (0xffcfe4ff).withAlpha (0.0f), c.x + r * 4.0f, c.y, true));
            g.fillEllipse (c.x - r * 4.0f, c.y - r * 4.0f, r * 8.0f, r * 8.0f);
        }
    }
    // the car in front of us
    {
        const float z = 24.0f + 3.0f * std::sin (clock * 0.3f);
        const float brake = 0.5f + 0.5f * beatEnv;
        for (float dx : { -0.7f, 0.7f })
        {
            const auto c = juce::Point<float> (sx (dx, z), sy (0.9f, z));
            const float r = 0.5f * fl / z;
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff2020).withAlpha (0.9f * brake), c.x, c.y,
                                                     juce::Colour (0xffff2020).withAlpha (0.0f), c.x + r * 4.0f, c.y, true));
            g.fillEllipse (c.x - r * 4.0f, c.y - r * 4.0f, r * 8.0f, r * 8.0f);
        }
        g.setColour (juce::Colour (0xff050507));
        g.fillRect (sx (-0.95f, z), sy (1.4f, z), sx (0.95f, z) - sx (-0.95f, z), 0.8f * fl / z);
    }

    // inside the car: roof, pillars, dashboard, steering wheel, head unit
    g.setColour (day ? juce::Colour (0xff1c1c21) : juce::Colour (0xff060608));
    g.fillRect (0.0f, 0.0f, W, 34.0f);
    {
        juce::Path pillars;
        pillars.startNewSubPath (0, 0); pillars.lineTo (90, 0); pillars.lineTo (225, 300); pillars.lineTo (0, 300); pillars.closeSubPath();
        pillars.startNewSubPath (W, 0); pillars.lineTo (W - 90, 0); pillars.lineTo (W - 225, 300); pillars.lineTo (W, 300); pillars.closeSubPath();
        g.fillPath (pillars);
        juce::Path dash;
        dash.startNewSubPath (0, 300);
        dash.cubicTo (W * 0.3f, 255.0f, W * 0.7f, 255.0f, W, 300.0f);
        dash.lineTo (W, H); dash.lineTo (0, H); dash.closeSubPath();
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff15151a), 0.0f, 260.0f, juce::Colour (0xff050506), 0.0f, H, false));
        g.fillPath (dash);
        juce::Path wheel;
        wheel.addCentredArc (330.0f, 450.0f, 150.0f, 150.0f, 0.0f, -0.95f * pi * 0.5f, 0.95f * pi * 0.5f, true);
        g.setColour (juce::Colour (0xff030304));
        g.strokePath (wheel, juce::PathStrokeType (26.0f));
        g.setColour (juce::Colour (0xff09090b));
        g.fillRect (vx + 60.0f, 300.0f, 170.0f, 60.0f);
        // dashboard glow in the plugin's light colour
        g.setColour (look.light.withAlpha (0.35f));
        g.fillRect (250.0f, 282.0f, 160.0f, 2.0f);
    }
}

//==============================================================================
juce::Point<float> VenueScene::markerPoint() const
{
    const float yFront = layout.crowdTop + 14.0f, yBack = H - 24.0f;
    return { W * 0.5f + look.side * (W * 0.5f - 70.0f), yFront + look.distance * (yBack - yFront) };
}

void VenueScene::moveMarkerTo (juce::Point<float> p)
{
    const float yFront = layout.crowdTop + 14.0f, yBack = H - 24.0f;
    look.distance = juce::jlimit (0.0f, 1.0f, (p.y - yFront) / (yBack - yFront));
    look.side = juce::jlimit (-1.0f, 1.0f, (p.x - W * 0.5f) / (W * 0.5f - 70.0f));
    if (onMarkerMoved)
        onMarkerMoved (look.distance, look.side);
    repaint();
}

void VenueScene::drawTimeIcons (juce::Graphics& g)
{
    for (int i = 0; i < 3; ++i)
    {
        const auto r = timeIcon (i);
        const bool on = look.timeOfDay == i;
        g.setColour (juce::Colours::black.withAlpha (on ? 0.7f : 0.45f));
        g.fillEllipse (r);
        g.setColour (on ? juce::Colours::white : juce::Colours::white.withAlpha (0.25f));
        g.drawEllipse (r.reduced (0.5f), on ? 1.6f : 1.0f);
        const auto c = r.getCentre();
        const float a = on ? 1.0f : 0.55f;
        if (i == 0)          // sun
        {
            g.setColour (juce::Colour (0xffffd84a).withAlpha (a));
            g.fillEllipse (c.x - 4.5f, c.y - 4.5f, 9.0f, 9.0f);
            for (int k = 0; k < 8; ++k)
            {
                const float ang = (float) k * pi / 4.0f;
                g.drawLine (c.x + std::cos (ang) * 6.5f, c.y + std::sin (ang) * 6.5f,
                            c.x + std::cos (ang) * 9.5f, c.y + std::sin (ang) * 9.5f, 1.4f);
            }
        }
        else if (i == 1)     // sunset: half sun on the horizon
        {
            g.saveState();
            g.reduceClipRegion (juce::Rectangle<float> (r.getX(), r.getY(), r.getWidth(), c.y + 2.0f - r.getY()).toNearestInt());
            g.setColour (juce::Colour (0xffff8a3a).withAlpha (a));
            g.fillEllipse (c.x - 7.0f, c.y - 5.0f, 14.0f, 14.0f);
            g.restoreState();
            g.setColour (juce::Colour (0xffffc080).withAlpha (a));
            g.drawLine (c.x - 9.0f, c.y + 2.5f, c.x + 9.0f, c.y + 2.5f, 1.4f);
            g.drawLine (c.x - 5.0f, c.y + 5.5f, c.x + 5.0f, c.y + 5.5f, 1.0f);
        }
        else                 // moon
        {
            juce::Path moon;
            moon.addEllipse (c.x - 6.5f, c.y - 6.5f, 13.0f, 13.0f);
            juce::Path bite;
            bite.addEllipse (c.x - 2.5f, c.y - 9.0f, 13.0f, 13.0f);
            moon.setUsingNonZeroWinding (false);
            moon.addPath (bite);
            g.setColour (juce::Colour (0xffe8eeff).withAlpha (a));
            g.saveState();
            g.reduceClipRegion (moon);
            g.fillEllipse (c.x - 6.5f, c.y - 6.5f, 13.0f, 13.0f);
            g.restoreState();
        }
    }
}

void VenueScene::mouseDown (const juce::MouseEvent& e)
{
    if (venue >= 0 && showsTimeOfDay())
        for (int i = 0; i < 3; ++i)
            if (timeIcon (i).expanded (3.0f).contains (e.position))
            {
                if (onTimeOfDay) onTimeOfDay (i);
                return;
            }
    if (venue < 0 || venues[venue].checkMode || e.position.y < layout.crowdTop - 10.0f)
        return;
    dragging = true;
    if (onDragStart) onDragStart();
    moveMarkerTo (e.position);
}

void VenueScene::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging)
        moveMarkerTo (e.position);
}

void VenueScene::mouseUp (const juce::MouseEvent&)
{
    if (dragging)
    {
        dragging = false;
        if (onDragEnd) onDragEnd();
    }
}

void VenueScene::mouseMove (const juce::MouseEvent& e)
{
    const bool overCrowd = venue >= 0 && ! venues[venue].checkMode && e.position.y >= layout.crowdTop - 10.0f;
    setMouseCursor (overCrowd ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
}

void VenueScene::drawOverlay (juce::Graphics& g)
{
    const auto& v = venues[venue];
    const auto accent = look.light;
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

    {
        const auto txt = juce::String (juce::roundToInt (bpm)) + " BPM";
        g.setColour (juce::Colours::white);
        g.setFont (font (16.0f, true));
        g.drawText (txt, w - 222, 14, 200, 20, juce::Justification::right);
        g.setFont (font (11.0f, true));
        g.setColour (playing ? juce::Colour (0xff4cff8a) : juce::Colours::white.withAlpha (0.5f));
        g.drawText (playing ? "SYNCED TO ABLETON" : "STOPPED - PRESS PLAY", w - 222, 34, 200, 14, juce::Justification::right);
        const int bib = beatInBar (beat);
        for (int i = 0; i < 4; ++i)
        {
            g.setColour (i == bib && playing ? accent : juce::Colours::white.withAlpha (0.25f));
            g.fillEllipse ((float) (w - 22 - (4 - i) * 14), 52.0f, 8.0f, 8.0f);
        }
    }

    // fade the venue name if the marker is sitting on it
    float titleAlpha = 1.0f;
    if (! v.checkMode && (dragging || ! look.atPreset))
    {
        const auto m = markerPoint();
        const float titleW = juce::GlyphArrangement::getStringWidth (font (38.0f, true), v.name);
        if (m.y > (float) h - 120.0f && m.x < 22.0f + juce::jmax (titleW, 520.0f) + 60.0f)
            titleAlpha = 0.18f;
    }
    g.setColour (juce::Colours::white.withAlpha (titleAlpha));
    g.setFont (font (38.0f, true));
    g.drawText (v.name, 22, h - 94, 640, 44, juce::Justification::left);
    g.setColour (juce::Colours::white.withAlpha (0.7f * titleAlpha));
    g.setFont (font (14.0f));
    g.drawText (v.blurb, 24, h - 46, 760, 20, juce::Justification::left);

    if (showsTimeOfDay())
        drawTimeIcons (g);

    if (look.studio)
    {
        auto badge = juce::Rectangle<float> ((float) w / 2.0f - 150.0f, 20.0f, 300.0f, 34.0f);
        g.setColour (juce::Colours::white);
        g.fillRoundedRectangle (badge, 6.0f);
        g.setColour (juce::Colours::black);
        g.setFont (font (14.0f, true));
        g.drawText ("LISTENING TO: YOUR STUDIO MIX", badge, juce::Justification::centred);
    }

    if (! v.checkMode && (dragging || ! look.atPreset))
    {
        const auto m = markerPoint();
        const float scale = 0.8f + 0.35f * look.distance;      // nearer the viewer = bigger
        const float glowAmt = 0.5f + 0.5f * std::sin ((float) beat * 2.0f * pi);
        const float r0 = 22.0f * scale + 6.0f * glowAmt;

        g.setColour (accent.withAlpha (0.25f + 0.25f * glowAmt));
        g.fillEllipse (m.x - r0, m.y - r0, r0 * 2.0f, r0 * 2.0f);
        g.setColour (juce::Colours::white);
        g.drawEllipse (m.x - 13.0f * scale, m.y - 13.0f * scale, 26.0f * scale, 26.0f * scale, 2.0f);
        g.setColour (accent);
        g.fillEllipse (m.x - 7.0f * scale, m.y - 7.0f * scale, 14.0f * scale, 14.0f * scale);

        juce::String where = look.distance < 0.25f ? "FRONT OF PA" : look.distance < 0.75f ? "MIDDLE OF CROWD" : "BACK / BAR";
        if (look.side < -0.3f) where << "  |  LEFT";
        else if (look.side > 0.3f) where << "  |  RIGHT";

        const bool labelLeft = m.x > (float) w - 230.0f;
        const int lx = labelLeft ? (int) m.x - 22 - 200 : (int) m.x + 22;
        const auto just = labelLeft ? juce::Justification::right : juce::Justification::left;
        {
            // dark plate behind the label so it reads over anything
            g.setFont (font (12.0f, true));
            const float tw = juce::jmax (juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), where),
                                         juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), "YOU ARE HERE")) + 16.0f;
            const float px = labelLeft ? (float) (lx + 200) - tw + 8.0f : (float) lx - 8.0f;
            g.setColour (juce::Colours::black.withAlpha (0.75f));
            g.fillRoundedRectangle (px, m.y - 26.0f, tw, 52.0f, 6.0f);
        }
        g.setColour (juce::Colours::white);
        g.drawText ("YOU ARE HERE", lx, (int) m.y - 22, 200, 16, just);
        g.setColour (juce::Colours::white.withAlpha (0.8f));
        g.drawText (where, lx, (int) m.y - 6, 200, 16, just);
        g.setFont (font (10.0f, true));
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.drawText (dragging ? "MOVING..." : "DRAG ME", lx, (int) m.y + 9, 200, 14, just);
    }
}
