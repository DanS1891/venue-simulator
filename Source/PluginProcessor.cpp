#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <BinaryData.h>

namespace
{
    // exponential moving average coefficient for a block of n samples
    double emaCoeff (int n, double sr, double tauSecs)
    {
        return 1.0 - std::exp (-(double) n / (tauSecs * sr));
    }
}

//==============================================================================
void VenueSimProcessor::LoudnessMeter::prepare (const juce::dsp::ProcessSpec& spec)
{
    using C = juce::dsp::IIR::Coefficients<float>;
    const float sr = (float) spec.sampleRate;
    *shelf.state = *C::makeHighShelf (sr, 1681.0f, 0.71f, juce::Decibels::decibelsToGain (4.0f));
    *highPass.state = *C::makeHighPass (sr, 38.0f, 0.5f);
    shelf.prepare (spec);
    highPass.prepare (spec);
    scratch.setSize ((int) spec.numChannels, (int) spec.maximumBlockSize);
}

double VenueSimProcessor::LoudnessMeter::blockMeanSquare (const juce::AudioBuffer<float>& src, int chans, int n)
{
    if (scratch.getNumSamples() < n)
        scratch.setSize (2, n, false, false, true);
    for (int ch = 0; ch < chans; ++ch)
        scratch.copyFrom (ch, 0, src, ch, 0, n);

    juce::dsp::AudioBlock<float> block (scratch.getArrayOfWritePointers(), (size_t) chans, (size_t) n);
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    shelf.process (ctx);
    highPass.process (ctx);

    double sum = 0.0;
    for (int ch = 0; ch < chans; ++ch)
    {
        const float* d = scratch.getReadPointer (ch);
        double s = 0.0;
        for (int i = 0; i < n; ++i)
            s += (double) d[i] * d[i];
        sum += s / juce::jmax (1, n);
    }
    return sum;
}

//==============================================================================
VenueSimProcessor::VenueSimProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VenueSim", createLayout())
{
    venueParam      = apvts.getRawParameterValue ("venue");
    distanceParam   = apvts.getRawParameterValue ("distance");
    sideParam       = apvts.getRawParameterValue ("side");
    crowdParam      = apvts.getRawParameterValue ("crowd");
    crowdNoiseParam = apvts.getRawParameterValue ("crowdNoise");
    driveParam      = apvts.getRawParameterValue ("drive");
    mixParam        = apvts.getRawParameterValue ("mix");
    outputParam     = apvts.getRawParameterValue ("output");
    listenParam     = apvts.getRawParameterValue ("listen");
    levelMatchParam = apvts.getRawParameterValue ("levelMatch");
    musicLevelParam = apvts.getRawParameterValue ("musicLevel");
    crowdSoloParam  = apvts.getRawParameterValue ("crowdSolo");

    // Decode the built-in room recordings (impulse responses) once.
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    for (int v = 0; v < numVenues; ++v)
    {
        for (int p = 0; p < numPositions; ++p)
        {
            auto resName = juce::String (venues[v].irId != nullptr ? venues[v].irId : venues[v].id) + "_" + positionIds[p] + "_wav";
            int size = 0;
            auto* data = BinaryData::getNamedResource (resName.toRawUTF8(), size);
            auto& imp = impulses[(size_t) (v * numPositions + p)];

            if (data == nullptr)
                continue;

            auto stream = std::make_unique<juce::MemoryInputStream> (data, (size_t) size, false);
            std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (std::move (stream)));

            if (reader == nullptr)
                continue;

            imp.sampleRate = reader->sampleRate;
            imp.buffer.setSize (2, (int) reader->lengthInSamples);
            reader->read (&imp.buffer, 0, (int) reader->lengthInSamples, 0, true, true);
        }
    }

    if (defaultCrowdFile().existsAsFile())
        loadCrowdFile (defaultCrowdFile());

    refreshImpulse (true);
    startTimerHz (10);
}

VenueSimProcessor::~VenueSimProcessor()
{
    stopTimer();
}

