#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::NormalisableRange<float> makeLogRange (float minValue, float maxValue, float interval)
{
    return juce::NormalisableRange<float> (
        minValue, maxValue,
        [] (float start, float end, float norm)
        {
            return start * std::pow (end / start, norm);
        },
        [] (float start, float end, float value)
        {
            return std::log (value / start) / std::log (end / start);
        },
        [minValue, maxValue] (float, float, float value)
        {
            return juce::jlimit (minValue, maxValue, value);
        });
}
} // namespace

RetroVerb224AudioProcessor::RetroVerb224AudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    bypassParameter    = apvts.getRawParameterValue (bypassParameterID);
    programParameter   = apvts.getRawParameterValue (programParameterID);
    decayParameter     = apvts.getRawParameterValue (decayParameterID);
    preDelayParameter  = apvts.getRawParameterValue (preDelayParameterID);
    bassDecayParameter = apvts.getRawParameterValue (bassDecayParameterID);
    dampingParameter   = apvts.getRawParameterValue (dampingParameterID);
    diffusionParameter = apvts.getRawParameterValue (diffusionParameterID);
    chorusParameter    = apvts.getRawParameterValue (chorusParameterID);
    lowCutParameter    = apvts.getRawParameterValue (lowCutParameterID);
    highCutParameter   = apvts.getRawParameterValue (highCutParameterID);
    widthParameter     = apvts.getRawParameterValue (widthParameterID);
    mixParameter       = apvts.getRawParameterValue (mixParameterID);
    outputParameter    = apvts.getRawParameterValue (outputParameterID);
    presetParameter    = apvts.getRawParameterValue (presetParameterID);
}
RetroVerb224AudioProcessor::~RetroVerb224AudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout RetroVerb224AudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { bypassParameterID, 1 }, "Bypass", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { programParameterID, 1 }, "Program",
        juce::StringArray { "Small Hall", "Large Hall", "Vocal Plate", "Room" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { decayParameterID, 1 }, "Decay",
        makeLogRange (0.3f, 12.0f, 0.01f), 2.5f,
        juce::AudioParameterFloatAttributes().withLabel ("s")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " s"; })));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { preDelayParameterID, 1 }, "Pre-Delay",
        juce::NormalisableRange<float> (0.0f, 250.0f, 0.1f), 20.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " ms"; })));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { bassDecayParameterID, 1 }, "Bass Decay",
        juce::NormalisableRange<float> (0.5f, 2.0f, 0.01f), 1.0f,
        juce::AudioParameterFloatAttributes().withLabel ("x")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " x"; })));
    auto hzAttributes = juce::AudioParameterFloatAttributes().withLabel ("Hz")
        .withStringFromValueFunction ([] (float v, int)
        {
            return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz"
                                : juce::String ((int) std::lround (v)) + " Hz";
        });
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { dampingParameterID, 1 }, "Damping",
        makeLogRange (2000.0f, 16000.0f, 10.0f), 7000.0f, hzAttributes));
    auto percentAttributes = juce::AudioParameterFloatAttributes().withLabel ("%")
        .withStringFromValueFunction ([] (float v, int) { return juce::String ((int) std::lround (v)) + " %"; });
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { diffusionParameterID, 1 }, "Diffusion",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 70.0f, percentAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { chorusParameterID, 1 }, "Chorus",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 35.0f, percentAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { lowCutParameterID, 1 }, "Low Cut",
        makeLogRange (20.0f, 500.0f, 1.0f), 80.0f, hzAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { highCutParameterID, 1 }, "High Cut",
        makeLogRange (4000.0f, 20000.0f, 10.0f), 12000.0f, hzAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { widthParameterID, 1 }, "Width",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f, percentAttributes));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { mixParameterID, 1 }, "Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 100.0f, percentAttributes));
    auto outRange = juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f);
    outRange.setSkewForCentre (0.0f);
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { outputParameterID, 1 }, "Output", outRange, 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dB"; })));
    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { presetParameterID, 1 }, "Preset",
        juce::StringArray { "Init", "Vocal Hall", "80s Plate", "Small Room", "Long Hall" }, 0));
    return layout;
}

void RetroVerb224AudioProcessor::setParameterValue (const char* parameterID, float plainValue)
{
    if (auto* param = apvts.getParameter (parameterID))
        param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
}

