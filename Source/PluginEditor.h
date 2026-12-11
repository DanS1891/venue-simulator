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
class ColourSwatches : public juce::Component,
                       public juce::SettableTooltipClient
{
public:
    std::function<void (int)> onPick;
    int selected = 0;
    juce::Colour venueColour { 0xffff2a3a };

    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

    static constexpr int dot = 26, gap = 8;
};

// Loudness / peak / PA squash readout
class LoudnessMeter : public juce::Component,
                      public juce::SettableTooltipClient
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

    static constexpr int baseW = 1040, baseH = 420 + 390;   // the layout is designed at this size, then scaled

    // Used by the test app to draw a frame at a given point in the music.
    void renderFrameForTest (double beat, bool playing);
    void advanceForTest (float seconds) { scene.advance (seconds); }

private:
    void timerCallback() override;
    void syncFromParameters();
    void setChoice (const juce::String& paramId, int index);
    juce::Colour currentLightColour (double beat) const;

    VenueSimProcessor& proc;
    VenueLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 300 };

    // Everything lives in this panel, drawn at the design size and scaled to the window
    struct Content : juce::Component
    {
        std::function<void (juce::Graphics&)> painter;
        void paint (juce::Graphics& g) override { if (painter) painter (g); }
    };
    Content content;
    void paintPanel (juce::Graphics&);
    void layoutContent();
    juce::ComboBox sizeBox;
    juce::TextButton supportButton { "BUY ME A COFFEE" };
    bool constructed = false;

    VenueScene scene;
    juce::OwnedArray<juce::TextButton> venueButtons, positionButtons;
    juce::TextButton venueListen { "VENUE" }, studioListen { "STUDIO" };
    juce::TextButton levelMatch { "LEVEL MATCH" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> levelMatchAttach;
    ColourSwatches swatches;
    LoudnessMeter meter;

    juce::ComboBox showBox, strobeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> showAttach, strobeAttach;
    juce::Slider darkness, phones, flashes;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> darknessAttach, phonesAttach, flashesAttach;
    juce::ComboBox poleBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> poleAttach;
    bool checkModeShown = false, polesShown = true;

    juce::TextButton loadCrowd { "LOAD YOUR OWN..." }, builtInCrowd { "BUILT-IN" };
    juce::Label crowdFileLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    void setPosition (float distance, float side);

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    std::array<Knob, 4> knobs;

    // mixer
    juce::Slider musicFader, crowdFader;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> musicAttach, crowdAttach;
    juce::TextButton soloCrowd { "SOLO CROWD" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> soloAttach;
    juce::Label musicValue, crowdValue, darknessValue, cpuLabel;
    int cpuCounter = 0;

    // car route + animation quality
    juce::ComboBox routeBox, animBox, speedBox, streetBox, buildingBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> routeAttach, speedAttach, streetAttach, buildingAttach;
    int animMode = 0;          // 0 smooth (30 fps), 1 eco (15 fps), 2 off
    bool carShown = false;
    void setAnimMode (int mode);

    static constexpr float presetDistances[3] = { 0.1f, 0.5f, 0.9f };

    int shownVenue = -1;
    double idleBeat = 0.0, lastFrameMs = 0.0;
    float energy = 0.2f;

    static constexpr int sceneH = VenueScene::sceneHeight;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VenueSimEditor)
};
