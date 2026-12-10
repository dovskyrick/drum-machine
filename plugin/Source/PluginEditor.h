#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <memory>

#include "PluginProcessor.h"

class JungleMachineEditor : public juce::AudioProcessorEditor,
                            private juce::Timer
{
public:
    explicit JungleMachineEditor (JungleMachineProcessor&);
    ~JungleMachineEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Grid;

    void timerCallback() override;
    void configureKnob (juce::Slider& slider);

    JungleMachineProcessor& processor;

    std::unique_ptr<juce::LookAndFeel_V4> look;
    std::unique_ptr<Grid> grid;

    juce::ComboBox styleBox;
    juce::TextButton dice { "randomise" };
    juce::Slider temperature;
    juce::Slider swing;
    juce::Slider drive;
    juce::Slider gain;
    juce::Slider seed;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::unique_ptr<SliderAttachment> temperatureAttachment;
    std::unique_ptr<SliderAttachment> swingAttachment;
    std::unique_ptr<SliderAttachment> driveAttachment;
    std::unique_ptr<SliderAttachment> gainAttachment;
    std::unique_ptr<SliderAttachment> seedAttachment;
    std::unique_ptr<ComboBoxAttachment> styleAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JungleMachineEditor)
};
