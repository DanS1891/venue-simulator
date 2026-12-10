#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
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
        juce::Colour light { 0xffff2a3a };
        int show = 0, strobe = 0;
        bool studio = false;
    };

    void setVenue (int venueIndex);
    void setLook (const Look&);
    void setTempo (double beat, double bpm, bool playing, float energy, float audioLevel);

    // Called while the user drags the marker: distance 0..1 (front..back), side -1..1
    std::function<void (float distance, float side)> onMarkerMoved;
    std::function<void()> onDragStart, onDragEnd;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

    static constexpr int sceneWidth = 1040, sceneHeight = 420;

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
    };

    struct Person
    {
        float x, y, size, offset, bounce, shade;
        int arms;   // 0 none, 1 left, 2 right, 3 both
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
    void drawCheckModeExtras (juce::Graphics&, float beatEnv);
    void drawOverlay (juce::Graphics&);

    juce::Point<float> markerPoint() const;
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
};
