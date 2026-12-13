#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>

/*  Small built-in sound engine.
    - Melodic notes: soft electric-piano-like tone (triangle + octave sine, gentle low-pass),
      the same recipe the original theory-lab page used.
    - Drum channel: synthesized kick (36), snare (38) and hi-hat (42), like the Tone.js tools. */
class SimpleSynth
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        for (auto& v : voices) v = {};
        lpCoeff = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * 3400.0f / (float) sr);
    }

    void setDrumChannel (int ch) noexcept { drumChannel = ch; }

    void handle (const juce::MidiMessage& m)
    {
        const bool drum = m.getChannel() == drumChannel;
        if (m.isNoteOn())
        {
            if (drum) startDrum (m.getNoteNumber(), m.getFloatVelocity());
            else      startNote (m.getNoteNumber(), m.getFloatVelocity());
        }
        else if (m.isNoteOff() && ! drum)
        {
            for (auto& v : voices)
                if (v.active && ! v.drum && v.note == m.getNoteNumber() && v.stage < Release)
                    v.stage = Release;
        }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            for (auto& v : voices) v.active = false;
        }
    }

    /* Adds into out (mono). */
    void render (float* out, int numSamples)
    {
        for (auto& v : voices)
            if (v.active)
                for (int i = 0; i < numSamples; ++i)
                {
                    out[i] += v.drum ? drumSample (v) : noteSample (v);
                    if (! v.active) break;
                }
    }

private:
    enum Stage { Attack, Decay, Sustain, Release };
    enum DrumType { Kick, Snare, Hat };

    struct Voice
    {
        bool active = false, drum = false;
        int note = 0, drumType = Kick;
        Stage stage = Attack;
        double phase = 0.0, phase2 = 0.0, freq = 440.0;
        float env = 0.0f, vel = 1.0f, lp = 0.0f, hpPrev = 0.0f, hpOut = 0.0f;
        int age = 0;
    };

    std::array<Voice, 48> voices {};
    double sr = 44100.0;
    float lpCoeff = 0.3f;
    int drumChannel = 10;
    juce::uint32 noiseState = 0x12345678u;

    float noise() noexcept
    {
        noiseState ^= noiseState << 13; noiseState ^= noiseState >> 17; noiseState ^= noiseState << 5;
        return (float) (noiseState & 0xffffff) / (float) 0x7fffff - 1.0f;
    }

    Voice& freeVoice()
    {
        for (auto& v : voices) if (! v.active) return v;
        Voice* oldest = &voices[0];
        for (auto& v : voices) if (v.age > oldest->age) oldest = &v;
        return *oldest;
    }

    void startNote (int note, float vel)
    {
        auto& v = freeVoice();
        v = {};
        v.active = true; v.note = note; v.vel = vel; v.stage = Attack; v.env = 0.0001f;
        v.freq = 440.0 * std::pow (2.0, (note - 69) / 12.0);
    }

    void startDrum (int note, float vel)
    {
        auto& v = freeVoice();
        v = {};
        v.active = true; v.drum = true; v.note = note; v.vel = vel; v.env = 1.0f;
        v.drumType = (note == 35 || note == 36) ? Kick
                   : (note == 38 || note == 40 || note == 37 || note == 39) ? Snare : Hat;
    }

    float noteSample (Voice& v) noexcept
    {
        const float t = (float) v.age / (float) sr;
        switch (v.stage)
        {
            case Attack:  v.env = juce::jmin (1.0f, t / 0.012f); if (t >= 0.012f) v.stage = Decay; break;
            case Decay:   v.env += (0.55f - v.env) * (1.0f / (0.05f * (float) sr)); if (t > 0.3f) v.stage = Sustain; break;
            case Sustain: v.env *= 1.0f - 0.35f / (float) sr; break;   /* slow piano-like fade while held */
            case Release: v.env *= 1.0f - 9.0f / (float) sr; if (v.env < 0.0005f) v.active = false; break;
        }
        if (v.env < 0.0003f && v.stage == Sustain) v.active = false;

        const double inc = v.freq / sr;
        v.phase += inc;  if (v.phase  >= 1.0) v.phase  -= 1.0;
        v.phase2 += inc * 2.0; if (v.phase2 >= 1.0) v.phase2 -= 1.0;
        const float tri = 4.0f * (float) std::abs (v.phase - 0.5) - 1.0f;
        const float sn  = (float) std::sin (v.phase2 * juce::MathConstants<double>::twoPi) * 0.32f;
        v.lp += lpCoeff * ((tri + sn) - v.lp);
        ++v.age;
        return v.lp * v.env * v.vel * 0.16f;
    }

    float drumSample (Voice& v) noexcept
    {
        const float t = (float) v.age / (float) sr;
        float s = 0.0f;
        if (v.drumType == Kick)
        {
            const double f = 48.0 + 110.0 * std::exp (-t / 0.035);
            v.phase += f / sr; if (v.phase >= 1.0) v.phase -= 1.0;
            v.env = std::exp (-t / 0.22f);
            s = (float) std::sin (v.phase * juce::MathConstants<double>::twoPi) * v.env * 0.9f;
            if (t > 1.2f) v.active = false;
        }
        else if (v.drumType == Snare)
        {
            v.phase += 185.0 / sr; if (v.phase >= 1.0) v.phase -= 1.0;
            v.env = std::exp (-t / 0.055f);
            const float n = noise();
            v.hpOut = 0.7f * (v.hpOut + n - v.hpPrev); v.hpPrev = n;   /* one-pole high-pass */
            s = (v.hpOut * 0.55f + (float) std::sin (v.phase * juce::MathConstants<double>::twoPi) * 0.3f) * v.env * 0.6f;
            if (t > 0.6f) v.active = false;
        }
        else
        {
            v.env = std::exp (-t / 0.022f);
            const float n = noise();
            v.hpOut = 0.35f * (v.hpOut + n - v.hpPrev); v.hpPrev = n;
            s = v.hpOut * v.env * 0.35f;
            if (t > 0.3f) v.active = false;
        }
        ++v.age;
        return s * v.vel;
    }
};
