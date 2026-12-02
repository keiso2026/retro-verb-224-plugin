#pragma once
#include <JuceHeader.h>
#include "Verb224Reverb.h"

// Retro Verb 224 - digital reverb in the style of the classic 1978
// Lexicon 224 (sonic model only; the product name / GUI use neither
// "Lexicon" nor the vendor name).
// Parameters (APVTS):
//  bypass    bool, false=ON. ~40 ms crossfade, DSP always runs.
//  program   choice Small Hall/Large Hall/Vocal Plate/Room, default
//            Small Hall. Program switches the tank tuning only.
//  decay     0.3..12.0 s (log), default 2.5.
//  preDelay  0..250 ms, default 20.
//  bassDecay 0.5..2.0 x, default 1.0. Low-band decay-time multiplier.
//  damping   2000..16000 Hz (log), default 7000. Feedback lowpass.
//  diffusion 0..100 %, default 70.
//  chorus    0..100 %, default 35. Tank modulation depth (0 = none).
//  lowCut    20..500 Hz (log), default 80. Input highpass.
//  highCut   4000..20000 Hz (log), default 12000. Wet output lowpass.
//  width     0..100 %, default 100.
//  mix       0..100 %, default 100 (the user uses sends, not inserts).
//  output    -24..+12 dB, default 0.
//  preset    choice Init/Vocal Hall/80s Plate/Small Room/Long Hall.
//            Changing it sets program + listed parameters
//            (lastPreset pattern, never applied on state load).
class RetroVerb224AudioProcessor final : public juce::AudioProcessor
{
public:
    RetroVerb224AudioProcessor();
    ~RetroVerb224AudioProcessor() override;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    juce::AudioProcessorValueTreeState& getValueTreeState() { return apvts; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static constexpr const char* bypassParameterID    = "bypass";
    static constexpr const char* programParameterID   = "program";
    static constexpr const char* decayParameterID     = "decay";
    static constexpr const char* preDelayParameterID  = "preDelay";
    static constexpr const char* bassDecayParameterID = "bassDecay";
    static constexpr const char* dampingParameterID   = "damping";
    static constexpr const char* diffusionParameterID = "diffusion";
    static constexpr const char* chorusParameterID    = "chorus";
    static constexpr const char* lowCutParameterID    = "lowCut";
    static constexpr const char* highCutParameterID   = "highCut";
    static constexpr const char* widthParameterID     = "width";
    static constexpr const char* mixParameterID       = "mix";
    static constexpr const char* outputParameterID    = "output";
    static constexpr const char* presetParameterID    = "preset";
private:
    void applyPresetIfChanged();
    void setParameterValue (const char* parameterID, float plainValue);
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float>* bypassParameter = nullptr;
    std::atomic<float>* programParameter = nullptr;
    std::atomic<float>* decayParameter = nullptr;
    std::atomic<float>* preDelayParameter = nullptr;
    std::atomic<float>* bassDecayParameter = nullptr;
    std::atomic<float>* dampingParameter = nullptr;
    std::atomic<float>* diffusionParameter = nullptr;
    std::atomic<float>* chorusParameter = nullptr;
    std::atomic<float>* lowCutParameter = nullptr;
    std::atomic<float>* highCutParameter = nullptr;
    std::atomic<float>* widthParameter = nullptr;
    std::atomic<float>* mixParameter = nullptr;
    std::atomic<float>* outputParameter = nullptr;
    std::atomic<float>* presetParameter = nullptr;
    int lastPreset = -1;

    Verb224Reverb reverb;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> preDelayLine;
    juce::dsp::StateVariableTPTFilter<float> lowCutFilterL, lowCutFilterR;
    juce::dsp::StateVariableTPTFilter<float> highCutFilterL, highCutFilterR;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedPreDelayMs;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedDecay, smoothedDamping, smoothedBassDecay;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedLowCut, smoothedHighCut;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> smoothedDiffusion, smoothedChorus, smoothedWidth, smoothedMix, smoothedOutputGain, smoothedBypassGain;
    double currentSampleRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroVerb224AudioProcessor)
};
