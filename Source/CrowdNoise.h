#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>

// Synthesised crowd: a roar (filtered noise that breathes), the odd swell when
// the crowd goes up, and whistles. Everything is generated, so there are no
// samples to license. It's added before the room so it sounds like it's in there.
class CrowdNoise
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const float centres[] = { 320.0f, 560.0f, 950.0f, 1600.0f, 2600.0f };
        const float gains[]   = { 1.0f, 0.9f, 0.75f, 0.5f, 0.3f };
        for (size_t i = 0; i < voices.size(); ++i)
        {
            auto c = juce::dsp::IIR::Coefficients<float>::makeBandPass (sr, centres[i], 1.1f);
            voices[i].bpL.coefficients = c;
            voices[i].bpR.coefficients = c;
            voices[i].bpL.reset();
            voices[i].bpR.reset();
            voices[i].gain = gains[i];
            voices[i].pan = 0.2f + 0.6f * rnd.nextFloat();
        }
        auto lp = juce::dsp::IIR::Coefficients<float>::makeLowPass (sr, 220.0f);
        rumbleL.coefficients = lp;
        rumbleR.coefficients = lp;
        ampSmooth = 1.0f - std::exp (-1.0f / (0.07f * (float) sr));
        swellAttack = 1.0f - std::exp (-1.0f / (0.9f * (float) sr));
        swellRelease = std::exp (-1.0f / (2.5f * (float) sr));
        swellCountdown = (int) (sr * 4.0);
    }

    // Silence everything at once (used when the transport stops).
    void reset()
    {
        for (auto& v : voices) { v.bpL.reset(); v.bpR.reset(); }
        rumbleL.reset();
        rumbleR.reset();
        for (auto& w : whistles) w.active = false;
        swell = swellTarget = 0.0f;
    }

    // Adds the crowd into L/R. level 0..1 (knob), density 0..1 (how full the room is).
    void process (float* L, float* R, int n, float level, float density)
    {
        if (level <= 0.0001f)
            return;

        const float out = level * (0.25f + 0.75f * density) * 0.11f;
        const float whistleRate = (0.08f + 0.5f * density) / (float) sr;

        for (int i = 0; i < n; ++i)
        {
            // occasional swell: the crowd going up
            if (--swellCountdown <= 0)
            {
                swellTarget = 0.6f + 0.8f * rnd.nextFloat();
                swellCountdown = (int) (sr * (5.0 + 10.0 * rnd.nextFloat()));
            }
            swellTarget *= swellRelease;
            swell += (swellTarget - swell) * swellAttack;
            const float roarGain = 0.55f + swell;

            float l = 0.0f, r = 0.0f;
            for (auto& v : voices)
            {
                if (--v.countdown <= 0)
                {
                    v.target = 0.25f + 0.75f * rnd.nextFloat();
                    v.countdown = (int) (sr * (0.04 + 0.18 * rnd.nextFloat()));
                }
                v.amp += (v.target - v.amp) * ampSmooth;
                const float a = v.amp * v.gain * roarGain;
                l += v.bpL.processSample (rnd.nextFloat() * 2.0f - 1.0f) * a * (1.0f - v.pan) * 2.0f;
                r += v.bpR.processSample (rnd.nextFloat() * 2.0f - 1.0f) * a * v.pan * 2.0f;
            }
            l += rumbleL.processSample (rnd.nextFloat() * 2.0f - 1.0f) * 0.6f * roarGain;
            r += rumbleR.processSample (rnd.nextFloat() * 2.0f - 1.0f) * 0.6f * roarGain;

            // whistles
            if (rnd.nextFloat() < whistleRate)
                startWhistle();
            for (auto& w : whistles)
            {
                if (! w.active)
                    continue;
                const float prog = (float) w.pos / (float) w.len;
                float f = w.twoTone ? (prog < 0.5f ? w.f0 : w.f1) : w.f0 + (w.f1 - w.f0) * prog;
                f += w.vibDepth * std::sin (juce::MathConstants<float>::twoPi * w.vibRate * (float) w.pos / (float) sr);
                w.phase += juce::MathConstants<double>::twoPi * f / sr;
                const float att = juce::jmin (1.0f, (float) w.pos / (0.015f * (float) sr));
                const float rel = juce::jmin (1.0f, (float) (w.len - w.pos) / (0.06f * (float) sr));
                const float s = (float) std::sin (w.phase) * w.amp * att * rel;
                l += s * (1.0f - w.pan) * 2.0f;
                r += s * w.pan * 2.0f;
                if (++w.pos >= w.len)
                    w.active = false;
            }

            L[i] += l * out;
            R[i] += r * out;
        }
    }

private:
    void startWhistle()
    {
        for (auto& w : whistles)
        {
            if (w.active)
                continue;
            w.active = true;
            w.pos = 0;
            w.phase = 0.0;
            w.twoTone = rnd.nextFloat() < 0.35f;
            w.f0 = 2100.0f + 1300.0f * rnd.nextFloat();
            w.f1 = w.twoTone ? w.f0 * (rnd.nextBool() ? 0.8f : 1.2f)
                             : w.f0 + (rnd.nextFloat() * 2.0f - 1.0f) * 500.0f;
            w.len = (int) (sr * (0.25 + 0.7 * rnd.nextFloat()));
            w.pan = 0.1f + 0.8f * rnd.nextFloat();
            w.amp = 0.12f + 0.2f * rnd.nextFloat();
            w.vibRate = 4.0f + 4.0f * rnd.nextFloat();
            w.vibDepth = 10.0f + 40.0f * rnd.nextFloat();
            return;
        }
    }

    struct Voice
    {
        juce::dsp::IIR::Filter<float> bpL, bpR;
        float amp = 0.5f, target = 0.5f, gain = 1.0f, pan = 0.5f;
        int countdown = 0;
    };
    struct Whistle
    {
        bool active = false, twoTone = false;
        double phase = 0.0;
        float f0 = 2500.0f, f1 = 2500.0f, pan = 0.5f, amp = 0.2f, vibRate = 5.0f, vibDepth = 20.0f;
        int len = 1, pos = 0;
    };

    double sr = 48000.0;
    juce::Random rnd { 1234 };
    std::array<Voice, 5> voices;
    std::array<Whistle, 4> whistles;
    juce::dsp::IIR::Filter<float> rumbleL, rumbleR;
    float ampSmooth = 0.001f, swellAttack = 0.0001f, swellRelease = 0.9999f;
    float swell = 0.0f, swellTarget = 0.0f;
    int swellCountdown = 0;
};
