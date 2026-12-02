#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Verb224Reverb - digital reverb in the style of the classic 1978
// Lexicon 224 (sonic model only; no affiliation). Original implementation.
//
// Structure (simplified Lexicon-type tank, NOT the Dattorro plate):
//   input -> one-pole bandwidth limit (~15 kHz, the early-digital
//            character) -> tapped early-reflection line
//          + 4 series diffusion allpasses
//          -> cross-coupled feedback tank whose first allpass in each
//             branch is MODULATED (the 224's signature chorusing).
//   The Chorus parameter scales the modulation depth directly:
//   0 % = no modulation at all, 100 % = full depth. Stereo outputs are
//   sums of taps on the tank delays plus the stereo early reflections.
//
// Programs switch the tank tuning only: the effective delay-line
// lengths (size), the diffusion gains, the modulation depth scaling
// and the early/tank balance. User parameters are untouched.
//   0 Small Hall  - base size, balanced
//   1 Large Hall  - longest lines, decay feels larger, ER lower
//   2 Vocal Plate - shorter lines, diffusion boosted (denser, brighter)
//   3 Room        - shortest lines, ER higher, tank lower
//
// Damping is a one-pole lowpass in each feedback path (high
// frequencies decay faster). Bass Decay scales the -60 dB time of the
// low band (< ~250 Hz) only.
class Verb224Reverb
{
public:
    enum Program { SmallHall = 0, LargeHall, VocalPlate, Room, NumPrograms };

    void prepare (double sampleRate)
    {
        fs = sampleRate > 0.0 ? sampleRate : 44100.0;
        const double scale = fs / 29761.0;
        auto scaled = [scale] (double base)
        {
            return std::max (1, (int) std::lround (base * scale));
        };

        baseInAP1 = scaled (142);  baseInAP2 = scaled (107);
        baseInAP3 = scaled (379);  baseInAP4 = scaled (277);
        baseModAPA = scaled (672); baseDelayA1 = scaled (4453);
        baseApA = scaled (1800);   baseDelayA2 = scaled (3720);
        baseModAPB = scaled (908); baseDelayB1 = scaled (4217);
        baseApB = scaled (2656);   baseDelayB2 = scaled (3163);

        inAP1.prepare (baseInAP1); inAP2.prepare (baseInAP2);
        inAP3.prepare (baseInAP3); inAP4.prepare (baseInAP4);
        modAPA.prepare (baseModAPA); delayA1.prepare (baseDelayA1);
        apA.prepare (baseApA);       delayA2.prepare (baseDelayA2);
        modAPB.prepare (baseModAPB); delayB1.prepare (baseDelayB1);
        apB.prepare (baseApB);       delayB2.prepare (baseDelayB2);

        erLine.prepare ((int) std::ceil (1.2 * fs));
        maxModDepthSamples = (float) (30.0 * scale);
        reset();
        updateParameters (program, decaySeconds, dampingHz, bassDecay,
                          diffusionPercent, chorusPercent, true);
    }

    void reset()
    {
        inAP1.reset(); inAP2.reset(); inAP3.reset(); inAP4.reset();
        modAPA.reset(); delayA1.reset(); apA.reset(); delayA2.reset();
        modAPB.reset(); delayB1.reset(); apB.reset(); delayB2.reset();
        erLine.reset();
        inputLpState = 0.0f;
        dampStateA = dampStateB = 0.0f;
        bassStateA = bassStateB = 0.0f;
        feedbackA = feedbackB = 0.0f;
        lfoPhaseA = 0.0f;
        lfoPhaseB = 0.25f;
    }