juce::AudioProcessorValueTreeState::ParameterLayout VenueSimProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    const StringArray venueNames { "Concrete Warehouse", "Industrial Hall", "Basement Club", "Festival Stage",
                                   "Derelict Bunker", "Depot (WHP)", "Phone", "Car", "Laptop" };
    StringArray showNames, strobeNames, poleNames;
    for (auto* n : lightShowNames) showNames.add (n);
    for (auto* n : poleModeNames) poleNames.add (n);
    for (auto* n : strobeModeNames) strobeNames.add (n);
    StringArray colourNames;
    for (auto* c : lightColourNames)
        colourNames.add (c);

    auto percent = AudioParameterFloatAttributes().withStringFromValueFunction (
        [] (float x, int) { return String (roundToInt (x * 100)) + "%"; });

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "venue", 1 }, "Venue", venueNames, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "distance", 1 }, "Distance From PA",
                    NormalisableRange<float> (0.0f, 1.0f), 0.5f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (
                        [] (float x, int) { return x < 0.25f ? String ("Front") : x < 0.75f ? String ("Middle") : String ("Back"); })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "side", 1 }, "Left / Right",
                    NormalisableRange<float> (-1.0f, 1.0f), 0.0f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "crowd", 1 }, "Crowd",
                    NormalisableRange<float> (0.0f, 1.0f), 0.6f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "musicLevel", 1 }, "Music Level",
                    NormalisableRange<float> (-40.0f, 6.0f, 0.1f, 2.5f), 0.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (
                        [] (float x, int) { return x <= -39.9f ? String ("Off") : String (x, 1) + " dB"; })));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "crowdSolo", 1 }, "Solo Crowd", false));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "crowdNoise", 1 }, "Crowd Level",
                    NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "drive", 1 }, "PA Drive",
                    NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
                    NormalisableRange<float> (0.0f, 1.0f), 1.0f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output",
                    NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (
                        [] (float x, int) { return String (x, 1) + " dB"; })));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "listen", 1 }, "Listen",
                    StringArray { "Venue", "Studio" }, 0));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "levelMatch", 1 }, "Level Match", true));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "lightColour", 1 }, "Light Colour", colourNames, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "lightShow", 1 }, "Light Show", showNames, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "strobeMode", 1 }, "Strobe", strobeNames, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "darkness", 1 }, "Darkness",
                    NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "phones", 1 }, "Phones",
                    NormalisableRange<float> (0.0f, 1.0f), 0.3f, percent));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "flashes", 1 }, "Camera Flashes",
                    NormalisableRange<float> (0.0f, 1.0f), 0.2f, percent));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "poleLights", 1 }, "Pillar Lights", poleNames, 3));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "carRoute", 1 }, "Car Route",
                    StringArray { "City", "Bridge", "Both" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "timeOfDay", 1 }, "Time Of Day",
                    StringArray { "Day", "Evening", "Night" }, 2));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "carSpeed", 1 }, "Car Speed",
                    StringArray { "Cruise", "Fast", "Flat out" }, 2));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "streetLights", 1 }, "Street Lights",
                    StringArray { "Steady", "Pulse", "Chase", "Strobe", "Colour" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "buildingLights", 1 }, "Building Lights",
                    StringArray { "Normal", "Pulse", "Wave", "Flicker", "Colour" }, 0));
    return layout;
}

bool VenueSimProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
}

void VenueSimProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentRate = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };

    room.prepare (spec);
    for (auto* f : { &hp1, &hp2, &lowShelf, &midBell, &highShelf, &lp1, &lp2, &crowdAbsorb })
        f->prepare (spec);
    dryMeter.prepare (spec);
    wetMeter.prepare (spec);
    outMeter.prepare (spec);
    crowdNoise.prepare (sampleRate);
    safetyLimiter.prepare (spec);
    safetyLimiter.setThreshold (-0.5f);
    safetyLimiter.setRelease (120.0f);

    dry.setSize (2, samplesPerBlock);

    for (auto* s : { &driveSmooth, &mixSmooth, &outSmooth, &listenSmooth, &widthSmooth, &balanceLSmooth, &balanceRSmooth })
        s->reset (sampleRate, 0.03);
    gateSmooth.reset (sampleRate, 0.12);
    gateSmooth.setCurrentAndTargetValue (1.0f);
    balanceLSmooth.setCurrentAndTargetValue (1.0f);
    balanceRSmooth.setCurrentAndTargetValue (1.0f);
    tailCleared = false;
    matchSmooth.reset (sampleRate, 0.4);
    musicSmooth.reset (sampleRate, 0.05);
    musicSmooth.setCurrentAndTargetValue (1.0f);
    musicPreMs = totalPreMs = 0.0;

    driveSmooth.setCurrentAndTargetValue (driveParam->load());
    mixSmooth.setCurrentAndTargetValue (mixParam->load());
    outSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));
    listenSmooth.setCurrentAndTargetValue (listenParam->load());
    matchSmooth.setCurrentAndTargetValue (1.0f);
    widthSmooth.setCurrentAndTargetValue (venues[getVenue()].width);
    dryMs = wetMs = outMsShort = 0.0;

    filterVenue = -1;
    updateFilters (getVenue(), crowdParam->load());
    refreshImpulse (true);
}

