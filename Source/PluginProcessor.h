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

    int getVenue() const      { return juce::jlimit (0, numVenues - 1, (int) venueParam->load()); }
    float getDistance() const { return juce::jlimit (0.0f, 1.0f, distanceParam->load()); }   // 0 front .. 1 back
    float getSide() const     { return juce::jlimit (-1.0f, 1.0f, sideParam->load()); }      // -1 left .. 1 right

    // Your own crowd recording (any length; up to 3 minutes is used, looped)
    bool loadCrowdFile (const juce::File& file);
    void clearCrowdFile();
    juce::String getCrowdFileName() const;
    bool isUsingDefaultCrowd() const { return hasRecording.load() && recordingFile == defaultCrowdFile(); }

    // Your default crowd: put an audio file here and it's used automatically
    // (Documents > Venue Simulator > Default Crowd.wav). It stays on your PC.
    static juce::File defaultCrowdFile()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("Venue Simulator").getChildFile ("Default Crowd.wav");
    }

    // Loads the room sound for the current venue/position/crowd if anything changed.
    void refreshImpulse (bool force = false);

    juce::AudioProcessorValueTreeState apvts;

    // Tempo from Ableton, for the light show and crowd
    std::atomic<double> hostBpm { 150.0 }, hostPpq { 0.0 }, hostTimeMs { 0.0 };
    std::atomic<bool> hostPlaying { false }, hostHasTransport { false };

    // Meter readings for the plugin window
    std::atomic<float> cpuAudio { 0.0f };     // share of the audio time budget this plugin uses (0..1)
    std::atomic<float> meterLufs { -70.0f }, meterPeakDb { -70.0f }, meterSquashDb { 0.0f },
                       meterMatchDb { 0.0f }, meterLevel { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override { refreshImpulse(); }
    void updateFilters (int venue, float crowd);
    void processBlockInternal (juce::AudioBuffer<float>&, juce::MidiBuffer&);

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

    std::unique_ptr<juce::AudioBuffer<float>> recording;
    double recordingRate = 48000.0, recordingPos = 0.0;
    juce::SpinLock recordingLock;
    std::atomic<bool> hasRecording { false };
    juce::File recordingFile;
    void addRecording (juce::AudioBuffer<float>& buffer, int n, float gain);
    LoudnessMeter dryMeter, wetMeter, outMeter;

    juce::AudioBuffer<float> dry;
    juce::SmoothedValue<float> driveSmooth, mixSmooth, outSmooth, listenSmooth, matchSmooth, widthSmooth,
                               balanceLSmooth, balanceRSmooth, gateSmooth;
    bool tailCleared = false;
    double currentRate = 48000.0;
    double dryMs = 0.0, wetMs = 0.0, outMsShort = 0.0, squashEma = 0.0, peakEma = -70.0;

    int loadedVenue = -1;
    float loadedDistance = -1.0f, loadedCrowd = -1.0f;
    int filterVenue = -1;
    float filterCrowd = -1.0f;

    std::atomic<float>* venueParam = nullptr;
    std::atomic<float>* distanceParam = nullptr;
    std::atomic<float>* sideParam = nullptr;
    std::atomic<float>* crowdParam = nullptr;
    std::atomic<float>* crowdNoiseParam = nullptr;
    std::atomic<float>* driveParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* outputParam = nullptr;
    std::atomic<float>* listenParam = nullptr;
    std::atomic<float>* levelMatchParam = nullptr;
    std::atomic<float>* musicLevelParam = nullptr;
    std::atomic<float>* crowdSoloParam = nullptr;
    juce::SmoothedValue<float> musicSmooth;
    double musicPreMs = 0.0, totalPreMs = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VenueSimProcessor)
};
