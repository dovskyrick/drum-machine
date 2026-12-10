#include "Synth.h"

#include <algorithm>
#include <cmath>

namespace jungle
{

namespace
{
    constexpr double kTwoPi = 6.283185307179586;
    constexpr float kMix[4] = { 1.0f, 0.85f, 0.5f, 0.6f };
    constexpr float kMaster = 0.42f;

    float levelFor (int velocity)
    {
        const float v = std::clamp (velocity, 1, 127) / 127.0f;
        return std::pow (v, 1.4f);
    }
} // namespace

void Synth::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    reset();
}

void Synth::reset()
{
    for (auto& voice : voices)
    {
        voice = Voice {};
        voice.sampleRate = sampleRate;
    }

    queueHead = 0;
    queueTail = 0;
    nextStepIndex = 0;
    nextStepPpq = 0.0;
    wasPlaying = false;
    lastPpq = -1.0;
    visibleStep.store (-1, std::memory_order_relaxed);
}

void Synth::setPattern (const Pattern& newPattern)
{
    pattern = newPattern;
}

void Synth::setDrive (float amount)
{
    drive = std::clamp (amount, 0.0f, 1.0f);
}

void Synth::setGainDecibels (float db)
{
    gain = std::pow (10.0f, std::clamp (db, -36.0f, 12.0f) / 20.0f);
}

void Synth::noteOn (int midiNote, int velocity)
{
    switch (midiNote)
    {
        case 36: startVoice (kick, velocity); break;
        case 38: startVoice (snare, velocity); break;
        case 42: startVoice (hat, velocity); break;
        case 39: startVoice (perc, velocity); break;
        default: break;
    }
}

void Synth::allNotesOff()
{
    for (auto& voice : voices)
        voice.active = false;
}

void Synth::startVoice (int type, int velocity)
{
    Voice* target = nullptr;
    float quietest = 1.0e9f;

    for (auto& voice : voices)
    {
        if (! voice.active)
        {
            target = &voice;
            break;
        }
        if (voice.env < quietest)
        {
            quietest = voice.env;
            target = &voice;
        }
    }

    if (target == nullptr)
        return;

    Voice v;
    v.active = true;
    v.type = type;
    v.level = levelFor (velocity) * kMix[type];
    v.sampleRate = sampleRate;
    v.ageSamples = 0.0;
    v.rng = (noiseCounter += 0x9e3779b9u) | 1u;
    v.triangle = (type == snare);

    const double sr = sampleRate;

    switch (type)
    {
        case kick:
            v.frequency = 155.0; v.targetFrequency = 47.0;
            v.glideCoef = std::exp (-1.0 / (0.032 * sr));
            v.envCoef = (float) std::exp (-1.0 / (0.300 * sr));
            v.noiseEnvCoef = (float) std::exp (-1.0 / (0.004 * sr));
            v.noiseGain = 0.22f;
            v.svfLow = v.svfBand = 0.0f;
            break;

        case snare:
            v.frequency = 190.0; v.targetFrequency = 165.0;
            v.glideCoef = std::exp (-1.0 / (0.050 * sr));
            v.envCoef = (float) std::exp (-1.0 / (0.160 * sr));
            v.noiseEnvCoef = (float) std::exp (-1.0 / (0.130 * sr));
            v.noiseGain = 0.70f;
            v.noise2EnvCoef = (float) std::exp (-1.0 / (0.070 * sr));
            v.noise2Gain = 0.24f;
            break;

        case hat:
            v.envCoef = (float) std::exp (-1.0 / (0.028 * sr));
            v.noiseEnvCoef = (float) std::exp (-1.0 / (0.028 * sr));
            v.noiseGain = 0.45f;
            break;

        case perc:
        default:
            v.frequency = 430.0; v.targetFrequency = 300.0;
            v.glideCoef = std::exp (-1.0 / (0.040 * sr));
            v.envCoef = (float) std::exp (-1.0 / (0.090 * sr));
            v.noiseEnvCoef = (float) std::exp (-1.0 / (0.055 * sr));
            v.noiseGain = 0.60f;
            break;
    }

    v.env = 1.0f;
    v.noiseEnv = 1.0f;
    v.noise2Env = 1.0f;
    *target = v;
}

float Synth::nextNoise (Voice& voice)
{
    std::uint32_t x = voice.rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    voice.rng = x;
    return (float) ((double) x / 4294967295.0) * 2.0f - 1.0f;
}

float Synth::svfBandpass (float input, float cutoff, float q,
                          double sr, float& low, float& band)
{
    const float f = std::clamp ((float) (2.0 * std::sin (3.141592653589793 * cutoff / sr)), 0.0f, 1.4f);
    const float damp = std::clamp (1.0f / std::max (0.5f, q), 0.0f, 2.0f);
    low += f * band;
    const float high = input - low - damp * band;
    band += f * high;
    return band;
}

