// Pattern engine — a line-for-line port of core/src/generate.ts.
//
// Rules of the port:
//   * same FNV-1a / mulberry32;
//   * exactly four draws per voice per step, in the same order;
//   * same integer arithmetic and rounding;
//   * digest() produces the same hex string as core/src/rng.ts.
//
// The parity CTest will tell you immediately if any of that drifts.

#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <string>

namespace jungle
{

constexpr int kSteps = 32;
constexpr int kVoices = 4;
constexpr int kPpq = 960;
constexpr int kTicksPerStep = 240;

enum class StyleId
{
    twoStep = 0,
    amen,
    halftime,
    ragga,
    roller
};

constexpr int kStyleCount = 5;

enum Voice
{
    kick = 0,
    snare,
    hat,
    perc
};

struct Step
{
    bool on = false;
    int velocity = 0;
    int micro = 0;
    int ratchet = 1;
};

struct Pattern
{
    StyleId style = StyleId::twoStep;
    std::uint32_t seed = 7;
    float temperature = 0.35f;
    float swing = 0.16f;
    float bpm = 174.0f;
    std::array<std::array<Step, kSteps>, kVoices> steps {};
};

const char* styleId (StyleId style);
const char* voiceId (int voice);
StyleId styleFromIndex (int index);
float defaultSwing (StyleId style);
float defaultBpm (StyleId style);

/** The only generator. Mirrors generate() in core/src/generate.ts. */
Pattern generate (StyleId style, std::uint32_t seed, float temperature,
                  float swing = -1.0f, float bpm = -1.0f);

/** Exactly the digest defined in docs/scaffolding/SPEC.md, 8 lowercase hex chars. */
std::string digest (const Pattern& pattern);

/** Late drift in ticks for a step, excluding swing. */
inline int stepTicks (const Pattern& pattern, int voice, int step)
{
    const int swing = (step % 2 == 1) ? (int) std::lround (pattern.swing * 80.0f) : 0;
    return step * kTicksPerStep + swing + pattern.steps[(size_t) voice][(size_t) step].micro;
}

} // namespace jungle
