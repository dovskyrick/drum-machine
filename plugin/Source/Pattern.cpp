#include "Pattern.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <utility>

namespace jungle
{

namespace
{
    struct StyleTable
    {
        std::array<int, kSteps> base[kVoices] {};
        std::array<bool, kSteps> anchor[kVoices] {};
        float add[kVoices] {};
        float remove[kVoices] {};
        float ratchet[kVoices] {};
        float humanize = 16.0f;
        float swing = 0.16f;
        float bpm = 174.0f;
    };

    std::array<int, kSteps> hits (std::initializer_list<std::pair<int, int>> list)
    {
        std::array<int, kSteps> row {};
        row.fill (0);
        for (const auto& item : list)
            if (item.first >= 0 && item.first < kSteps)
                row[(size_t) item.first] = item.second;
        return row;
    }

    std::array<int, kSteps> eighths (int onBeat, int offBeat)
    {
        std::array<int, kSteps> row {};
        row.fill (0);
        for (int step = 0; step < kSteps; step += 2)
            row[(size_t) step] = (step % 4 == 0) ? onBeat : offBeat;
        return row;
    }

    std::array<int, kSteps> sixteenths (int accent, int weak)
    {
        std::array<int, kSteps> row {};
        row.fill (0);
        for (int step = 0; step < kSteps; ++step)
            row[(size_t) step] = (step % 4 == 0) ? accent : (step % 2 == 0 ? accent - 8 : weak);
        return row;
    }

    std::array<bool, kSteps> marks (std::initializer_list<int> list)
    {
        std::array<bool, kSteps> row {};
        row.fill (false);
        for (int step : list)
            if (step >= 0 && step < kSteps)
                row[(size_t) step] = true;
        return row;
    }

