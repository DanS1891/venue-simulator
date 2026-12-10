#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "VenueScene.h"

class VenueLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VenueLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;

    juce::Colour accent { 0xffff2a3a };
};

// Row of light colour dots
class ColourSwatches : public juce::Component
{
public:
    std::function<void (int)> onPick;
    int selected = 0;
    juce::Colour venueColour { 0xffff2a3a };

    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::String getTooltip (int index) const { return lightColourNames[index]; }

    static constexpr int dot = 26, gap = 8;
};

// Loudness / peak / PA squash readout
class LoudnessMeter : public juce::Component
{
public:
    float lufs = -70.0f, peakDb = -70.0f, squashDb = 0.0f, matchDb = 0.0f;
    bool matching = true, studio = false;
    juce::Colour accent { 0xffff2a3a };
    void paint (juce::Graphics&) override;
};

class VenueSimEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit VenueSimEditor (VenueSimProcessor&);
    ~VenueSimEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Used by the test app to draw a frame at a given point in the music.
    void renderFrameForTest (double beat, bool playing);

private:
    void timerCallback() override;
    void syncFromParameters();
    void setChoice (const juce::String& paramId, int index);
    juce::Colour currentLightColour (double beat) const;

    VenueSimProcessor& proc;
    VenueLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };

    VenueScene scene;
    juce::OwnedArray<juce::TextButton> venueButtons, positionButtons;
    juce::TextButton venueListen { "VENUE" }, studioListen { "STUDIO" };
    juce::TextButton levelMatch { "LEVEL MATCH" }, strobe { "STROBE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> levelMatchAttach, strobeAttach;
    ColourSwatches swatches;
    LoudnessMeter meter;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    std::array<Knob, 5> knobs;

    int shownVenue = -1;
    double idleBeat = 0.0, lastFrameMs = 0.0;
    float energy = 0.2f;

    static constexpr int sceneH = VenueScene::sceneHeight;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VenueSimEditor)
};
