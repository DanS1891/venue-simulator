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
                           { 1, 1, 0.6f }, { 2, 1, 0.6f }, { 3, 1, 0.6f }, { 4, 1, 0.6f }, { 5, 1, 0.6f }, { 6, 1, 0.6f } };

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

    // A/B: studio mode should give back the input exactly (output knob at 0 dB)
    {
        setParam (proc, "listen", 1.0f);
        juce::AudioBuffer<float> chunk (2, block);
        for (int i = 0; i < 40; ++i) { chunk.clear(); proc.processBlock (chunk, midi); }
        double err = 0.0;
        for (int pos = 0; pos + block <= 48000; pos += block)
        {
            for (int ch = 0; ch < 2; ++ch) chunk.copyFrom (ch, 0, loop, ch, pos, block);
            proc.processBlock (chunk, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < block; ++i)
                    err = juce::jmax (err, (double) std::abs (chunk.getSample (ch, i) - loop.getSample (ch, pos + i)));
        }
        std::printf ("studio mode max diff from input: %.6f\n", err);
        setParam (proc, "listen", 0.0f);
    }
    std::printf ("meter: %.1f LUFS, peak %.1f dB, squash %.1f dB, match %.1f dB\n",
                 proc.meterLufs.load(), proc.meterPeakDb.load(), proc.meterSquashDb.load(), proc.meterMatchDb.load());

    // Plugin window snapshots
    juce::PNGImageFormat png;
    struct Shot { int venue, position, colour; float crowd; bool strobe, studio; double beat; };
    const Shot shots[] = { { 0, 1, 0, 0.6f, false, false, 16.05 }, { 0, 2, 3, 1.0f, false, false, 16.5 },
                           { 1, 0, 7, 0.6f, true, false, 17.02 }, { 2, 1, 0, 0.9f, false, false, 18.3 },
                           { 3, 1, 8, 0.8f, false, false, 21.1 }, { 3, 1, 0, 0.2f, false, true, 22.0 },
                           { 4, 1, 0, 0.6f, false, false, 16.1 }, { 5, 1, 0, 0.6f, false, false, 16.1 },
                           { 6, 1, 0, 0.6f, false, false, 16.1 } };
    proc.hostBpm = 150.0;
    int idx = 0;
    for (auto s : shots)
    {
        setParam (proc, "venue", (float) s.venue);
        setParam (proc, "position", (float) s.position);
        setParam (proc, "lightColour", (float) s.colour);
        setParam (proc, "crowd", s.crowd);
        setParam (proc, "strobe", s.strobe ? 1.0f : 0.0f);
        setParam (proc, "listen", s.studio ? 1.0f : 0.0f);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        dynamic_cast<VenueSimEditor*> (ed.get())->renderFrameForTest (s.beat, true);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = out.getChildFile ("gui_" + juce::String (idx++) + "_" + venues[s.venue].id + ".png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        png.writeImageToStream (img, os);
    }

    // Animation timing: how long one frame takes to draw (needs to be well under 33 ms)
    {
        setParam (proc, "venue", 0.0f);
        setParam (proc, "crowd", 1.0f);
        setParam (proc, "listen", 0.0f);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        auto* e = dynamic_cast<VenueSimEditor*> (ed.get());
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < 30; ++i)
        {
            e->renderFrameForTest (16.0 + i * 0.083, true);
            juce::Image img (juce::Image::ARGB, ed->getWidth(), ed->getHeight(), true);
            juce::Graphics g (img);
            ed->paintEntireComponent (g, true);
        }
        std::printf ("frame draw time: %.1f ms\n", (juce::Time::getMillisecondCounterHiRes() - t0) / 30.0);
    }
    std::printf ("done\n");
    return 0;
}