    const StyleTable& table (StyleId style)
    {
        static const StyleTable twoStep = [] {
            StyleTable t;
            t.base[kick] = hits ({ { 0, 116 }, { 10, 86 }, { 16, 116 }, { 26, 86 } });
            t.base[snare] = hits ({ { 4, 120 }, { 12, 120 }, { 20, 120 }, { 28, 120 } });
            t.base[hat] = eighths (78, 62);
            t.base[perc] = hits ({});
            t.anchor[kick] = marks ({ 0, 16 });
            t.anchor[snare] = marks ({ 4, 12, 20, 28 });
            t.add[kick] = 0.12f; t.add[snare] = 0.20f; t.add[hat] = 0.34f; t.add[perc] = 0.30f;
            t.remove[kick] = 0.10f; t.remove[snare] = 0.06f; t.remove[hat] = 0.22f; t.remove[perc] = 0.20f;
            t.ratchet[kick] = 0.02f; t.ratchet[snare] = 0.06f; t.ratchet[hat] = 0.20f; t.ratchet[perc] = 0.05f;
            t.humanize = 16.0f; t.swing = 0.16f; t.bpm = 174.0f;
            return t;
        }();

        static const StyleTable amen = [] {
            StyleTable t;
            t.base[kick] = hits ({ { 0, 118 }, { 6, 96 }, { 10, 104 }, { 16, 118 }, { 22, 96 }, { 26, 104 } });
            t.base[snare] = hits ({ { 4, 120 }, { 11, 44 }, { 12, 120 }, { 20, 120 }, { 27, 44 }, { 28, 120 } });
            t.base[hat] = eighths (74, 58);
            t.base[perc] = hits ({ { 15, 46 }, { 31, 46 } });
            t.anchor[kick] = marks ({ 0, 16 });
            t.anchor[snare] = marks ({ 4, 12, 20, 28 });
            t.add[kick] = 0.18f; t.add[snare] = 0.32f; t.add[hat] = 0.40f; t.add[perc] = 0.34f;
            t.remove[kick] = 0.12f; t.remove[snare] = 0.10f; t.remove[hat] = 0.24f; t.remove[perc] = 0.24f;
            t.ratchet[kick] = 0.02f; t.ratchet[snare] = 0.12f; t.ratchet[hat] = 0.24f; t.ratchet[perc] = 0.06f;
            t.humanize = 28.0f; t.swing = 0.22f; t.bpm = 172.0f;
            return t;
        }();

        static const StyleTable halftime = [] {
            StyleTable t;
            t.base[kick] = hits ({ { 0, 122 }, { 16, 122 } });
            t.base[snare] = hits ({ { 8, 122 }, { 24, 122 } });
            t.base[hat] = eighths (66, 52);
            t.base[perc] = hits ({ { 23, 44 } });
            t.anchor[kick] = marks ({ 0, 16 });
            t.anchor[snare] = marks ({ 8, 24 });
            t.add[kick] = 0.09f; t.add[snare] = 0.14f; t.add[hat] = 0.44f; t.add[perc] = 0.40f;
            t.remove[kick] = 0.06f; t.remove[snare] = 0.04f; t.remove[hat] = 0.26f; t.remove[perc] = 0.24f;
            t.ratchet[kick] = 0.01f; t.ratchet[snare] = 0.05f; t.ratchet[hat] = 0.18f; t.ratchet[perc] = 0.04f;
            t.humanize = 10.0f; t.swing = 0.08f; t.bpm = 174.0f;
            return t;
        }();

        static const StyleTable ragga = [] {
            StyleTable t;
            t.base[kick] = hits ({ { 0, 118 }, { 7, 92 }, { 10, 100 }, { 16, 118 }, { 23, 92 }, { 26, 100 } });
            t.base[snare] = hits ({ { 4, 118 }, { 6, 40 }, { 12, 118 }, { 14, 44 },
                                    { 20, 118 }, { 22, 40 }, { 28, 118 }, { 30, 44 } });
            t.base[hat] = sixteenths (70, 46);
            t.base[perc] = hits ({ { 15, 48 }, { 31, 48 } });
            t.anchor[kick] = marks ({ 0, 16 });
            t.anchor[snare] = marks ({ 4, 12, 20, 28 });
            t.add[kick] = 0.16f; t.add[snare] = 0.30f; t.add[hat] = 0.46f; t.add[perc] = 0.40f;
            t.remove[kick] = 0.10f; t.remove[snare] = 0.08f; t.remove[hat] = 0.28f; t.remove[perc] = 0.24f;
            t.ratchet[kick] = 0.02f; t.ratchet[snare] = 0.10f; t.ratchet[hat] = 0.22f; t.ratchet[perc] = 0.06f;
            t.humanize = 24.0f; t.swing = 0.28f; t.bpm = 176.0f;
            return t;
        }();

        static const StyleTable roller = [] {
            StyleTable t;
            t.base[kick] = hits ({ { 0, 116 }, { 8, 84 }, { 16, 116 }, { 24, 84 } });
            t.base[snare] = hits ({ { 4, 120 }, { 12, 120 }, { 20, 120 }, { 28, 120 } });
            t.base[hat] = sixteenths (64, 42);
            t.base[perc] = hits ({ { 15, 42 }, { 31, 42 } });
            t.anchor[kick] = marks ({ 0, 16 });
            t.anchor[snare] = marks ({ 4, 12, 20, 28 });
            t.add[kick] = 0.12f; t.add[snare] = 0.18f; t.add[hat] = 0.42f; t.add[perc] = 0.30f;
            t.remove[kick] = 0.12f; t.remove[snare] = 0.06f; t.remove[hat] = 0.20f; t.remove[perc] = 0.20f;
            t.ratchet[kick] = 0.01f; t.ratchet[snare] = 0.05f; t.ratchet[hat] = 0.26f; t.ratchet[perc] = 0.04f;
            t.humanize = 12.0f; t.swing = 0.12f; t.bpm = 174.0f;
            return t;
        }();

        switch (style)
        {
            case StyleId::amen:     return amen;
            case StyleId::halftime: return halftime;
            case StyleId::ragga:    return ragga;
            case StyleId::roller:   return roller;
            case StyleId::twoStep:
            default:                return twoStep;
        }
    }

    /** JavaScript Math.round: halves go toward +infinity, not away from zero. */
    inline int jsRound (double value)
    {
        return (int) std::floor (value + 0.5);
    }

    inline std::uint32_t fnv1a (const std::string& text)
    {
        std::uint32_t hash = 2166136261u;
        for (unsigned char c : text)
        {
            hash ^= (std::uint32_t) c;
            hash *= 16777619u;
        }
        return hash;
    }

    struct Rng
    {
        std::uint32_t state;

        explicit Rng (std::uint32_t seed) : state (seed) {}

        double next()
        {
            state += 0x6d2b79f5u;
            std::uint32_t t = state;
            t = (std::uint32_t) ((t ^ (t >> 15)) * (t | 1u));
            t ^= (std::uint32_t) (t + (t ^ (t >> 7)) * (t | 61u));
            return (double) ((t ^ (t >> 14))) / 4294967296.0;
        }
    };