    // Called once per block from the processor (values already smoothed).
    void updateParameters (int newProgram, float newDecaySeconds, float newDampingHz,
                           float newBassDecay, float newDiffusionPercent,
                           float newChorusPercent, bool force = false)
    {
        const int clampedProgram = std::clamp (newProgram, 0, NumPrograms - 1);
        const bool programChanged = clampedProgram != program;
        program      = clampedProgram;
        decaySeconds = std::clamp (newDecaySeconds, 0.3f, 12.0f);
        dampingHz    = std::clamp (newDampingHz, 2000.0f, 16000.0f);
        bassDecay    = std::clamp (newBassDecay, 0.5f, 2.0f);
        diffusionPercent = std::clamp (newDiffusionPercent, 0.0f, 100.0f);
        chorusPercent    = std::clamp (newChorusPercent, 0.0f, 100.0f);

        if (programChanged || force)
            applyProgramTuning();

        const double loopTimeA = loopSamplesA / fs;
        const double loopTimeB = loopSamplesB / fs;
        gainA     = loopGain (loopTimeA, decaySeconds);
        gainB     = loopGain (loopTimeB, decaySeconds);
        gainBassA = loopGain (loopTimeA, decaySeconds * bassDecay);
        gainBassB = loopGain (loopTimeB, decaySeconds * bassDecay);

        dampCoeff = 1.0f - std::exp (-2.0f * pi * dampingHz / (float) fs);
        bassCoeff = 1.0f - std::exp (-2.0f * pi * 250.0f / (float) fs);
        inputLpCoeff = 1.0f - std::exp (-2.0f * pi * 15000.0f / (float) fs);

        const float diff = diffusionPercent / 100.0f;
        inGain1 = (0.30f + 0.45f * diff) * programDiffusionScale;
        inGain2 = (0.30f + 0.40f * diff) * programDiffusionScale;
        inGain1 = std::min (inGain1, 0.85f);
        inGain2 = std::min (inGain2, 0.85f);
        tankApGain = 0.35f + 0.30f * diff;

        modDepthSamples = maxModDepthSamples * (chorusPercent / 100.0f)
                        * programModScale;
    }

    // One sample of the (mono-summed, pre-delayed) input in, stereo wet out.
    inline void process (float input, float& outL, float& outR)
    {
        inputLpState += inputLpCoeff * (input - inputLpState);
        const float in = inputLpState;

        erLine.push (in);
        float erL = 0.0f, erR = 0.0f;
        earlyReflections (erL, erR);

        float diffused = in;
        diffused = inAP1.process (diffused, inGain1);
        diffused = inAP2.process (diffused, inGain1);
        diffused = inAP3.process (diffused, inGain2);
        diffused = inAP4.process (diffused, inGain2);

        float tankL = tapsLeft();
        float tankR = tapsRight();

        // Chorusing LFOs (different rates per branch). With Chorus
        // at 0 the depth is exactly 0 and the allpasses are static.
        lfoPhaseA += 0.55f / (float) fs; if (lfoPhaseA >= 1.0f) lfoPhaseA -= 1.0f;
        lfoPhaseB += 0.83f / (float) fs; if (lfoPhaseB >= 1.0f) lfoPhaseB -= 1.0f;
        const float modA = modDepthSamples * std::sin (2.0f * pi * lfoPhaseA);
        const float modB = modDepthSamples * std::sin (2.0f * pi * lfoPhaseB);

        float a = modAPA.processModulated (diffused + feedbackB, 0.7f, modA, modDepthSamples);
        a = delayA1.process (a);
        a = apA.process (a, tankApGain);
        a = delayA2.process (a);
        feedbackA = feedbackFilter (a, dampStateA, bassStateA, gainA, gainBassA);

        float b = modAPB.processModulated (diffused + feedbackA, 0.7f, modB, modDepthSamples);
        b = delayB1.process (b);
        b = apB.process (b, tankApGain);
        b = delayB2.process (b);
        feedbackB = feedbackFilter (b, dampStateB, bassStateB, gainB, gainBassB);

        outL = erL * erLevel + tankL * tankLevel;
        outR = erR * erLevel + tankR * tankLevel;
    }

private:
    static constexpr float pi = 3.14159265358979323846f;

    static float loopGain (double loopTimeSeconds, double decaySeconds)
    {
        return (float) std::pow (10.0, -3.0 * loopTimeSeconds / decaySeconds);
    }

