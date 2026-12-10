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
    g.fillAll (juce::Colours::black);
    if (venue < 0)
        return;

    const bool check = venues[venue].checkMode;
    const float f = frac (beat);
    const float beatEnv = std::exp (-f * 5.0f) * energy;
    const float pulse = 0.5f + 0.5f * std::sin (2.0f * pi * (float) beat / 8.0f);
    const int show = check ? 0 : juce::jlimit (0, numLightShows - 1, look.show);
    const float dark = check ? 0.0f : look.darkness;

    if (background.isValid())
        g.drawImage (background, getLocalBounds().toFloat(), juce::RectanglePlacement::fillDestination);

    // house lights down
    if (dark > 0.0f)
    {
        g.setColour (juce::Colours::black.withAlpha (0.93f * dark));
        g.fillRect (getLocalBounds());
    }

    // stage wash
    const float washScale[] = { 1.0f, 0.7f, 0.55f, 0.35f, 0.12f };
    {
        const auto c = layout.stage;
        const float a = (0.16f + 0.4f * beatEnv) * washScale[show] * (1.0f - 0.6f * dark);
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
            case 1:  drawScreens (g, beatEnv, 0.6f, look.light); drawLasers (g, beatEnv); crowdLight = 0.8f; break;
            case 2:  drawScreens (g, beatEnv, 0.5f, look.light); drawScanners (g, beatEnv); crowdLight = 1.0f; break;
            case 3:
            {
                const int b = beatInBar (beat);
                const float hit = (b == 0 || b == 2) ? std::exp (-f * 6.0f) * energy : 0.0f;
                drawScreens (g, hit, 0.35f + 0.65f * hit, look.light.interpolatedWith (juce::Colours::white, hit));
                drawBlinders (g, hit);
                crowdLight = 0.25f + hit;
                break;
            }
            case 4:  drawDarkShow (g, beatEnv); crowdLight = 0.2f; break;
            default: drawScreens (g, beatEnv, 1.0f, look.light); drawClassic (g, beatEnv, pulse); break;
        }
    }

    if (! check)
    {
        drawPillarLights (g, beatEnv);
        drawDJ (g, beatEnv);
    }

    if (layout.hasCrowd)
        drawCrowd (g, beatEnv, crowdLight * (1.0f - 0.4f * dark));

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
    const auto body = juce::Colours::black.interpolatedWith (lit, juce::jlimit (0.0f, 1.0f,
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
    g.fillRoundedRectangle (p.x - p.size, bodyTop, p.size * 2.0f, H - bodyTop + 10.0f, p.size * 0.6f);

    if (shade > 0.55f && lightAmount > 0.1f)
    {
        g.setColour (look.light.withAlpha (juce::jlimit (0.0f, 1.0f, (0.06f * shade + 0.10f * beatEnv * shade) * lightAmount)));
        g.drawEllipse (p.x - headR, hy - headR, headR * 2.0f, headR * 2.0f, juce::jmax (0.8f, headR * 0.15f));
    }
}

void VenueScene::drawPhone (juce::Graphics& g, const Person& p, float px, float py, float)
{
    const float w = juce::jmax (2.0f, p.size * 0.42f), h = juce::jmax (3.0f, p.size * 0.66f);
    auto r = juce::Rectangle<float> (px - w * 0.5f, py - h * 0.5f, w, h);

    // the screen, showing the stage
    g.setColour (juce::Colour (0xff0a0a0c));
    g.fillRoundedRectangle (r.expanded (0.8f), w * 0.15f);
    const auto screen = look.light.interpolatedWith (juce::Colours::white, 0.55f);
    g.setGradientFill (juce::ColourGradient (screen.withAlpha (0.95f), r.getCentreX(), r.getY(),
                                             screen.withMultipliedBrightness (0.5f).withAlpha (0.95f), r.getCentreX(), r.getBottom(), false));
    g.fillRoundedRectangle (r.reduced (w * 0.08f), w * 0.12f);
    juce::ColourGradient halo (screen.withAlpha (0.18f), r.getCentreX(), r.getCentreY(), screen.withAlpha (0.0f),
                               r.getCentreX() + h * 1.4f, r.getCentreY(), true);
    g.setGradientFill (halo);
    g.fillEllipse (r.getCentreX() - h * 1.4f, r.getCentreY() - h * 1.4f, h * 2.8f, h * 2.8f);

    // camera flash, pointing at the DJ
    if (look.flashes > 0.0f)
    {
        const float slotPos = clock * 2.5f + (float) (p.id % 17) * 0.37f;
        const int slot = (int) std::floor (slotPos);
        juce::Random rnd ((juce::int64) slot * 7919 + p.id * 104729);
        if (rnd.nextFloat() < look.flashes * 0.12f)
        {
            const float env = std::exp (-(slotPos - (float) slot) * 7.0f);
            const auto c = juce::Colours::white;
            const auto target = layout.dj.y > 0.0f ? layout.dj : layout.stage;
            const auto from = juce::Point<float> (px, py);
            const auto dir = (target - from) / juce::jmax (1.0f, target.getDistanceFrom (from));
            const auto to = from + dir * (60.0f + p.size * 8.0f);
            g.setGradientFill (juce::ColourGradient (c.withAlpha (0.55f * env), from.x, from.y, c.withAlpha (0.0f), to.x, to.y, false));
            juce::Path ray;
            const juce::Point<float> perp (-dir.y, dir.x);
            ray.startNewSubPath (from + perp * (w * 0.3f));
            ray.lineTo (to + perp * (w * 2.5f));
            ray.lineTo (to - perp * (w * 2.5f));
            ray.lineTo (from - perp * (w * 0.3f));
            ray.closeSubPath();
            g.fillPath (ray);
            const float fr = h * (1.0f + 1.6f * env);
            g.setGradientFill (juce::ColourGradient (c.withAlpha (0.95f * env), px, py, c.withAlpha (0.0f), px + fr, py, true));
            g.fillEllipse (px - fr, py - fr, fr * 2.0f, fr * 2.0f);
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

    const auto rim = look.light.withAlpha (0.55f + 0.3f * beatEnv);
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

    g.setColour (juce::Colours::black);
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
        g.setColour (look.light.withAlpha (on ? 0.9f : 0.25f));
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

void VenueScene::mouseDown (const juce::MouseEvent& e)
{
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
    if (! v.checkMode)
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

    if (look.studio)
    {
        auto badge = juce::Rectangle<float> ((float) w / 2.0f - 150.0f, 20.0f, 300.0f, 34.0f);
        g.setColour (juce::Colours::white);
        g.fillRoundedRectangle (badge, 6.0f);
        g.setColour (juce::Colours::black);
        g.setFont (font (14.0f, true));
        g.drawText ("LISTENING TO: YOUR STUDIO MIX", badge, juce::Justification::centred);
    }

    if (! v.checkMode)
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