    float positionWeight (int voice, int step)
    {
        const int pos = step % 4;
        switch (voice)
        {
            case snare: return pos == 3 ? 1.0f : pos == 1 ? 0.15f : 0.05f;
            case hat:   return pos == 2 ? 1.0f : pos == 0 ? 0.55f : 0.70f;
            case perc:  return pos == 3 ? 1.0f : pos == 2 ? 0.40f : 0.10f;
            case kick:
            default:    return pos == 3 ? 0.50f : pos == 2 ? 0.20f : 0.05f;
        }
    }
} // namespace

const char* styleId (StyleId style)
{
    switch (style)
    {
        case StyleId::amen:     return "amen";
        case StyleId::halftime: return "halftime";
        case StyleId::ragga:    return "ragga";
        case StyleId::roller:   return "roller";
        case StyleId::twoStep:
        default:                return "two-step";
    }
}

const char* voiceId (int voice)
{
    switch (voice)
    {
        case snare: return "snare";
        case hat:   return "hat";
        case perc:  return "perc";
        case kick:
        default:    return "kick";
    }
}

StyleId styleFromIndex (int index)
{
    switch (index)
    {
        case 1: return StyleId::amen;
        case 2: return StyleId::halftime;
        case 3: return StyleId::ragga;
        case 4: return StyleId::roller;
        default: return StyleId::twoStep;
    }
}

float defaultSwing (StyleId style) { return table (style).swing; }
float defaultBpm (StyleId style) { return table (style).bpm; }

Pattern generate (StyleId style, std::uint32_t seed, float temperature, float swing, float bpm)
{
    const StyleTable& t = table (style);

    Pattern pattern;
    pattern.style = style;
    pattern.seed = seed;
    pattern.temperature = std::clamp (temperature, 0.0f, 1.0f);
    pattern.swing = std::clamp (swing < 0.0f ? t.swing : swing, 0.0f, 1.0f);
    pattern.bpm = std::clamp (bpm < 0.0f ? t.bpm : bpm, 40.0f, 300.0f);

    const int tempHundredths = (int) std::lround ((double) pattern.temperature * 100.0);
    const std::string seedText = std::string (styleId (style)) + ":"
                               + std::to_string (seed) + ":"
                               + std::to_string (tempHundredths);
    Rng rng (fnv1a (seedText));

    const float T = pattern.temperature;

    for (int v = 0; v < kVoices; ++v)
    {
        for (int s = 0; s < kSteps; ++s)
        {
            // Fixed draw count, fixed order. Mirrors generate() in TypeScript.
            const double u1 = rng.next();
            const double u2 = rng.next();
            const double u3 = rng.next();
            const double u4 = rng.next();

            const int base = t.base[v][(size_t) s];
            const bool anchor = t.anchor[v][(size_t) s];

            bool on = base > 0;
            int velocity = base;
            int micro = 0;
            int ratchet = 1;

            if (! anchor)
            {
                const float w = positionWeight (v, s);

                if (on)
                {
                    on = u1 >= (double) T * t.remove[v] * w;
                    if (! on)
                        velocity = 0;
                }
                else if (u1 < (double) T * t.add[v] * w)
                {
                    on = true;
                    velocity = 30 + (int) std::floor (u3 * 24.0);
                }

                if (on)
                {
                    const double jitter = std::round ((u3 * 2.0 - 1.0) * (double) T * 22.0);
                    velocity = std::clamp (jsRound ((double) velocity + jitter), 20, 127);
                    micro = (int) std::floor (u2 * (double) T * t.humanize);
                    if (u4 < (double) T * (double) T * t.ratchet[v])
                        ratchet = (u2 < 0.5 ? 2 : 3);
                }
            }

            auto& step = pattern.steps[(size_t) v][(size_t) s];
            step.on = on;
            step.velocity = on ? velocity : 0;
            step.micro = on ? micro : 0;
            step.ratchet = on ? ratchet : 1;
        }
    }

    return pattern;
}

std::string digest (const Pattern& pattern)
{
    std::string text;
    char buffer[64];

    for (int v = 0; v < kVoices; ++v)
    {
        for (int s = 0; s < kSteps; ++s)
        {
            const auto& step = pattern.steps[(size_t) v][(size_t) s];
            std::snprintf (buffer, sizeof (buffer), "%d,%d,%d,%d,%d,%d;",
                           v, s, step.on ? 1 : 0, step.velocity, step.micro, step.ratchet);
            text += buffer;
        }
    }

    std::snprintf (buffer, sizeof (buffer), "%08x", fnv1a (text));
    return std::string (buffer);
}

} // namespace jungle
