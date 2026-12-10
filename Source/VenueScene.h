#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>
#include "VenueData.h"

// The picture at the top of the plugin: the venue, its lights and the crowd,
// animated in time with Ableton's tempo.
class VenueScene : public juce::Component
{
public:
    VenueScene();

    void setVenue (int venueIndex);
    void setState (int position, float crowdDensity, juce::Colour lightColour, bool strobe, bool studio);
    void setTempo (double beat, double bpm, bool playing, float energy, float audioLevel);

    void paint (juce::Graphics&) override;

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

    void drawLights (juce::Graphics&, float beatEnv, float pulse);
    void drawScreens (juce::Graphics&, float beatEnv);
    void drawCrowd (juce::Graphics&, float beatEnv);
    void drawCheckModeExtras (juce::Graphics&, float beatEnv);
    void drawOverlay (juce::Graphics&);

    int venue = -1, position = 1;
    float density = 0.6f, builtDensity = -1.0f;
    juce::Colour light { 0xffff2a3a };
    bool strobeOn = false, studioMode = false;

    double beat = 0.0, bpm = 150.0;
    bool playing = false;
    float energy = 0.2f, level = 0.0f;

    Layout layout;
    juce::Image background;
    std::vector<Person> people;
};
