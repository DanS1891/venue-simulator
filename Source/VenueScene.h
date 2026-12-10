#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
#include <array>
#include "VenueData.h"

// The picture at the top of the plugin: the venue, its lights and the crowd,
// animated in time with Ableton's tempo. Drag "you are here" to move around.
class VenueScene : public juce::Component
{
public:
    VenueScene();

    struct Look
    {
        float distance = 0.5f, side = 0.0f, density = 0.6f, darkness = 0.3f;
        float phones = 0.3f, flashes = 0.2f;
        juce::Colour light { 0xffff2a3a };
        int show = 0, strobe = 0, poles = 3, carRoute = 0, carSpeed = 2, streetLights = 0, buildingLights = 0;
        bool atPreset = false;     // standing on a Front/Middle/Back preset: hide the marker
        int timeOfDay = 2;         // 0 day, 1 evening, 2 night (outdoor scenes)
        bool studio = false;
    };

    void setVenue (int venueIndex);
    void setLook (const Look&);
    void setTempo (double beat, double bpm, bool playing, float energy, float audioLevel);
    void advance (float seconds);       // moves the people walking through the crowd
    bool hasPillarLights() const { return ! layout.poles.empty(); }

    // Called while the user drags the marker: distance 0..1 (front..back), side -1..1
    std::function<void (float distance, float side)> onMarkerMoved;
    std::function<void()> onDragStart, onDragEnd;
    std::function<void (int)> onTimeOfDay;

    void paint (juce::Graphics&) override;
    void paintScene (juce::Graphics&);
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

    static constexpr int sceneWidth = 1040, sceneHeight = 420;
    float paintMs = 0.0f;      // how long drawing a frame takes (smoothed)

private:
    struct Layout
    {
        juce::Point<float> stage;
        float glowRadius = 260.0f;
        std::vector<juce::Rectangle<float>> screens;
        std::vector<juce::Point<float>> beamOrigins;
        int beamsPerOrigin = 0;
        float beamSpread = 2.0f, beamLength = 600.0f, beamCentre = -juce::MathConstants<float>::halfPi;
        std::vector<float> strobeX;
        float trussY = 20.0f;
        float crowdTop = 250.0f, crowdScale = 1.0f;
        bool hasCrowd = true;
        float hazeY = 150.0f;
        juce::Point<float> dj;            // centre of the deck top
        float djScale = 0.0f;             // 0 = no DJ
        struct Pole { juce::Point<float> fixture, aim; float near; int row; };
        std::vector<Pole> poles;          // lights where the pillars meet the roof
        int poleRows = 0;
    };

    struct Person
    {
        float x, y, size, offset, bounce, shade;
        int arms;            // 0 none, 1 left, 2 right, 3 both
        float phoneRank;     // has a phone up if below the Phones amount
        int id;
    };

    struct Walker
    {
        float x, t, vx, vt, phase;   // t = 0 front of crowd (by the stage) .. 1 nearest us
    };

    static Layout makeLayout (int venue);
    void buildCrowd();
    bool is (const char* id) const;

    void drawScreens (juce::Graphics&, float beatEnv, float screenLevel, juce::Colour);
    void drawClassic (juce::Graphics&, float beatEnv, float pulse);
    void drawLasers (juce::Graphics&, float beatEnv);
    void drawScanners (juce::Graphics&, float beatEnv);
    void drawBlinders (juce::Graphics&, float hit);
    void drawDarkShow (juce::Graphics&, float beatEnv);
    void drawStrobe (juce::Graphics&);
    void drawCrowd (juce::Graphics&, float beatEnv, float lightAmount);
    void drawPerson (juce::Graphics&, const Person&, float beatEnv, float lightAmount, bool walking, float walkBob);
    void drawPhone (juce::Graphics&, const Person&, float hx, float hy, float side);
    void drawDJ (juce::Graphics&, float beatEnv);
    void drawPillarLights (juce::Graphics&, float beatEnv);
    void drawCarDrive (juce::Graphics&, float beatEnv);
    void resetWalkers();
    void drawCheckModeExtras (juce::Graphics&, float beatEnv);
    void drawOverlay (juce::Graphics&);

    juce::Point<float> markerPoint() const;
    bool showsTimeOfDay() const { return is ("car") || is ("festival"); }
    juce::Rectangle<float> timeIcon (int i) const { return { (float) sceneWidth - 22.0f - (float) (3 - i) * 30.0f, 66.0f, 26.0f, 26.0f }; }
    void drawTimeIcons (juce::Graphics&);
    juce::Colour crowdBase { juce::Colours::black };
    void moveMarkerTo (juce::Point<float>);

    int venue = -1;
    Look look;
    float builtDensity = -1.0f;

    double beat = 0.0, bpm = 150.0;
    bool playing = false, dragging = false;
    float energy = 0.2f, level = 0.0f;

    Layout layout;
    juce::Image background;
    std::vector<Person> people;
    std::vector<Walker> walkers;
    float clock = 0.0f;

    // Phones are drawn from pre-made pictures (one per size), rebuilt only when
    // the light colour changes. Much cheaper than drawing hundreds of glows each frame.
    static constexpr int numPhoneSizes = 16;
    std::array<juce::Image, numPhoneSizes> phoneSprites;
    juce::Colour phoneSpriteColour;
    juce::Image flashSprite;
    const juce::Image& phoneSprite (float size);
};