void VenueSimProcessor::updateFilters (int venue, float crowd)
{
    using C = juce::dsp::IIR::Coefficients<float>;
    const auto& v = venues[venue];
    const float sr = (float) currentRate;
    const float lp = juce::jmin (v.lpHz, sr * 0.45f);

    // The tone of the sound system (or the phone / car / laptop speaker)
    *hp1.state       = *C::makeHighPass (sr, v.hpHz, 0.54f);
    *hp2.state       = *C::makeHighPass (sr, v.hpHz, 1.31f);
    *lowShelf.state  = *C::makeLowShelf (sr, v.checkMode ? 90.0f : 70.0f, 0.7f, juce::Decibels::decibelsToGain (v.lowShelfDb));
    *midBell.state   = *C::makePeakFilter (sr, v.midHz, 0.8f, juce::Decibels::decibelsToGain (v.midDb));
    *highShelf.state = *C::makeHighShelf (sr, 8000.0f, 0.7f, juce::Decibels::decibelsToGain (v.highShelfDb));
    *lp1.state       = *C::makeLowPass (sr, lp, 0.54f);
    *lp2.state       = *C::makeLowPass (sr, lp, 1.31f);

    // A packed crowd soaks up the highs (0 dB empty, about -5 dB rammed).
    const float absorb = v.checkMode ? 0.0f : -5.0f * crowd;
    *crowdAbsorb.state = *C::makeHighShelf (sr, 4000.0f, 0.6f, juce::Decibels::decibelsToGain (absorb));

    filterVenue = venue;
    filterCrowd = crowd;
}

