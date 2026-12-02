#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class RetroVerb224AudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RetroVerb224AudioProcessorEditor (RetroVerb224AudioProcessor& processor);
    ~RetroVerb224AudioProcessorEditor() override;
    void paint (juce::Graphics& g) override;
    void resized() override;
private:
    void timerCallback() override;
    void setupRotarySlider (juce::Slider& slider, juce::Label& label,
                            const juce::String& name, int textBoxWidth, int textBoxHeight);
    RetroVerb224AudioProcessor& audioProcessor;
    juce::Label titleLabel, programLabel, presetLabel, versionLabel;
    juce::ComboBox programBox, presetBox;
    juce::ToggleButton powerToggle { "ON" };
    struct SliderWithLabel { juce::Slider slider; juce::Label label; };
    SliderWithLabel decaySlider, preDelaySlider, bassDecaySlider, dampingSlider,
                    diffusionSlider, chorusSlider, lowCutSlider, highCutSlider,
                    widthSlider, mixSlider, outputSlider;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SliderAttachment> decayAttachment, preDelayAttachment, bassDecayAttachment,
                                      dampingAttachment, diffusionAttachment, chorusAttachment,
                                      lowCutAttachment, highCutAttachment, widthAttachment,
                                      mixAttachment, outputAttachment;
    std::unique_ptr<ComboBoxAttachment> programAttachment, presetAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RetroVerb224AudioProcessorEditor)
};
