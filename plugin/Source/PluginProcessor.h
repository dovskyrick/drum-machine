#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>
#include <cstdint>

#include "Pattern.h"
#include "Synth.h"

class JungleMachineProcessor : public juce::AudioProcessor,
                               private juce::AudioProcessorValueTreeState::Listener,
                               private juce::AsyncUpdater
{
public:
    JungleMachineProcessor();
    ~JungleMachineProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Jungle Machine"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "init"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destination) override;
    void setStateInformation (const void* data, int size) override;

    juce::AudioProcessorValueTreeState& getState() { return state; }
    static juce::StringArray styleNames();

    jungle::Pattern getPatternCopy() const;
    void applyStep (int voice, int step, bool on);
    void randomizeSeed();
    int getCurrentStep() const { return synth.currentStep(); }
    juce::String getDigest() const;

private:
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void handleAsyncUpdate() override;
    void regenerate();
    void publish (const jungle::Pattern& pattern);
    void syncPatternToAudio();

    juce::AudioProcessorValueTreeState state;
    jungle::Synth synth;

    mutable juce::SpinLock patternLock;
    jungle::Pattern sharedPattern;
    std::atomic<std::uint32_t> patternVersion { 1 };
    std::uint32_t audioVersion = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JungleMachineProcessor)
};