float Synth::renderVoice (Voice& voice)
{
    if (! voice.active)
        return 0.0f;

    voice.ageSamples += 1.0;
    const double sr = voice.sampleRate;
    const float attack = (float) std::min (1.0, voice.ageSamples / (0.002 * sr));

    float output = 0.0f;

    // Tonal body
    if (voice.type != hat)
    {
        voice.frequency += (voice.targetFrequency - voice.frequency) * (1.0 - voice.glideCoef);
        voice.phase += kTwoPi * voice.frequency / sr;
        if (voice.phase > kTwoPi)
            voice.phase -= kTwoPi;

        float tone;
        if (voice.triangle)
        {
            const double p = voice.phase / kTwoPi;
            tone = (float) (4.0 * std::abs (p - 0.5) - 1.0);
        }
        else
        {
            tone = (float) std::sin (voice.phase);
        }

        output += tone * voice.env * attack * voice.level;
    }

    // Noise layer 1
    if (voice.noiseGain > 0.0f)
    {
        const float noise = nextNoise (voice);
        float shaped;

        if (voice.type == kick)
        {
            const float a = (float) std::exp (-kTwoPi * 1800.0 / sr);
            shaped = a * (voice.hpOut + noise - voice.hpIn);
            voice.hpIn = noise;
            voice.hpOut = shaped;
        }
        else if (voice.type == hat)
        {
            const float a = (float) std::exp (-kTwoPi * 7500.0 / sr);
            shaped = a * (voice.hpOut + noise - voice.hpIn);
            voice.hpIn = noise;
            voice.hpOut = shaped;
        }
        else
        {
            const float cutoff = (voice.type == snare) ? 1900.0f : 1100.0f;
            const float q = (voice.type == snare) ? 0.9f : 3.5f;
            shaped = svfBandpass (noise, cutoff, q, sr, voice.svfLow, voice.svfBand);
        }

        output += shaped * voice.noiseEnv * attack * voice.noiseGain * voice.level;
    }

    // Noise layer 2 (snare rattle)
    if (voice.noise2Gain > 0.0f)
    {
        const float noise = nextNoise (voice);
        const float shaped = svfBandpass (noise, 5200.0f, 1.2f, sr, voice.svfLow2, voice.svfBand2);
        output += shaped * voice.noise2Env * attack * voice.noise2Gain * voice.level;
    }

    voice.env *= voice.envCoef;
    voice.noiseEnv *= voice.noiseEnvCoef;
    voice.noise2Env *= voice.noise2EnvCoef;

    if (voice.env < 1.0e-5f && voice.noiseEnv < 1.0e-5f && voice.noise2Env < 1.0e-5f)
    {
        voice.active = false;
        voice.env = voice.noiseEnv = voice.noise2Env = 0.0f;
    }

    return output;
}

void Synth::resync (double ppq)
{
    nextStepIndex = (long long) std::floor (ppq / 0.25 + 1.0e-9);
    nextStepPpq = (double) nextStepIndex * 0.25;
    if (nextStepPpq < ppq - 1.0e-9)
    {
        nextStepIndex += 1;
        nextStepPpq += 0.25;
    }
    queueHead = queueTail = 0;
    lastPpq = ppq;
    wasPlaying = true;
}

void Synth::enqueueStep (double boundaryPpq, int step)
{
    for (int v = 0; v < kVoices; ++v)
    {
        const auto& cell = pattern.steps[(size_t) v][(size_t) step];
        if (! cell.on)
            continue;

        const int offsetTicks = stepTicks (pattern, v, step) - step * kTicksPerStep;
        const double time = boundaryPpq + (double) offsetTicks / (double) kPpq;

        const int next = (queueTail + 1) % (int) queue.size();
        if (next == queueHead)
            return;

        queue[(size_t) queueTail] = Trigger { time, v, cell.velocity };
        queueTail = next;
    }
}

void Synth::render (float* left, float* right, int numSamples,
                    double bpm, double ppq, bool transportPlaying)
{
    const double safeBpm = std::clamp (bpm, 20.0, 400.0);
    const double ppqPerSample = safeBpm / 60.0 / sampleRate;
    const double blockEnd = ppq + (double) numSamples * ppqPerSample;
    const float driveK = 1.0f + drive * 3.5f;
    const float driveNorm = 1.0f / std::tanh (driveK);

    if (transportPlaying)
    {
        if (! wasPlaying || ppq < lastPpq - 0.001 || ppq > lastPpq + 4.0)
            resync (ppq);

        while (nextStepPpq < blockEnd + 0.25)
        {
            enqueueStep (nextStepPpq, (int) (nextStepIndex % kSteps));
            nextStepIndex += 1;
            nextStepPpq += 0.25;
        }
    }
    else
    {
        wasPlaying = false;
        visibleStep.store (-1, std::memory_order_relaxed);
        queueHead = queueTail = 0;
    }

    double position = ppq;

    for (int i = 0; i < numSamples; ++i)
    {
        while (queueHead != queueTail && queue[(size_t) queueHead].ppq <= position)
        {
            const auto& trigger = queue[(size_t) queueHead];
            startVoice (trigger.voice, trigger.velocity);
            visibleStep.store ((int) (std::floor (trigger.ppq / 0.25 + 1.0e-9)) % kSteps,
                               std::memory_order_relaxed);
            queueHead = (queueHead + 1) % (int) queue.size();
        }

        float sum = 0.0f;
        for (auto& voice : voices)
            sum += renderVoice (voice);

        sum *= kMaster;

        float shaped = (drive > 0.001f) ? std::tanh (sum * driveK) * driveNorm : sum;
        shaped = std::clamp (shaped * gain, -0.98f, 0.98f);

        left[i] = shaped;
        right[i] = shaped;

        position += ppqPerSample;
    }

    lastPpq = blockEnd;
}

} // namespace jungle