void VenueSimProcessor::refreshImpulse (bool force)
{
    const int v = getVenue();
    const bool check = venues[v].checkMode;
    const float distance = check ? 0.5f : getDistance();
    const float crowd = check ? 0.5f : crowdParam->load();

    if (! force && v == loadedVenue && std::abs (distance - loadedDistance) < 0.01f && std::abs (crowd - loadedCrowd) < 0.02f)
        return;

    // Blend the two nearest listening positions (front-middle or middle-back),
    // so dragging "you are here" moves smoothly through the room.
    int i0 = 1;
    float blend = 0.0f;
    if (! check)
    {
        i0 = distance < 0.5f ? 0 : 1;
        blend = distance < 0.5f ? distance / 0.5f : (distance - 0.5f) / 0.5f;
    }
    const auto& a = impulses[(size_t) (v * numPositions + i0)];
    const auto& b = impulses[(size_t) (v * numPositions + juce::jmin (i0 + 1, numPositions - 1))];
    if (a.buffer.getNumSamples() == 0)
        return;
    const bool useB = ! check && b.buffer.getNumSamples() > 0;
    const auto& src = a;

    juce::AudioBuffer<float> ir (2, juce::jmax (a.buffer.getNumSamples(), useB ? b.buffer.getNumSamples() : 0));
    ir.clear();
    for (int ch = 0; ch < 2; ++ch)
    {
        ir.addFrom (ch, 0, a.buffer, ch, 0, a.buffer.getNumSamples(), useB ? 1.0f - blend : 1.0f);
        if (useB)
            ir.addFrom (ch, 0, b.buffer, ch, 0, b.buffer.getNumSamples(), blend);
    }

    auto energy = [] (const juce::AudioBuffer<float>& buf)
    {
        double e = 0.0;
        for (int ch = 0; ch < buf.getNumChannels(); ++ch)
            for (int i = 0; i < buf.getNumSamples(); ++i)
                e += (double) buf.getSample (ch, i) * buf.getSample (ch, i);
        return e;
    };
    const double energyBefore = energy (ir);

    if (! check)
    {
        // The built-in IRs assume a fairly full room. An empty room rings on longer,
        // a rammed one dies away faster: reshape the tail to match the Crowd knob.
        const float designedScale = 0.88f;
        const float scale = 1.0f - 0.3f * crowd;
        const double k = 6.91 / venues[v].midReverbSecs * (designedScale / scale - 1.0);
        const int onset = (int) (0.02 * src.sampleRate);
        const int n = ir.getNumSamples();
        const int fade = (int) (0.05 * src.sampleRate);

        for (int ch = 0; ch < ir.getNumChannels(); ++ch)
        {
            auto* d = ir.getWritePointer (ch);
            for (int i = onset; i < n; ++i)
                d[i] *= (float) std::exp (-k * (i - onset) / src.sampleRate);
            for (int i = 0; i < fade && i < n; ++i)
                d[n - 1 - i] *= (float) i / (float) fade;
        }
    }

    // Keep left and right equally loud, so the kick sits dead centre
    // (the side-to-side balance comes from where you stand, not the room file).
    {
        double e[2] = { 0.0, 0.0 };
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < ir.getNumSamples(); ++i)
                e[ch] += (double) ir.getSample (ch, i) * ir.getSample (ch, i);
        if (e[0] > 0.0 && e[1] > 0.0)
        {
            const double avg = 0.5 * (e[0] + e[1]);
            ir.applyGain (0, 0, ir.getNumSamples(), (float) std::sqrt (avg / e[0]));
            ir.applyGain (1, 0, ir.getNumSamples(), (float) std::sqrt (avg / e[1]));
        }
    }

    // Same loudness whatever the crowd setting, with -8 dB headroom.
    const double energyAfter = energy (ir);
    if (energyAfter > 0.0)
        ir.applyGain ((float) (std::sqrt (energyBefore / energyAfter) * 0.4));

    room.loadImpulseResponse (std::move (ir), src.sampleRate,
                              juce::dsp::Convolution::Stereo::yes,
                              juce::dsp::Convolution::Trim::no,
                              juce::dsp::Convolution::Normalise::no);

    loadedVenue = v;
    loadedDistance = distance;
    loadedCrowd = crowd;
}

void VenueSimProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    // time how long the processing takes, compared with how long the block lasts
    const auto start = juce::Time::getHighResolutionTicks();
    processBlockInternal (buffer, midi);
    const double secs = juce::Time::highResolutionTicksToSeconds (juce::Time::getHighResolutionTicks() - start);
    const double budget = buffer.getNumSamples() / juce::jmax (1.0, currentRate);
    if (budget > 0.0)
        cpuAudio = (float) (cpuAudio.load() + (secs / budget - cpuAudio.load()) * 0.02);
}