void RetroVerb224AudioProcessor::applyPresetIfChanged()
{
    const int preset = (int) presetParameter->load();
    if (lastPreset < 0) { lastPreset = preset; return; }
    if (preset == lastPreset) return;
    lastPreset = preset;
    switch (preset)
    {
        case 0: // Init: reset everything to the defaults
            setParameterValue (programParameterID, (float) Verb224Reverb::SmallHall);
            setParameterValue (decayParameterID, 2.5f);
            setParameterValue (preDelayParameterID, 20.0f);
            setParameterValue (bassDecayParameterID, 1.0f);
            setParameterValue (dampingParameterID, 7000.0f);
            setParameterValue (diffusionParameterID, 70.0f);
            setParameterValue (chorusParameterID, 35.0f);
            setParameterValue (lowCutParameterID, 80.0f);
            setParameterValue (highCutParameterID, 12000.0f);
            setParameterValue (widthParameterID, 100.0f);
            setParameterValue (mixParameterID, 100.0f);
            setParameterValue (outputParameterID, 0.0f);
            break;
        case 1: // Vocal Hall
            setParameterValue (programParameterID, (float) Verb224Reverb::SmallHall);
            setParameterValue (decayParameterID, 2.8f);
            setParameterValue (chorusParameterID, 40.0f);
            break;
        case 2: // 80s Plate
            setParameterValue (programParameterID, (float) Verb224Reverb::VocalPlate);
            setParameterValue (decayParameterID, 3.5f);
            setParameterValue (highCutParameterID, 10000.0f);
            break;
        case 3: // Small Room
            setParameterValue (programParameterID, (float) Verb224Reverb::Room);
            setParameterValue (decayParameterID, 0.8f);
            break;
        case 4: // Long Hall
            setParameterValue (programParameterID, (float) Verb224Reverb::LargeHall);
            setParameterValue (decayParameterID, 6.0f);
            setParameterValue (bassDecayParameterID, 1.4f);
            break;
        default:
            break;
    }
}

void RetroVerb224AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    reverb.prepare (sampleRate);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, samplesPerBlock), 1 };
    const int maxPreDelaySamples = (int) std::ceil (0.25 * sampleRate);
    preDelayLine.setMaximumDelayInSamples (maxPreDelaySamples);
    preDelayLine.prepare (spec);
    preDelayLine.reset();
    preDelayLine.setDelay ((float) (preDelayParameter->load() / 1000.0 * sampleRate));

    for (auto* f : { &lowCutFilterL, &lowCutFilterR })
    {
        f->prepare (spec);
        f->setType (juce::dsp::StateVariableTPTFilterType::highpass);
        f->setResonance (0.7071f);
        f->setCutoffFrequency (lowCutParameter->load());
        f->reset();
    }
    for (auto* f : { &highCutFilterL, &highCutFilterR })
    {
        f->prepare (spec);
        f->setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        f->setResonance (0.7071f);
        f->setCutoffFrequency (highCutParameter->load());
        f->reset();
    }

    smoothedPreDelayMs.reset (sampleRate, 0.03);
    smoothedDecay.reset (sampleRate, 0.05);
    smoothedDamping.reset (sampleRate, 0.05);
    smoothedBassDecay.reset (sampleRate, 0.05);
    smoothedDiffusion.reset (sampleRate, 0.05);
    smoothedChorus.reset (sampleRate, 0.05);
    smoothedLowCut.reset (sampleRate, 0.03);
    smoothedHighCut.reset (sampleRate, 0.03);
    smoothedWidth.reset (sampleRate, 0.02);
    smoothedMix.reset (sampleRate, 0.02);
    smoothedOutputGain.reset (sampleRate, 0.02);
    smoothedBypassGain.reset (sampleRate, 0.04);
    smoothedPreDelayMs.setCurrentAndTargetValue (preDelayParameter->load());
    smoothedDecay.setCurrentAndTargetValue (decayParameter->load());
    smoothedDamping.setCurrentAndTargetValue (dampingParameter->load());
    smoothedBassDecay.setCurrentAndTargetValue (bassDecayParameter->load());
    smoothedDiffusion.setCurrentAndTargetValue (diffusionParameter->load());
    smoothedChorus.setCurrentAndTargetValue (chorusParameter->load());
    smoothedLowCut.setCurrentAndTargetValue (lowCutParameter->load());
    smoothedHighCut.setCurrentAndTargetValue (highCutParameter->load());
    smoothedWidth.setCurrentAndTargetValue (widthParameter->load() / 100.0f);
    smoothedMix.setCurrentAndTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setCurrentAndTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);
    reverb.updateParameters ((int) programParameter->load(), decayParameter->load(),
                             dampingParameter->load(), bassDecayParameter->load(),
                             diffusionParameter->load(), chorusParameter->load());
    lastPreset = -1;
    setLatencySamples (0);
}

void RetroVerb224AudioProcessor::releaseResources() {}

bool RetroVerb224AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    const bool inOk  = in  == juce::AudioChannelSet::mono() || in  == juce::AudioChannelSet::stereo();
    const bool outOk = out == juce::AudioChannelSet::stereo();
    return inOk && outOk;
}

