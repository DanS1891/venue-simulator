#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <BinaryData.h>

VenueSimProcessor::VenueSimProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VenueSim", createLayout())
{
    venueParam    = apvts.getRawParameterValue ("venue");
    positionParam = apvts.getRawParameterValue ("position");
    crowdParam    = apvts.getRawParameterValue ("crowd");
    driveParam    = apvts.getRawParameterValue ("drive");
    mixParam      = apvts.getRawParameterValue ("mix");
    outputParam   = apvts.getRawParameterValue ("output");

    // Decode the 12 built-in room recordings (impulse responses) once.
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    for (int v = 0; v < numVenues; ++v)
    {
        for (int p = 0; p < numPositions; ++p)
        {
            auto resName = juce::String (venues[v].id) + "_" + positionIds[p] + "_wav";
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

    const StringArray venueNames { "Concrete Warehouse", "Industrial Hall", "Basement Club", "Festival Main Stage" };
    const StringArray positionLabels { "Front", "Middle", "Back" };

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "venue", 1 }, "Venue", venueNames, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "position", 1 }, "Position", positionLabels, 1));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "crowd", 1 }, "Crowd",
                    NormalisableRange<float> (0.0f, 1.0f), 0.6f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (
                        [] (float x, int) { return String (roundToInt (x * 100)) + "%"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "drive", 1 }, "PA Drive",
                    NormalisableRange<float> (0.0f, 1.0f), 0.3f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (
                        [] (float x, int) { return String (roundToInt (x * 100)) + "%"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
                    NormalisableRange<float> (0.0f, 1.0f), 1.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (
                        [] (float x, int) { return String (roundToInt (x * 100)) + "%"; })));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "output", 1 }, "Output",
                    NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
                    AudioParameterFloatAttributes().withStringFromValueFunction (
                        [] (float x, int) { return String (x, 1) + " dB"; })));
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
    paLow.prepare (spec);
    paMid.prepare (spec);
    paHigh.prepare (spec);
    crowdAbsorb.prepare (spec);

    dry.setSize (2, samplesPerBlock);

    driveSmooth.reset (sampleRate, 0.05);
    mixSmooth.reset (sampleRate, 0.05);
    outSmooth.reset (sampleRate, 0.05);
    driveSmooth.setCurrentAndTargetValue (driveParam->load());
    mixSmooth.setCurrentAndTargetValue (mixParam->load());
    outSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));

    filterVenue = -1;
    updateFilters (getVenue(), crowdParam->load());
    refreshImpulse (true);
}

void VenueSimProcessor::updateFilters (int venue, float crowd)
{
    using C = juce::dsp::IIR::Coefficients<float>;
    const auto& v = venues[venue];
    const float sr = (float) currentRate;

    // What a big PA does: more sub, scooped low mids, a bit of top-end sparkle.
    *paLow.state  = *C::makeLowShelf  (sr, 70.0f,   0.7f, juce::Decibels::decibelsToGain (v.subBoostDb));
    *paMid.state  = *C::makePeakFilter (sr, 350.0f, 0.7f, juce::Decibels::decibelsToGain (-2.0f));
    *paHigh.state = *C::makeHighShelf (sr, 8000.0f, 0.7f, juce::Decibels::decibelsToGain (1.5f));

    // A packed crowd soaks up the highs (0 dB empty, about -5 dB rammed).
    *crowdAbsorb.state = *C::makeHighShelf (sr, 4000.0f, 0.6f, juce::Decibels::decibelsToGain (-5.0f * crowd));

    filterVenue = venue;
    filterCrowd = crowd;
}

void VenueSimProcessor::refreshImpulse (bool force)
{
    const int v = getVenue();
    const int p = getPosition();
    const float crowd = crowdParam->load();

    if (! force && v == loadedVenue && p == loadedPosition && std::abs (crowd - loadedCrowd) < 0.02f)
        return;

    const auto& src = impulses[(size_t) (v * numPositions + p)];
    if (src.buffer.getNumSamples() == 0)
        return;

    juce::AudioBuffer<float> ir;
    ir.makeCopyOf (src.buffer);

    // The built-in IRs assume a fairly full room. An empty room rings on longer,
    // a rammed one dies away faster: reshape the tail to match the Crowd knob.
    const float designedScale = 0.88f;                // the IRs as made
    const float scale = 1.0f - 0.3f * crowd;          // empty 1.0x ... rammed 0.7x
    const float rt = venues[v].midReverbSecs;
    const double k = 6.91 / rt * (designedScale / scale - 1.0);
    const int onset = (int) (0.02 * src.sampleRate);
    const int n = ir.getNumSamples();
    const int fade = (int) (0.05 * src.sampleRate);

    auto energy = [] (const juce::AudioBuffer<float>& b)
    {
        double e = 0.0;
        for (int ch = 0; ch < b.getNumChannels(); ++ch)
            for (int i = 0; i < b.getNumSamples(); ++i)
                e += (double) b.getSample (ch, i) * b.getSample (ch, i);
        return e;
    };
    const double energyBefore = energy (ir);

    for (int ch = 0; ch < ir.getNumChannels(); ++ch)
    {
        auto* d = ir.getWritePointer (ch);
        for (int i = onset; i < n; ++i)
        {
            const double t = (i - onset) / src.sampleRate;
            d[i] *= (float) std::exp (-k * t);
        }
        for (int i = 0; i < fade && i < n; ++i)
            d[n - 1 - i] *= (float) i / (float) fade;
    }

    // Keep the loudness the same whatever the crowd setting, so you compare
    // the character of the room rather than its volume. -8 dB headroom on top.
    const double energyAfter = energy (ir);
    if (energyAfter > 0.0)
        ir.applyGain ((float) (std::sqrt (energyBefore / energyAfter) * 0.4));

    room.loadImpulseResponse (std::move (ir), src.sampleRate,
                              juce::dsp::Convolution::Stereo::yes,
                              juce::dsp::Convolution::Trim::no,
                              juce::dsp::Convolution::Normalise::no);

    loadedVenue = v;
    loadedPosition = p;
    loadedCrowd = crowd;
}

void VenueSimProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int chans = juce::jmin (2, buffer.getNumChannels());

    for (int ch = chans; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, n);

    const int venue = getVenue();
    const float crowd = crowdParam->load();
    if (venue != filterVenue || std::abs (crowd - filterCrowd) > 0.01f)
        updateFilters (venue, crowd);

    if (dry.getNumSamples() < n)
        dry.setSize (2, n, false, false, true);
    for (int ch = 0; ch < chans; ++ch)
        dry.copyFrom (ch, 0, buffer, ch, 0, n);

    juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), (size_t) chans, (size_t) n);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    // 1) The PA system
    paLow.process (ctx);
    paMid.process (ctx);
    paHigh.process (ctx);

    driveSmooth.setTargetValue (driveParam->load());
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

    // 2) The room
    room.process (ctx);

    // 3) The crowd
    crowdAbsorb.process (ctx);

    // 4) Mix and output level
    mixSmooth.setTargetValue (mixParam->load());
    outSmooth.setTargetValue (juce::Decibels::decibelsToGain (outputParam->load()));
    for (int i = 0; i < n; ++i)
    {
        const float m = mixSmooth.getNextValue();
        const float o = outSmooth.getNextValue();
        for (int ch = 0; ch < chans; ++ch)
        {
            auto* s = buffer.getWritePointer (ch);
            s[i] = (dry.getSample (ch, i) * (1.0f - m) + s[i] * m) * o;
        }
    }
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
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* VenueSimProcessor::createEditor()
{
    return new VenueSimEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VenueSimProcessor();
}
