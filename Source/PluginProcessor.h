#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include "VenueData.h"
#include "CrowdNoise.h"

class VenueSimProcessor : public juce::AudioProcessor,
                          private juce::Timer
{
public:
    VenueSimProcessor();
    ~VenueSimProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Venue Simulator"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    int getVenue() const    { return juce::jlimit (0, numVenues - 1, (int) venueParam->load()); }
    int getPosition() const { return juce::jlimit (0, numPositions - 1, (int) positionParam->load()); }

    // Loads the room sound for the current venue/position/crowd if anything changed.
    void refreshImpulse (bool force = false);

    juce::AudioProcessorValueTreeState apvts;

    // Tempo from Ableton, for the light show and crowd
    std::atomic<double> hostBpm { 150.0 }, hostPpq { 0.0 }, hostTimeMs { 0.0 };
    std::atomic<bool> hostPlaying { false };

    // Meter readings for the plugin window
    std::atomic<float> meterLufs { -70.0f }, meterPeakDb { -70.0f }, meterSquashDb { 0.0f },
                       meterMatchDb { 0.0f }, meterLevel { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override { refreshImpulse(); }
    void updateFilters (int venue, float crowd);

    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>,
                                                  juce::dsp::IIR::Coefficients<float>>;

    // K-weighted loudness (roughly ITU BS.1770) of a block, summed over channels.
    struct LoudnessMeter
    {
        Filter shelf, highPass;
        juce::AudioBuffer<float> scratch;
        void prepare (const juce::dsp::ProcessSpec& spec);
        double blockMeanSquare (const juce::AudioBuffer<float>& src, int chans, int n);
    };

    struct Impulse { juce::AudioBuffer<float> buffer; double sampleRate = 48000.0; };
    std::array<Impulse, numVenues * numPositions> impulses;

    juce::dsp::Convolution room { juce::dsp::Convolution::NonUniform { 1024 } };
    Filter hp1, hp2, lowShelf, midBell, highShelf, lp1, lp2, crowdAbsorb;
    CrowdNoise crowdNoise;
    juce::dsp::Limiter<float> safetyLimiter;
    LoudnessMeter dryMeter, wetMeter, outMeter;

    juce::AudioBuffer<float> dry;
    juce::SmoothedValue<float> driveSmooth, mixSmooth, outSmooth, listenSmooth, matchSmooth, widthSmooth;
    double currentRate = 48000.0;
    double dryMs = 0.0, wetMs = 0.0, outMsShort = 0.0, squashEma = 0.0, peakEma = -70.0;

    int loadedVenue = -1, loadedPosition = -1;
    float loadedCrowd = -1.0f;
    int filterVenue = -1;
    float filterCrowd = -1.0f;

    std::atomic<float>* venueParam = nullptr;
    std::atomic<float>* positionParam = nullptr;
    std::atomic<float>* crowdParam = nullptr;
    std::atomic<float>* crowdNoiseParam = nullptr;
    std::atomic<float>* driveParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* outputParam = nullptr;
    std::atomic<float>* listenParam = nullptr;
    std::atomic<float>* levelMatchParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VenueSimProcessor)
};
