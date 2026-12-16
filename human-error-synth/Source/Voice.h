#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>

namespace he
{
constexpr int kMaxUnison = 7;
constexpr float kTwoPi = 6.283185307179586f;

enum Wave { Saw = 0, Square, Triangle, Sine };

// ---------------------------------------------------------------- oscillator
inline float polyBlep (float t, float dt)
{
    if (t < dt)       { t /= dt;             return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt){ t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

inline float waveAt (int wave, float ph, float dt)
{
    switch (wave)
    {
        case Saw:      return 2.0f * ph - 1.0f - polyBlep (ph, dt);
        case Square:
        {
            float y = ph < 0.5f ? 1.0f : -1.0f;
            y += polyBlep (ph, dt);
            float p2 = ph + 0.5f; if (p2 >= 1.0f) p2 -= 1.0f;
            return y - polyBlep (p2, dt);
        }
        case Triangle: return 1.0f - 4.0f * std::abs (ph - 0.5f);
        default:       return std::sin (kTwoPi * ph);
    }
}

inline float wrap (float p) { return p - std::floor (p); }

// ---------------------------------------------------------------- ladder filter
// Zero-delay-feedback 4-pole ladder with tanh input stage (analog-style growl).
struct Ladder
{
    float s[4] {};
    void reset() { for (auto& v : s) v = 0.0f; }

    float process (float x, float G, float k)
    {
        const float invOnePlusG = 1.0f - G; // == 1/(1+g)
        float b0 = s[0] * invOnePlusG, b1 = s[1] * invOnePlusG, b2 = s[2] * invOnePlusG, b3 = s[3] * invOnePlusG;
        const float G2 = G * G, G3 = G2 * G, G4 = G3 * G;
        const float S = G3 * b0 + G2 * b1 + G * b2 + b3;
        const float y4est = (G4 * x + S) / (1.0f + k * G4);
        float u = std::tanh ((x - k * y4est) * 1.2f) / 1.2f;
        for (int i = 0; i < 4; ++i)
        {
            const float v = (u - s[i]) * G;
            const float y = v + s[i];
            s[i] = y + v;
            u = y;
        }
        return u;
    }
};

// ---------------------------------------------------------------- params snapshot
struct VoiceParams
{
    int osc1Wave = Saw, osc2Wave = Saw;
    float osc2Semi = 0, osc2Fine = 0, oscMix = 0.5f, fm = 0, sub = 0, noise = 0;
    int unison = 1; float detune = 0.2f, drift = 0.2f;
    float cutoff = 4000, reso = 0.2f, filterEnv = 0.3f, keyTrack = 0.5f;
    float glideTime = 0;
    float lfoPitch = 0, lfoFilter = 0;
    float bend = 0; // semitones
};

// ---------------------------------------------------------------- voice
class Voice
{
public:
    void prepare (double sr)
    {
        sampleRate = (float) sr;
        ampEnv.setSampleRate (sr);
        filtEnv.setSampleRate (sr);
    }

    void setEnvelopes (const juce::ADSR::Parameters& amp, const juce::ADSR::Parameters& flt)
    {
        ampEnv.setParameters (amp);
        filtEnv.setParameters (flt);
    }

    void noteOn (int note, float vel, float fromNote, bool legato, juce::Random& rng)
    {
        const bool wasActive = active;
        midiNote = note;
        velocity = vel;
        targetPitch = (float) note;
        currentPitch = fromNote < 0 ? (float) note : fromNote;
        if (! legato)
        {
            ampEnv.reset(); filtEnv.reset();
            ampEnv.noteOn(); filtEnv.noteOn();
            for (int u = 0; u < kMaxUnison; ++u)
            {
                ph1[(size_t) u] = rng.nextFloat();
                ph2[(size_t) u] = rng.nextFloat();
                spread[(size_t) u] = rng.nextFloat() * 2.0f - 1.0f;
            }
            if (! wasActive) { fL.reset(); fR.reset(); }
            noteDrift = (rng.nextFloat() * 2.0f - 1.0f);
        }
        age = 0;
        active = true;
        gate = true;
    }

    void noteOff() { gate = false; ampEnv.noteOff(); filtEnv.noteOff(); }
    void kill()    { active = false; gate = false; ampEnv.reset(); filtEnv.reset(); fL.reset(); fR.reset(); }

    bool isActive() const { return active; }
    bool isGate() const   { return gate; }
    int  note() const     { return midiNote; }
    float pitch() const   { return currentPitch; }
    uint64_t getAge() const { return age; }

    void render (float* L, float* R, int n, const VoiceParams& p, float lfo, float driftWalk, juce::Random& rng)
    {
        if (! active) return;
        const float glideCoef = p.glideTime > 0.001f ? std::exp (-1.0f / (p.glideTime * sampleRate * 0.25f)) : 0.0f;
        const int uni = juce::jlimit (1, kMaxUnison, p.unison);
        const float uniGain = 1.0f / std::sqrt ((float) uni);
        const float k = p.reso * 4.1f;
        const float resoComp = 1.0f + p.reso * 1.2f;
        const float velAmp = 0.35f + 0.65f * velocity;
        const float driftCents = p.drift * (12.0f * noteDrift + 18.0f * driftWalk);

        for (int i = 0; i < n; ++i)
        {
            currentPitch = targetPitch + (currentPitch - targetPitch) * glideCoef;
            const float basePitch = currentPitch + p.bend + p.lfoPitch * 2.0f * lfo + driftCents * 0.01f;

            float sumL = 0, sumR = 0, centre = 0;
            for (int u = 0; u < uni; ++u)
            {
                const float off = uni > 1 ? (2.0f * (float) u / (float) (uni - 1) - 1.0f) : 0.0f;
                const float det = off * p.detune * 0.6f + spread[(size_t) u] * p.drift * 0.06f;
                const float f1 = 440.0f * std::exp2 ((basePitch + det - 69.0f) / 12.0f);
                const float f2 = f1 * std::exp2 ((p.osc2Semi + p.osc2Fine * 0.01f) / 12.0f);
                const float dt1 = juce::jmin (0.45f, f1 / sampleRate);
                const float dt2 = juce::jmin (0.45f, f2 / sampleRate);

                auto& a = ph1[(size_t) u];
                auto& b = ph2[(size_t) u];
                const float o2 = waveAt (p.osc2Wave, b, dt2);
                const float o1 = p.fm > 0.0001f
                    ? waveAt (p.osc1Wave, wrap (a + p.fm * 1.5f * std::sin (kTwoPi * b)), dt1 * (1.0f + p.fm * 4.0f))
                    : waveAt (p.osc1Wave, a, dt1);
                a += dt1; if (a >= 1.0f) a -= 1.0f;
                b += dt2; if (b >= 1.0f) b -= 1.0f;

                const float s = o1 * (1.0f - p.oscMix) + o2 * p.oscMix;
                const float pan = 0.5f + 0.5f * off;
                sumL += s * std::sqrt (1.0f - pan);
                sumR += s * std::sqrt (pan);
                if (u == 0) centre = dt1;
            }
            sumL *= uniGain; sumR *= uniGain;

            // sub (one octave down from osc1, centre voice) + noise
            subPh += centre * 0.5f; if (subPh >= 1.0f) subPh -= 1.0f;
            const float sub = std::sin (kTwoPi * subPh) * p.sub;
            const float nz = (rng.nextFloat() * 2.0f - 1.0f) * p.noise * 0.6f;
            sumL += sub + nz; sumR += sub + nz;

            // filter
            const float fe = filtEnv.getNextSample();
            const float oct = p.filterEnv * 6.0f * fe + p.lfoFilter * 3.0f * lfo
                            + p.keyTrack * (currentPitch - 60.0f) / 12.0f;
            const float fc = juce::jlimit (20.0f, sampleRate * 0.45f, p.cutoff * std::exp2 (oct));
            const float g = std::tan (juce::MathConstants<float>::pi * fc / sampleRate);
            const float G = g / (1.0f + g);

            const float env = ampEnv.getNextSample() * velAmp;
            L[i] += fL.process (sumL * resoComp, G, k) * env;
            R[i] += fR.process (sumR * resoComp, G, k) * env;
            ++age;
        }

        if (! ampEnv.isActive()) { active = false; gate = false; }
    }

private:
    float sampleRate = 44100;
    juce::ADSR ampEnv, filtEnv;
    Ladder fL, fR;
    std::array<float, kMaxUnison> ph1 {}, ph2 {}, spread {};
    float subPh = 0;
    int midiNote = -1;
    float velocity = 1, currentPitch = 60, targetPitch = 60, noteDrift = 0;
    bool active = false, gate = false;
    uint64_t age = 0;
};
} // namespace he