    void applyProgramTuning()
    {
        float sizeScale = 1.0f;
        switch (program)
        {
            case SmallHall:  sizeScale = 0.85f; programDiffusionScale = 1.00f;
                             programModScale = 1.00f; erLevel = 0.40f; tankLevel = 1.00f; break;
            case LargeHall:  sizeScale = 1.00f; programDiffusionScale = 0.95f;
                             programModScale = 1.10f; erLevel = 0.30f; tankLevel = 1.00f; break;
            case VocalPlate: sizeScale = 0.70f; programDiffusionScale = 1.12f;
                             programModScale = 0.80f; erLevel = 0.35f; tankLevel = 1.05f; break;
            case Room:       sizeScale = 0.55f; programDiffusionScale = 0.90f;
                             programModScale = 0.70f; erLevel = 0.55f; tankLevel = 0.90f; break;
            default: break;
        }
        auto scaledLen = [sizeScale] (int base)
        {
            return std::max (8, (int) std::lround (base * sizeScale));
        };
        inAP1.line.setEffectiveLength (scaledLen (baseInAP1));
        inAP2.line.setEffectiveLength (scaledLen (baseInAP2));
        inAP3.line.setEffectiveLength (scaledLen (baseInAP3));
        inAP4.line.setEffectiveLength (scaledLen (baseInAP4));
        modAPA.line.setEffectiveLength (scaledLen (baseModAPA));
        delayA1.setEffectiveLength (scaledLen (baseDelayA1));
        apA.line.setEffectiveLength (scaledLen (baseApA));
        delayA2.setEffectiveLength (scaledLen (baseDelayA2));
        modAPB.line.setEffectiveLength (scaledLen (baseModAPB));
        delayB1.setEffectiveLength (scaledLen (baseDelayB1));
        apB.line.setEffectiveLength (scaledLen (baseApB));
        delayB2.setEffectiveLength (scaledLen (baseDelayB2));
        loopSamplesA = scaledLen (baseModAPA + baseDelayA1 + baseApA + baseDelayA2);
        loopSamplesB = scaledLen (baseModAPB + baseDelayB1 + baseApB + baseDelayB2);
    }

    float feedbackFilter (float x, float& dampState, float& bassState,
                          float gain, float gainBass) const
    {
        dampState += dampCoeff * (x - dampState);
        const float damped = dampState;
        bassState += bassCoeff * (damped - bassState);
        const float low  = bassState;
        const float high = damped - low;
        return low * gainBass + high * gain;
    }

    struct DelayLine
    {
        void prepare (int lengthSamples)
        {
            len = std::max (1, lengthSamples);
            effLen = len;
            buffer.assign ((size_t) len + 4, 0.0f);
            writePos = 0;
        }
        void setEffectiveLength (int newLength)
        {
            effLen = std::clamp (newLength, 1, len);
        }
        void reset() { std::fill (buffer.begin(), buffer.end(), 0.0f); }
        int length() const { return effLen; }
        inline void push (float x)
        {
            buffer[(size_t) writePos] = x;
            writePos = (writePos + 1) % len;
        }
        inline float read (float d) const
        {
            const int d0 = (int) std::floor (d);
            const float frac = d - (float) d0;
            const float s0 = readInt (d0);
            if (frac <= 0.0f) return s0;
            return s0 + frac * (readInt (d0 + 1) - s0);
        }
        inline float readInt (int d) const
        {
            int idx = (writePos - 1 - d) % len;
            if (idx < 0) idx += len;
            return buffer[(size_t) idx];
        }
        inline float tap (float fraction) const
        {
            return readInt ((int) ((float) effLen * fraction));
        }
        inline float process (float x)
        {
            const float out = readInt (effLen - 1);
            push (x);
            return out;
        }
        std::vector<float> buffer;
        int len = 1;
        int effLen = 1;
        int writePos = 0;
    };

    struct Allpass
    {
        void prepare (int lengthSamples) { line.prepare (lengthSamples); }
        void reset() { line.reset(); }
        inline float process (float x, float g)
        {
            const float delayed = line.readInt (line.length() - 1);
            const float y = g * x + delayed;
            line.push (x - g * y);
            return y;
        }
        inline float processModulated (float x, float g, float modSamples, float depthSamples)
        {
            // Centre the sweep inside the line (base position is
            // length-1-depth) so positive and negative halves of the
            // LFO both move the read position; clamping at length-1
            // would flatten the positive half and waste the depth.
            const float centre = (float) line.length() - 1.0f - depthSamples;
            const float d = std::clamp (centre + modSamples,
                                        1.0f, (float) line.length() - 1.0f);
            const float delayed = line.read (d);
            const float y = g * x + delayed;
            line.push (x - g * y);
            return y;
        }
        DelayLine line;
    };