void VenueSimProcessor::processBlockInternal (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int chans = juce::jmin (2, buffer.getNumChannels());
    if (n == 0 || chans < 2)
        return;

    for (int ch = chans; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, n);

    // Tempo and transport from Ableton
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm())
                hostBpm = *bpm;
            if (auto ppq = pos->getPpqPosition())
                hostPpq = *ppq;
            hostPlaying = pos->getIsPlaying();
            hostHasTransport = true;
            hostTimeMs = juce::Time::getMillisecondCounterHiRes();
        }
    }

    // When Ableton stops, the venue stops too: fade out the room tail and the
    // crowd, then clear them so nothing rings on. Your dry signal still passes.
    const bool stopped = hostHasTransport.load() && ! hostPlaying.load();
    gateSmooth.setTargetValue (stopped ? 0.0f : 1.0f);
    if (stopped && ! gateSmooth.isSmoothing() && gateSmooth.getCurrentValue() <= 0.0f)
    {
        if (! tailCleared)
        {
            room.reset();
            crowdNoise.reset();
            tailCleared = true;
        }
        buffer.applyGain (juce::Decibels::decibelsToGain (outputParam->load()));
        meterLufs = -70.0f;
        meterPeakDb = -70.0f;
        meterLevel = 0.0f;
        return;
    }
    tailCleared = false;

    const int venue = getVenue();
    const auto& v = venues[venue];
    const float crowd = crowdParam->load();
    if (venue != filterVenue || std::abs (crowd - filterCrowd) > 0.01f)
        updateFilters (venue, crowd);

    if (dry.getNumSamples() < n)
        dry.setSize (2, n, false, false, true);
    for (int ch = 0; ch < chans; ++ch)
        dry.copyFrom (ch, 0, buffer, ch, 0, n);

    const double sr = currentRate;
    dryMs += (dryMeter.blockMeanSquare (dry, chans, n) - dryMs) * emaCoeff (n, sr, 1.5);

    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) chans, (size_t) n);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    // 1) The sound system / speaker tone
    for (auto* f : { &hp1, &hp2, &lowShelf, &midBell, &highShelf, &lp1, &lp2 })
        f->process (ctx);

    // 2) PA drive, measuring how much it flattens the transients
    auto peakAndRms = [&] (float& peak, float& rms)
    {
        peak = 0.0f;
        double s = 0.0;
        for (int ch = 0; ch < chans; ++ch)
        {
            peak = juce::jmax (peak, buffer.getMagnitude (ch, 0, n));
            const float r = buffer.getRMSLevel (ch, 0, n);
            s += (double) r * r;
        }
        rms = (float) std::sqrt (s / chans);
    };
    float peakBefore, rmsBefore, peakAfter, rmsAfter;
    peakAndRms (peakBefore, rmsBefore);

    driveSmooth.setTargetValue (juce::jmin (1.0f, driveParam->load() + v.grit * (1.0f - driveParam->load())));
    for (int i = 0; i < n; ++i)
    {
        const float d = driveSmooth.getNextValue();
        const float g = 1.0f + 9.0f * d;
        const float comp = 1.0f / std::sqrt (g);
        for (int ch = 0; ch < chans; ++ch)
        {
            auto* s = buffer.getWritePointer (ch);
            const float x = s[i];
            s[i] = x + d * (std::tanh (g * x) * comp - x);
        }
    }

    peakAndRms (peakAfter, rmsAfter);
    if (rmsBefore > 1.0e-4f && rmsAfter > 1.0e-6f)
    {
        const double crestBefore = juce::Decibels::gainToDecibels (peakBefore / rmsBefore);
        const double crestAfter = juce::Decibels::gainToDecibels (peakAfter / rmsAfter);
        squashEma += (juce::jmax (0.0, crestBefore - crestAfter) - squashEma) * emaCoeff (n, sr, 0.5);
    }

    // 3) Mixer: music fader (and solo crowd), then the crowd, in the room
    const bool solo = crowdSoloParam->load() > 0.5f && ! v.checkMode;
    const float musicDb = musicLevelParam->load();
    musicSmooth.setTargetValue (v.checkMode ? 1.0f : (solo || musicDb <= -39.9f ? 0.0f : juce::Decibels::decibelsToGain (musicDb)));
    {
        // the fader is applied per sample in the mix stage too (for the dry blend); here it scales the music into the room
        juce::SmoothedValue<float> sm = musicSmooth;
        for (int i = 0; i < n; ++i)
        {
            const float gm = sm.getNextValue();
            for (int ch = 0; ch < chans; ++ch)
                buffer.getWritePointer (ch)[i] *= gm;
        }
    }
    auto blockMs = [&]
    {
        double sum = 0.0;
        for (int ch = 0; ch < chans; ++ch)
        {
            const float r = buffer.getRMSLevel (ch, 0, n);
            sum += (double) r * r;
        }
        return sum;
    };
    musicPreMs += (blockMs() - musicPreMs) * emaCoeff (n, sr, 1.5);

    if (! v.checkMode)
    {
        if (hasRecording.load())
            addRecording (buffer, n, crowdNoiseParam->load() * (0.25f + 0.75f * crowd) * 0.45f);
        else
            crowdNoise.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n,
                                crowdNoiseParam->load(), crowd);
    }

    totalPreMs += (blockMs() - totalPreMs) * emaCoeff (n, sr, 1.5);

    // 4) The room, and the bodies in it
    room.process (ctx);
    crowdAbsorb.process (ctx);

    // 5) Stereo width (phones are mono, laptops narrow, crowds smear it)
    //    Further back, the stereo image smears into the room. Off to one side,
    //    the nearer speaker stack is louder.
    const float distance = v.checkMode ? 0.5f : getDistance();
    const float sideAmt = v.checkMode ? 0.0f : getSide();
    widthSmooth.setTargetValue (v.width * (v.checkMode ? 1.0f : 1.0f - 0.45f * distance));
    balanceLSmooth.setTargetValue (1.0f - 0.45f * juce::jmax (0.0f, sideAmt));
    balanceRSmooth.setTargetValue (1.0f - 0.45f * juce::jmax (0.0f, -sideAmt));
    {
        auto* L = buffer.getWritePointer (0);
        auto* R = buffer.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            const float w = widthSmooth.getNextValue();
            const float mid = 0.5f * (L[i] + R[i]);
            const float side = 0.5f * (L[i] - R[i]) * w;
            L[i] = (mid + side) * balanceLSmooth.getNextValue();
            R[i] = (mid - side) * balanceRSmooth.getNextValue();
        }
    }

    // 6) Level match: make the venue as loud as your studio mix, so A/B is fair
    wetMs += (wetMeter.blockMeanSquare (buffer, chans, n) - wetMs) * emaCoeff (n, sr, 1.5);
    //    Only the music is matched: the crowd and the music fader sit on top of it.
    float matchTarget = 1.0f;
    const double musicGain2 = (double) musicSmooth.getTargetValue() * musicSmooth.getTargetValue();
    const double musicShare = totalPreMs > 1.0e-12 ? juce::jlimit (0.0, 1.0, musicPreMs / totalPreMs) : 1.0;
    const double wetMusicAtUnity = musicGain2 > 1.0e-4 ? wetMs * musicShare / musicGain2 : 0.0;
    if (levelMatchParam->load() > 0.5f && dryMs > 1.0e-7 && wetMusicAtUnity > 1.0e-9 && ! solo)
        matchTarget = (float) juce::jlimit (0.18, 5.6, std::sqrt (dryMs / wetMusicAtUnity));   // +/- 15 dB
    else if (levelMatchParam->load() > 0.5f)
        matchTarget = matchSmooth.getTargetValue();   // hold during silence / solo
    matchSmooth.setTargetValue (matchTarget);
    meterMatchDb = juce::Decibels::gainToDecibels (matchTarget);

    // 7) Apply the level match, then a safety limiter so the venue never clips
    for (int i = 0; i < n; ++i)
    {
        const float match = matchSmooth.getNextValue();
        for (int ch = 0; ch < chans; ++ch)
            buffer.getWritePointer (ch)[i] *= match;
    }
    safetyLimiter.process (ctx);

    // 8) Mix, A/B (Venue <-> Studio) and output level
    mixSmooth.setTargetValue (mixParam->load());
    listenSmooth.setTargetValue (listenParam->load() > 0.5f ? 1.0f : 0.0f);
    outSmooth.setTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));
    for (int i = 0; i < n; ++i)
    {
        const float m = mixSmooth.getNextValue();
        const float studio = listenSmooth.getNextValue();
        const float o = outSmooth.getNextValue();
        const float gate = gateSmooth.getNextValue();
        const float gm = musicSmooth.getNextValue();
        for (int ch = 0; ch < chans; ++ch)
        {
            auto* s = buffer.getWritePointer (ch);
            const float d = dry.getSample (ch, i);
            const float venueOut = (d * gm * (1.0f - m) + s[i] * m) * gate + d * (1.0f - gate);
            s[i] = (venueOut * (1.0f - studio) + d * studio) * o;
        }
    }

    // 9) Meters
    outMsShort += (outMeter.blockMeanSquare (buffer, chans, n) - outMsShort) * emaCoeff (n, sr, 1.5);
    meterLufs = (float) juce::jmax (-70.0, -0.691 + 10.0 * std::log10 (outMsShort + 1.0e-12));
    const double blockPeakDb = juce::Decibels::gainToDecibels (
        juce::jmax (buffer.getMagnitude (0, 0, n), buffer.getMagnitude (1, 0, n)), -70.0f);
    peakEma = blockPeakDb > peakEma ? blockPeakDb : peakEma + (blockPeakDb - peakEma) * emaCoeff (n, sr, 0.6);
    meterPeakDb = (float) peakEma;
    meterSquashDb = (float) squashEma;
    meterLevel = (float) juce::jlimit (0.0, 1.0, std::sqrt (outMsShort) * 3.0);
}

