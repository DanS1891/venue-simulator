// Offline test: runs a schranz-ish test loop through every venue/position,
// writes the audio out, and saves a picture of the plugin window per venue.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <thread>

static void setParam (VenueSimProcessor& p, const char* id, float value)
{
    auto* param = p.apvts.getParameter (id);
    param->setValueNotifyingHost (param->convertTo0to1 (value));
}

static juce::AudioBuffer<float> makeLoop (double sr, double secs)
{
    const int n = (int) (sr * secs);
    juce::AudioBuffer<float> b (2, n);
    b.clear();
    const double beat = 60.0 / 150.0;
    juce::Random rnd (1);
    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr;
        if (t > 4.0) break;                       // stop after 4 s to hear the tail
        const double tb = std::fmod (t, beat);
        const double f = 50.0 + 120.0 * std::exp (-tb * 30.0);
        double phase = 2.0 * juce::MathConstants<double>::pi * (50.0 * tb + 120.0 / 30.0 * (1.0 - std::exp (-tb * 30.0)));
        float kick = (float) (std::tanh (3.0 * std::sin (phase)) * std::exp (-tb * 6.0) * 0.6);
        juce::ignoreUnused (f);
        const double th = std::fmod (t + beat / 2, beat);
        float hat = (rnd.nextFloat() * 2.0f - 1.0f) * (float) std::exp (-th * 60.0) * 0.15f;
        b.setSample (0, i, kick + hat);
        b.setSample (1, i, kick + hat);
    }
    return b;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File out (argc > 1 ? argv[1] : "test_out");
    out.createDirectory();

    const double sr = 48000.0;
    const int block = 512;
    VenueSimProcessor proc;
    proc.setPlayConfigDetails (2, 2, sr, block);
    proc.prepareToPlay (sr, block);

    const auto loop = makeLoop (sr, 7.0);
    juce::WavAudioFormat wav;
    juce::MidiBuffer midi;

    struct Case { int venue, position; float crowd; };
    const Case cases[] = { { 0, 1, 0.6f }, { 0, 2, 0.6f }, { 0, 0, 0.6f }, { 0, 1, 0.0f }, { 0, 1, 1.0f },
                           { 1, 1, 0.6f }, { 2, 1, 0.6f }, { 3, 1, 0.6f } };

    for (auto c : cases)
    {
        setParam (proc, "venue", (float) c.venue);
        setParam (proc, "position", (float) c.position);
        setParam (proc, "crowd", c.crowd);
        proc.refreshImpulse (true);

        // Let the convolution swap in the new room (it loads on a background thread).
        juce::AudioBuffer<float> silence (2, block);
        for (int i = 0; i < 200; ++i)
        {
            std::this_thread::sleep_for (std::chrono::milliseconds (5));
            silence.clear();
            proc.processBlock (silence, midi);
        }

        juce::AudioBuffer<float> buf;
        buf.makeCopyOf (loop);
        juce::AudioBuffer<float> chunk (2, block);
        for (int pos = 0; pos < buf.getNumSamples(); pos += block)
        {
            const int n = juce::jmin (block, buf.getNumSamples() - pos);
            chunk.setSize (2, n, false, false, true);
            for (int ch = 0; ch < 2; ++ch) chunk.copyFrom (ch, 0, buf, ch, pos, n);
            proc.processBlock (chunk, midi);
            for (int ch = 0; ch < 2; ++ch) buf.copyFrom (ch, pos, chunk, ch, 0, n);
        }

        auto name = juce::String (venues[c.venue].id) + "_" + positionIds[c.position]
                  + "_crowd" + juce::String (juce::roundToInt (c.crowd * 100)) + ".wav";
        auto file = out.getChildFile (name);
        file.deleteFile();
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (file), sr, 2, 24, {}, 0));
        w->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());

        std::printf ("%s peak %.2f  tail(4.5-6s) rms %.4f\n", name.toRawUTF8(), buf.getMagnitude (0, buf.getNumSamples()),
                     buf.getRMSLevel (0, (int) (4.5 * sr), (int) (1.5 * sr)));
    }

    // Plugin window snapshots
    juce::PNGImageFormat png;
    for (int v = 0; v < numVenues; ++v)
    {
        setParam (proc, "venue", (float) v);
        setParam (proc, "position", (float) (v % 3));
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = out.getChildFile (juce::String ("gui_") + venues[v].id + ".png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        png.writeImageToStream (img, os);
    }
    std::printf ("done\n");
    return 0;
}
