// Polyphonic drum synth + host-synced sequencer. Pure C++17, no JUCE, so the
// offline render test can exercise the real audio path headlessly.
//
// Synthesis follows docs/scaffolding/VOICES.md; the sequencer follows
// docs/scaffolding/SPEC.md. Both are also implemented in web/src/audio/engine.ts.

#pragma once

#include "Pattern.h"

#include <array>
#include <atomic>
#include <cstdint>

namespace jungle
{

class Synth
{
public:
    void prepare (double sampleRate);
    void reset();

    void setPattern (const Pattern& pattern);
    void setDrive (float amount);       // 0..1
    void setGainDecibels (float db);

    /** Live MIDI: note 36/38/42/39, velocity 1..127. */
    void noteOn (int midiNote, int velocity);
    void allNotesOff();

    /**
     * Render one block. `ppq` is the host position (quarter notes) of the first
     * sample. When `transportPlaying` is false no new steps are scheduled but
     * tails keep ringing.
     */
    void render (float* left, float* right, int numSamples,
                 double bpm, double ppq, bool transportPlaying);

    int currentStep() const { return visibleStep.load (std::memory_order_relaxed); }

private:
    enum VoiceType { kick = 0, snare, hat, perc };

    struct Voice
    {
        bool active = false;
        int type = kick;
        float level = 0.0f;
        double ageSamples = 0.0;
        double sampleRate = 44100.0;

        float env = 0.0f;
        float envCoef = 0.0f;

        double phase = 0.0;
        double frequency = 155.0;
        double targetFrequency = 47.0;
        double glideCoef = 0.0;

        float noiseEnv = 0.0f;
        float noiseEnvCoef = 0.0f;
        float noiseGain = 0.0f;

        float noise2Env = 0.0f;
        float noise2EnvCoef = 0.0f;
        float noise2Gain = 0.0f;

        float svfLow = 0.0f;
        float svfBand = 0.0f;
        float svfLow2 = 0.0f;
        float svfBand2 = 0.0f;

        float hpIn = 0.0f;
        float hpOut = 0.0f;

        std::uint32_t rng = 0x1234567u;
        bool triangle = false;
    };

    struct Trigger
    {
        double ppq = 0.0;
        int voice = 0;
        int velocity = 0;
    };

    void startVoice (int type, int velocity);
    void enqueueStep (double boundaryPpq, int step);
    void resync (double ppq);

    float renderVoice (Voice& voice);
    float nextNoise (Voice& voice);
    static float svfBandpass (float input, float cutoff, float q,
                              double sampleRate, float& low, float& band);

    std::array<Voice, 24> voices {};
    std::array<Trigger, 160> queue {};
    int queueHead = 0;
    int queueTail = 0;

    Pattern pattern;
    double sampleRate = 44100.0;
    float drive = 0.35f;
    float gain = 1.0f;

    long long nextStepIndex = 0;
    double nextStepPpq = 0.0;
    bool wasPlaying = false;
    double lastPpq = -1.0;
    std::uint32_t noiseCounter = 1;

    std::atomic<int> visibleStep { -1 };
};

} // namespace jungle