void VenueSimProcessor::addRecording (juce::AudioBuffer<float>& buffer, int n, float gain)
{
    const juce::SpinLock::ScopedTryLockType lock (recordingLock);
    if (! lock.isLocked() || recording == nullptr || recording->getNumSamples() < 2)
        return;

    const int len = recording->getNumSamples();
    const double step = recordingRate / currentRate;
    const float* srcL = recording->getReadPointer (0);
    const float* srcR = recording->getReadPointer (1);
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);

    for (int i = 0; i < n; ++i)
    {
        const int i0 = (int) recordingPos;
        const int i1 = (i0 + 1) % len;
        const float f = (float) (recordingPos - i0);
        L[i] += (srcL[i0] + (srcL[i1] - srcL[i0]) * f) * gain;
        R[i] += (srcR[i0] + (srcR[i1] - srcR[i0]) * f) * gain;
        recordingPos += step;
        if (recordingPos >= len)
            recordingPos -= len;
    }
}

bool VenueSimProcessor::loadCrowdFile (const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples < (juce::int64) (reader->sampleRate * 4.0))
        return false;

    const int len = (int) juce::jmin (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 180.0));
    auto fresh = std::make_unique<juce::AudioBuffer<float>> (2, len);
    reader->read (fresh.get(), 0, len, 0, true, reader->numChannels > 1);
    if (reader->numChannels == 1)
        fresh->copyFrom (1, 0, *fresh, 0, 0, len);

    // Make it loop smoothly: crossfade the last 1.5 s into the start
    const int xf = juce::jmin ((int) (reader->sampleRate * 1.5), len / 4);
    const int loopLen = len - xf;
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* d = fresh->getWritePointer (ch);
        for (int i = 0; i < xf; ++i)
        {
            const float t = (float) i / (float) xf * juce::MathConstants<float>::halfPi;
            d[i] = d[i] * std::sin (t) + d[loopLen + i] * std::cos (t);
        }
    }
    fresh->setSize (2, loopLen, true);

    // Level it to about -20 dBFS RMS
    double sum = 0.0;
    for (int ch = 0; ch < 2; ++ch)
    {
        const float r = fresh->getRMSLevel (ch, 0, loopLen);
        sum += (double) r * r;
    }
    const double rms = std::sqrt (sum / 2.0);
    if (rms > 1.0e-6)
        fresh->applyGain ((float) (0.1 / rms));

    {
        const juce::SpinLock::ScopedLockType lock (recordingLock);
        std::swap (recording, fresh);
        recordingRate = reader->sampleRate;
        recordingPos = 0.0;
    }
    hasRecording = true;
    recordingFile = file;
    apvts.state.setProperty ("crowdFile", file.getFullPathName(), nullptr);
    return true;   // the old buffer (in 'fresh') is freed here, off the audio thread
}

void VenueSimProcessor::clearCrowdFile()
{
    hasRecording = false;
    std::unique_ptr<juce::AudioBuffer<float>> old;
    {
        const juce::SpinLock::ScopedLockType lock (recordingLock);
        std::swap (recording, old);
    }
    recordingFile = juce::File();
    apvts.state.setProperty ("crowdFile", "builtin", nullptr);   // remembered: don't auto-load the default again
}

juce::String VenueSimProcessor::getCrowdFileName() const
{
    return hasRecording.load() ? recordingFile.getFileNameWithoutExtension() : juce::String();
}

void VenueSimProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void VenueSimProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            const juce::String path = apvts.state.getProperty ("crowdFile").toString();
            if (path == "builtin")
                clearCrowdFile();
            else if (path.isNotEmpty() && juce::File (path).existsAsFile())
                loadCrowdFile (juce::File (path));
            else if (defaultCrowdFile().existsAsFile())
                loadCrowdFile (defaultCrowdFile());
            else
                clearCrowdFile();
        }
}

juce::AudioProcessorEditor* VenueSimProcessor::createEditor()
{
    return new VenueSimEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VenueSimProcessor();
}