double RetroVerb224AudioProcessor::getTailLengthSeconds() const
{
    return (double) decayParameter->load() + (double) preDelayParameter->load() / 1000.0 + 0.05;
}

void RetroVerb224AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (auto i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    applyPresetIfChanged();

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();
    if (numIn < 1 || numOut < 2) return;

    smoothedDecay.setTargetValue (decayParameter->load());
    smoothedDamping.setTargetValue (dampingParameter->load());
    smoothedBassDecay.setTargetValue (bassDecayParameter->load());
    smoothedDiffusion.setTargetValue (diffusionParameter->load());
    smoothedChorus.setTargetValue (chorusParameter->load());
    smoothedLowCut.setTargetValue (lowCutParameter->load());
    smoothedHighCut.setTargetValue (highCutParameter->load());
    smoothedDecay.skip (numSamples);
    smoothedDamping.skip (numSamples);
    smoothedBassDecay.skip (numSamples);
    smoothedDiffusion.skip (numSamples);
    smoothedChorus.skip (numSamples);
    smoothedLowCut.skip (numSamples);
    smoothedHighCut.skip (numSamples);
    reverb.updateParameters ((int) programParameter->load(),
                             smoothedDecay.getCurrentValue(),
                             smoothedDamping.getCurrentValue(),
                             smoothedBassDecay.getCurrentValue(),
                             smoothedDiffusion.getCurrentValue(),
                             smoothedChorus.getCurrentValue());
    const float lowCutHz  = smoothedLowCut.getCurrentValue();
    const float highCutHz = smoothedHighCut.getCurrentValue();
    lowCutFilterL.setCutoffFrequency (lowCutHz);
    lowCutFilterR.setCutoffFrequency (lowCutHz);
    highCutFilterL.setCutoffFrequency (highCutHz);
    highCutFilterR.setCutoffFrequency (highCutHz);

    smoothedPreDelayMs.setTargetValue (preDelayParameter->load());
    smoothedWidth.setTargetValue (widthParameter->load() / 100.0f);
    smoothedMix.setTargetValue (mixParameter->load() / 100.0f);
    smoothedOutputGain.setTargetValue (juce::Decibels::decibelsToGain (outputParameter->load()));
    smoothedBypassGain.setTargetValue (bypassParameter->load() > 0.5f ? 0.0f : 1.0f);

    const float* inL = buffer.getReadPointer (0);
    const float* inR = numIn > 1 ? buffer.getReadPointer (1) : inL;
    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getWritePointer (1);

    for (int n = 0; n < numSamples; ++n)
    {
        const float preDelaySamples = (float) (smoothedPreDelayMs.getNextValue() / 1000.0 * currentSampleRate);
        const float width = smoothedWidth.getNextValue();
        const float mix = smoothedMix.getNextValue();
        const float outGain = smoothedOutputGain.getNextValue();
        const float wetAmt = smoothedBypassGain.getNextValue();

        const float dryL = inL[n], dryR = inR[n];

        // The reverb always runs, even while bypassed, so its state stays
        // live and un-bypassing never produces a click or a cold start.
        const float filteredL = lowCutFilterL.processSample (0, dryL);
        const float filteredR = lowCutFilterR.processSample (0, dryR);
        const float tankIn = (filteredL + filteredR) * 0.5f;
        preDelayLine.pushSample (0, tankIn);
        preDelayLine.setDelay (preDelaySamples);
        const float delayed = preDelayLine.popSample (0);

        float wetL = 0.0f, wetR = 0.0f;
        reverb.process (delayed, wetL, wetR);
        wetL = highCutFilterL.processSample (0, wetL);
        wetR = highCutFilterR.processSample (0, wetR);

        const float mid  = (wetL + wetR) * 0.5f;
        const float side = (wetL - wetR) * 0.5f * width;
        wetL = mid + side;
        wetR = mid - side;

        const float processedL = (dryL * (1.0f - mix) + wetL * mix) * outGain;
        const float processedR = (dryR * (1.0f - mix) + wetR * mix) * outGain;

        outL[n] = dryL * (1.0f - wetAmt) + processedL * wetAmt;
        outR[n] = dryR * (1.0f - wetAmt) + processedR * wetAmt;
    }
}

juce::AudioProcessorEditor* RetroVerb224AudioProcessor::createEditor()
{ return new RetroVerb224AudioProcessorEditor (*this); }

void RetroVerb224AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = apvts.copyState(); state.isValid())
    {
        std::unique_ptr<juce::XmlElement> xml (state.createXml());
        copyXmlToBinary (*xml, destData);
    }
}
void RetroVerb224AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
        lastPreset = -1;
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new RetroVerb224AudioProcessor(); }
