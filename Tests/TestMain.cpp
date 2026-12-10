// Offline test: runs a schranz-ish loop through the venues, checks the
// transport stop, A/B and crowd loading, and saves pictures of the window.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <thread>

struct FakePlayHead : juce::AudioPlayHead
{
    bool playing = true;
    double ppq = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setIsPlaying (playing);
        info.setBpm (150.0);
        info.setPpqPosition (ppq);
        return info;
    }
};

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
        if (t > 4.0) break;
        const double tb = std::fmod (t, beat);
        const double phase = 2.0 * juce::MathConstants<double>::pi * (50.0 * tb + 120.0 / 30.0 * (1.0 - std::exp (-tb * 30.0)));
        const float kick = (float) (std::tanh (3.0 * std::sin (phase)) * std::exp (-tb * 6.0) * 0.6);
        const double th = std::fmod (t + beat / 2, beat);
        const float hat = (rnd.nextFloat() * 2.0f - 1.0f) * (float) std::exp (-th * 60.0) * 0.15f;
        b.setSample (0, i, kick + hat);
        b.setSample (1, i, kick + hat);
    }
    return b;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File out (argc > 1 ? argv[1] : "test_out");
    const juce::File crowdFile (argc > 2 ? argv[2] : "");
    out.createDirectory();

    const double sr = 48000.0;
    const int block = 512;
    VenueSimProcessor proc;
    FakePlayHead head;
    proc.setPlayHead (&head);
    proc.setPlayConfigDetails (2, 2, sr, block);
    proc.prepareToPlay (sr, block);
    std::printf ("default crowd file: %s -> using it: %s\n", VenueSimProcessor::defaultCrowdFile().getFullPathName().toRawUTF8(),
                 proc.isUsingDefaultCrowd() ? "yes" : "no");

    const auto loop = makeLoop (sr, 7.0);
    juce::WavAudioFormat wav;
    juce::MidiBuffer midi;

    auto run = [&] (juce::AudioBuffer<float>& buf)
    {
        juce::AudioBuffer<float> chunk (2, block);
        for (int pos = 0; pos < buf.getNumSamples(); pos += block)
        {
            const int n = juce::jmin (block, buf.getNumSamples() - pos);
            chunk.setSize (2, n, false, false, true);
            for (int ch = 0; ch < 2; ++ch) chunk.copyFrom (ch, 0, buf, ch, pos, n);
            proc.processBlock (chunk, midi);
            for (int ch = 0; ch < 2; ++ch) buf.copyFrom (ch, pos, chunk, ch, 0, n);
            head.ppq += n / sr * 150.0 / 60.0;
        }
    };
    auto settle = [&]
    {
        juce::AudioBuffer<float> silence (2, block);
        for (int i = 0; i < 200; ++i)
        {
            std::this_thread::sleep_for (std::chrono::milliseconds (5));
            silence.clear();
            proc.processBlock (silence, midi);
        }
    };
    auto save = [&] (const juce::AudioBuffer<float>& buf, const juce::String& name)
    {
        auto file = out.getChildFile (name);
        file.deleteFile();
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (file), sr, 2, 24, {}, 0));
        w->writeFromAudioSampleBuffer (buf, 0, buf.getNumSamples());
    };

    struct Case { int venue; float distance, side, crowd; };
    const Case cases[] = { { 0, 0.1f, 0, 0.6f }, { 0, 0.5f, 0, 0.6f }, { 0, 0.9f, 0, 0.6f }, { 0, 0.7f, -0.8f, 0.6f },
                           { 1, 0.5f, 0, 0.6f }, { 1, 0.9f, 0, 0.6f }, { 2, 0.5f, 0, 0.6f }, { 3, 0.5f, 0, 0.6f },
                           { 4, 0.1f, 0, 0.6f }, { 4, 0.9f, 0, 0.6f }, { 5, 0.5f, 0, 0.6f }, { 6, 0.5f, 0, 0.6f }, { 7, 0.5f, 0, 0.6f }, { 8, 0.5f, 0, 0.6f } };

    for (auto c : cases)
    {
        setParam (proc, "venue", (float) c.venue);
        setParam (proc, "distance", c.distance);
        setParam (proc, "side", c.side);
        setParam (proc, "crowd", c.crowd);
        proc.refreshImpulse (true);
        settle();

        juce::AudioBuffer<float> buf;
        buf.makeCopyOf (loop);
        run (buf);

        auto name = juce::String (venues[c.venue].id) + "_d" + juce::String (juce::roundToInt (c.distance * 100))
                  + "_s" + juce::String (juce::roundToInt (c.side * 100)) + ".wav";
        save (buf, name);
        const float l = buf.getRMSLevel (0, 0, (int) (4 * sr)), r = buf.getRMSLevel (1, 0, (int) (4 * sr));
        std::printf ("%-26s peak %.2f  L/R %.2f  tail rms %.4f\n", name.toRawUTF8(), buf.getMagnitude (0, buf.getNumSamples()),
                     r > 0 ? l / r : 0.0f, buf.getRMSLevel (0, (int) (4.5 * sr), (int) (1.5 * sr)));
    }

    // Transport stop: play, then stop. Output should be silent within ~0.2 s
    {
        setParam (proc, "venue", 0.0f);
        setParam (proc, "distance", 0.9f);
        setParam (proc, "crowdNoise", 1.0f);
        proc.refreshImpulse (true);
        settle();
        juce::AudioBuffer<float> buf;
        buf.makeCopyOf (loop);
        buf.setSize (2, (int) (4 * sr), true);
        run (buf);                                      // playing, 4 s
        head.playing = false;
        juce::AudioBuffer<float> after (2, (int) (2 * sr));
        after.clear();
        run (after);                                    // stopped: silence in
        const int at200 = (int) (0.2 * sr);
        std::printf ("after stop: rms first 0.2 s %.5f, after 0.2 s %.7f (should be 0)\n",
                     after.getRMSLevel (0, 0, at200), after.getRMSLevel (0, at200, after.getNumSamples() - at200));
        save (after, "after_stop.wav");
        head.playing = true;
        setParam (proc, "crowdNoise", 0.3f);
    }

    // A/B: studio mode gives back the input exactly
    {
        setParam (proc, "listen", 1.0f);
        settle();
        juce::AudioBuffer<float> buf;
        buf.makeCopyOf (loop);
        run (buf);
        double err = 0.0;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < buf.getNumSamples(); ++i)
                err = juce::jmax (err, (double) std::abs (buf.getSample (ch, i) - loop.getSample (ch, i)));
        std::printf ("studio mode max diff from input: %.6f\n", err);
        setParam (proc, "listen", 0.0f);
    }

    // Your own crowd recording
    if (crowdFile.existsAsFile())
    {
        const bool ok = proc.loadCrowdFile (crowdFile);
        setParam (proc, "venue", 0.0f);
        setParam (proc, "distance", 0.5f);
        setParam (proc, "crowdNoise", 0.5f);
        proc.refreshImpulse (true);
        settle();
        juce::AudioBuffer<float> buf (2, (int) (6 * sr));
        buf.clear();
        run (buf);
        save (buf, "own_crowd_in_warehouse.wav");
        std::printf ("crowd file loaded %s (%s), rms in room %.4f\n", ok ? "OK" : "FAILED",
                     proc.getCrowdFileName().toRawUTF8(), buf.getRMSLevel (0, 0, buf.getNumSamples()));
        setParam (proc, "crowdNoise", 0.3f);
    }

    // Mixer: solo crowd = same output with or without music; music fader survives level matching
    {
        setParam (proc, "venue", 0.0f);
        setParam (proc, "distance", 0.5f);
        setParam (proc, "crowdNoise", 0.5f);
        proc.clearCrowdFile();
        auto loudness = [&] (float musicDb, bool solo, bool withMusic)
        {
            setParam (proc, "musicLevel", musicDb);
            setParam (proc, "crowdSolo", solo ? 1.0f : 0.0f);
            settle();
            juce::AudioBuffer<float> warm;
            warm.makeCopyOf (loop);
            warm.setSize (2, (int) (4 * sr), true);
            if (! withMusic) warm.clear();
            run (warm);
            juce::AudioBuffer<float> buf;
            buf.makeCopyOf (warm);
            if (withMusic) { buf.makeCopyOf (loop); buf.setSize (2, (int) (4 * sr), true); }
            run (buf);
            const float r = buf.getRMSLevel (0, 0, buf.getNumSamples());
            return juce::Decibels::gainToDecibels (r);
        };
        const float full = loudness (0.0f, false, true);
        const float minus12 = loudness (-12.0f, false, true);
        const float soloWith = loudness (0.0f, true, true);
        const float soloWithout = loudness (0.0f, true, false);
        std::printf ("mixer: music 0 dB %.1f dB, music -12 dB %.1f dB (drop %.1f), solo crowd with music %.1f dB / without %.1f dB\n",
                     full, minus12, full - minus12, soloWith, soloWithout);
        setParam (proc, "musicLevel", 0.0f);
        setParam (proc, "crowdSolo", 0.0f);
        setParam (proc, "crowdNoise", 0.3f);
    }

    // CPU: how long 60 s of audio takes to process
    for (int withFile = 0; withFile < 2; ++withFile)
    {
        if (withFile && crowdFile.existsAsFile()) proc.loadCrowdFile (crowdFile);
        setParam (proc, "venue", 0.0f);
        setParam (proc, "distance", 0.9f);
        proc.refreshImpulse (true);
        settle();
        juce::AudioBuffer<float> chunk (2, block);
        const int blocks = (int) (60.0 * sr / block);
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        for (int b = 0; b < blocks; ++b)
        {
            for (int ch = 0; ch < 2; ++ch) chunk.copyFrom (ch, 0, loop, ch, (b * block) % (int) (4 * sr), block);
            proc.processBlock (chunk, midi);
        }
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::printf ("CPU (%s): 60 s of audio in %.0f ms = %.1f%% of one core\n", withFile ? "own crowd file" : "built-in crowd",
                     ms, ms / 600.0);
    }
    proc.clearCrowdFile();

    std::printf ("meter: %.1f LUFS, peak %.1f dB, squash %.1f dB, match %.1f dB\n",
                 proc.meterLufs.load(), proc.meterPeakDb.load(), proc.meterSquashDb.load(), proc.meterMatchDb.load());

    // Plugin window snapshots
    juce::PNGImageFormat png;
    struct Shot { int venue; float distance, side; int colour, show, strobe; float darkness, crowd, phones, flashes; int poles; double beat; const char* tag; };
    const Shot shots[] = {
        { 5, 0.6f, 0.0f, 0, 0, 0, 0.0f, 0.9f, 0.5f, 0.4f, 1, 16.05, "depot_dark0" },
        { 5, 0.6f, 0.0f, 0, 0, 0, 0.5f, 0.9f, 0.5f, 0.4f, 1, 16.05, "depot_dark50" },
        { 5, 0.6f, 0.0f, 0, 0, 0, 0.85f, 0.9f, 0.5f, 0.4f, 1, 16.05, "depot_dark85" },
        { 5, 0.6f, 0.0f, 0, 4, 2, 1.0f, 0.9f, 0.5f, 0.4f, 0, 16.03, "depot_dark100_colourstrobe" },
        { 7, 0.5f, 0.0f, 0, 0, 0, 0.3f, 0.6f, 0.3f, 0.2f, 0, 16.4, "car_city" },
        { 7, 0.5f, 0.0f, 0, 0, 0, 0.3f, 0.6f, 0.3f, 0.2f, 0, 16.4, "car_bridge" },
        { 7, 0.5f, 0.0f, 0, 0, 0, 0.3f, 0.6f, 0.3f, 0.2f, 0, 16.4, "car_day" },
        { 7, 0.5f, 0.0f, 0, 0, 0, 0.3f, 0.6f, 0.3f, 0.2f, 0, 16.4, "car_evening" },
        { 3, 0.5f, 0.0f, 0, 0, 0, 0.0f, 0.8f, 0.4f, 0.0f, 0, 16.1, "festival_day" },
        { 3, 0.5f, 0.0f, 0, 0, 0, 0.0f, 0.8f, 0.4f, 0.2f, 0, 16.1, "festival_evening" } };
    proc.hostBpm = 150.0;
    for (auto s : shots)
    {
        setParam (proc, "venue", (float) s.venue);
        setParam (proc, "distance", s.distance);
        setParam (proc, "side", s.side);
        setParam (proc, "lightColour", (float) s.colour);
        setParam (proc, "lightShow", (float) s.show);
        setParam (proc, "strobeMode", (float) s.strobe);
        setParam (proc, "darkness", s.darkness);
        setParam (proc, "crowd", s.crowd);
        setParam (proc, "phones", s.phones);
        setParam (proc, "flashes", s.flashes);
        setParam (proc, "poleLights", (float) s.poles);
        setParam (proc, "carRoute", juce::String (s.tag) == "car_bridge" ? 1.0f : 0.0f);
        const juce::String tagS (s.tag);
        setParam (proc, "timeOfDay", tagS.endsWith ("_day") ? 0.0f : tagS.endsWith ("_evening") ? 1.0f : 2.0f);
        setParam (proc, "streetLights", tagS == "car_bridge" ? 3.0f : tagS == "car_city" ? 2.0f : 0.0f);
        setParam (proc, "buildingLights", tagS == "car_city" ? 4.0f : 0.0f);
        setParam (proc, "lightColour", juce::String (s.tag).startsWith ("car") ? 5.0f : (float) s.colour);
        setParam (proc, "listen", 0.0f);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        auto* e = dynamic_cast<VenueSimEditor*> (ed.get());
        e->renderFrameForTest (s.beat, true);
        e->advanceForTest (3.0f);   // let the walkers move a bit
        e->renderFrameForTest (s.beat, true);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = out.getChildFile (juce::String ("gui_") + s.tag + ".png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        png.writeImageToStream (img, os);
    }

    // How long one animation frame takes to draw (should be well under 33 ms)
    for (int show = 0; show < numLightShows; ++show)
    {
        setParam (proc, "venue", show == 4 ? 7.0f : 5.0f);   // last run: car drive
        setParam (proc, "crowd", 1.0f);
        setParam (proc, "phones", 1.0f);
        setParam (proc, "flashes", 1.0f);
        setParam (proc, "lightShow", (float) show);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        auto* e = dynamic_cast<VenueSimEditor*> (ed.get());
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < 20; ++i)
        {
            e->renderFrameForTest (16.0 + i * 0.083, true);
            juce::Image img (juce::Image::ARGB, ed->getWidth(), ed->getHeight(), true);
            juce::Graphics g (img);
            ed->paintEntireComponent (g, true);
        }
        std::printf ("frame draw time (%s): %.1f ms\n", show == 4 ? "car drive" : lightShowNames[show], (juce::Time::getMillisecondCounterHiRes() - t0) / 20.0);
    }
    // Resized window (125%) and small (75%)
    for (float sc : { 0.75f, 1.25f })
    {
        setParam (proc, "venue", 5.0f);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (juce::roundToInt (1040 * sc), juce::roundToInt (810 * sc));
        dynamic_cast<VenueSimEditor*> (ed.get())->renderFrameForTest (16.05, true);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        auto f = out.getChildFile ("gui_scale_" + juce::String (juce::roundToInt (sc * 100)) + ".png");
        f.deleteFile();
        juce::FileOutputStream os (f);
        png.writeImageToStream (img, os);
        std::printf ("window at %d%%: %d x %d\n", juce::roundToInt (sc * 100), img.getWidth(), img.getHeight());
    }

    // Phones cost: frame time with no phones vs all phones + flashes
    for (float ph : { 0.0f, 0.5f, 1.0f })
    {
        setParam (proc, "venue", 5.0f);
        setParam (proc, "crowd", 1.0f);
        setParam (proc, "lightShow", 0.0f);
        setParam (proc, "phones", ph);
        setParam (proc, "flashes", ph);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        auto* e = dynamic_cast<VenueSimEditor*> (ed.get());
        juce::Image img (juce::Image::ARGB, ed->getWidth(), ed->getHeight(), true);
        const double t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < 20; ++i)
        {
            e->renderFrameForTest (16.0 + i * 0.083, true);
            e->advanceForTest (0.033f);
            juce::Graphics g (img);
            ed->paintEntireComponent (g, true);
        }
        std::printf ("phones %3d%%: frame %.1f ms\n", juce::roundToInt (ph * 100), (juce::Time::getMillisecondCounterHiRes() - t0) / 20.0);
    }
    std::printf ("done\n");
    proc.setPlayHead (nullptr);
    return 0;
}
