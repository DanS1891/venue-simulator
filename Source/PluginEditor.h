#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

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

class VenueSimEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit VenueSimEditor (VenueSimProcessor&);
    ~VenueSimEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Used by the test app to draw a frame without a running message loop.
    void syncFromParameters();

private:
    void timerCallback() override;
    void setChoice (const juce::String& paramId, int index);

    VenueSimProcessor& proc;
    VenueLookAndFeel lnf;

    std::array<juce::Image, numVenues> pictures;
    juce::OwnedArray<juce::TextButton> venueButtons, positionButtons;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    std::array<Knob, 4> knobs;

    int shownVenue = -1, shownPosition = -1;
    float pulse = 0.0f;

    static constexpr int imageHeight = 380;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VenueSimEditor)
};