    void earlyReflections (float& erL, float& erR) const
    {
        static constexpr float tapMsL[] = { 7.0f, 13.0f, 21.0f, 31.0f, 43.0f, 59.0f, 79.0f, 103.0f };
        static constexpr float tapMsR[] = { 9.0f, 17.0f, 25.0f, 37.0f, 51.0f, 67.0f, 89.0f, 113.0f };
        static constexpr float tapGain[] = { 0.55f, 0.48f, 0.42f, 0.36f, 0.30f, 0.25f, 0.20f, 0.16f };
        const float spread = std::clamp (decaySeconds, 0.1f, 1.0f);
        erL = 0.0f; erR = 0.0f;
        for (int i = 0; i < 8; ++i)
        {
            erL += tapGain[i] * erLine.read ((float) (tapMsL[i] * spread / 1000.0 * fs));
            erR += tapGain[i] * erLine.read ((float) (tapMsR[i] * spread / 1000.0 * fs));
        }
        erL *= 0.5f;
        erR *= 0.5f;
    }

    float tapsLeft() const
    {
        float acc = 0.0f;
        acc += 0.6f * delayA1.tap (0.06f);
        acc += 0.6f * delayA1.tap (0.62f);
        acc -= 0.6f * delayA2.tap (0.28f);
        acc += 0.6f * delayB1.tap (0.34f);
        acc -= 0.6f * delayB1.tap (0.86f);
        acc += 0.6f * delayB2.tap (0.52f);
        return acc * 0.30f;
    }
    float tapsRight() const
    {
        float acc = 0.0f;
        acc += 0.6f * delayB1.tap (0.06f);
        acc += 0.6f * delayB1.tap (0.62f);
        acc -= 0.6f * delayB2.tap (0.28f);
        acc += 0.6f * delayA1.tap (0.34f);
        acc -= 0.6f * delayA1.tap (0.86f);
        acc += 0.6f * delayA2.tap (0.52f);
        return acc * 0.30f;
    }

    double fs = 44100.0;
    int program = SmallHall;
    float decaySeconds = 2.5f, dampingHz = 7000.0f, bassDecay = 1.0f;
    float diffusionPercent = 70.0f, chorusPercent = 35.0f;
    float gainA = 0.5f, gainB = 0.5f, gainBassA = 0.5f, gainBassB = 0.5f;
    float dampCoeff = 0.5f, bassCoeff = 0.03f, inputLpCoeff = 0.8f;
    float inGain1 = 0.7f, inGain2 = 0.65f, tankApGain = 0.55f;
    float erLevel = 0.4f, tankLevel = 1.0f;
    float programDiffusionScale = 1.0f, programModScale = 1.0f;
    int loopSamplesA = 10645, loopSamplesB = 10944;
    int baseInAP1 = 142, baseInAP2 = 107, baseInAP3 = 379, baseInAP4 = 277;
    int baseModAPA = 672, baseDelayA1 = 4453, baseApA = 1800, baseDelayA2 = 3720;
    int baseModAPB = 908, baseDelayB1 = 4217, baseApB = 2656, baseDelayB2 = 3163;
    float maxModDepthSamples = 14.0f, modDepthSamples = 5.0f;

    Allpass inAP1, inAP2, inAP3, inAP4;
    Allpass modAPA, apA, modAPB, apB;
    DelayLine delayA1, delayA2, delayB1, delayB2;
    DelayLine erLine;

    float inputLpState = 0.0f;
    float dampStateA = 0.0f, dampStateB = 0.0f;
    float bassStateA = 0.0f, bassStateB = 0.0f;
    float feedbackA = 0.0f, feedbackB = 0.0f;
    float lfoPhaseA = 0.0f, lfoPhaseB = 0.25f;
};
