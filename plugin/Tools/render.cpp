// Headless test tool: no JUCE, no display, no audio device.
//
//   RenderTest --digest two-step 7 0.35
//   RenderTest --render /tmp/amen.wav amen 42 0.6
//
// CTest uses the first for the cross-language parity check and the second to
// prove the real synth path produces audio.

#include "Pattern.h"
#include "Synth.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace
{
    jungle::StyleId parseStyle (const std::string& text)
    {
        if (text == "amen") return jungle::StyleId::amen;
        if (text == "halftime") return jungle::StyleId::halftime;
        if (text == "ragga") return jungle::StyleId::ragga;
        if (text == "roller") return jungle::StyleId::roller;
        return jungle::StyleId::twoStep;
    }

    void writeU16 (std::ofstream& stream, std::uint16_t value)
    {
        const char bytes[2] = { (char) (value & 0xff), (char) ((value >> 8) & 0xff) };
        stream.write (bytes, 2);
    }

    void writeU32 (std::ofstream& stream, std::uint32_t value)
    {
        const char bytes[4] = { (char) (value & 0xff), (char) ((value >> 8) & 0xff),
                                (char) ((value >> 16) & 0xff), (char) ((value >> 24) & 0xff) };
        stream.write (bytes, 4);
    }

    bool writeWav (const std::string& path, const std::vector<float>& samples, int sampleRate)
    {
        std::ofstream stream (path, std::ios::binary);
        if (! stream)
            return false;

        const std::uint32_t dataBytes = (std::uint32_t) (samples.size() * 2);
        stream.write ("RIFF", 4);
        writeU32 (stream, 36 + dataBytes);
        stream.write ("WAVE", 4);
        stream.write ("fmt ", 4);
        writeU32 (stream, 16);
        writeU16 (stream, 1);  // PCM
        writeU16 (stream, 1);  // mono
        writeU32 (stream, (std::uint32_t) sampleRate);
        writeU32 (stream, (std::uint32_t) (sampleRate * 2));
        writeU16 (stream, 2);
        writeU16 (stream, 16);
        stream.write ("data", 4);
        writeU32 (stream, dataBytes);

        for (float value : samples)
        {
            const float clamped = std::clamp (value, -1.0f, 1.0f);
            const std::int16_t pcm = (std::int16_t) std::lround (clamped * 32767.0f);
            writeU16 (stream, (std::uint16_t) pcm);
        }

        return true;
    }

    int usage()
    {
        std::fprintf (stderr,
                      "usage:\n"
                      "  RenderTest --digest <style> <seed> <temperature>\n"
                      "  RenderTest --render <out.wav> <style> <seed> <temperature>\n");
        return 2;
    }
} // namespace

int main (int argc, char** argv)
{
    if (argc < 5)
        return usage();

    const std::string mode = argv[1];

    if (mode == "--digest")
    {
        const auto style = parseStyle (argv[2]);
        const auto seed = (std::uint32_t) std::strtoul (argv[3], nullptr, 10);
        const float temperature = (float) std::atof (argv[4]);
        const auto pattern = jungle::generate (style, seed, temperature);
        std::printf ("style=%s seed=%u temperature=%.2f digest=%s\n",
                     jungle::styleId (style), seed, temperature, jungle::digest (pattern).c_str());
        return 0;
    }

    if (mode == "--render")
    {
        const std::string path = argv[2];
        const auto style = parseStyle (argv[3]);
        const auto seed = (std::uint32_t) std::strtoul (argv[4], nullptr, 10);
        const float temperature = (float) std::atof (argv[5]);

        constexpr int sampleRate = 48000;
        constexpr double bpm = 174.0;
        constexpr double seconds = 8.0;

        auto pattern = jungle::generate (style, seed, temperature, -1.0f, (float) bpm);
        jungle::Synth synth;
        synth.prepare (sampleRate);
        synth.setPattern (pattern);
        synth.setDrive (0.35f);
        synth.setGainDecibels (0.0f);

        const int totalSamples = (int) (seconds * sampleRate);
        std::vector<float> output;
        output.reserve ((size_t) totalSamples);

        std::vector<float> left ((size_t) 512), right ((size_t) 512);
        const double ppqPerSample = bpm / 60.0 / sampleRate;
        double ppq = 0.0;

        for (int written = 0; written < totalSamples; written += 512)
        {
            const int block = std::min (512, totalSamples - written);
            synth.render (left.data(), right.data(), block, bpm, ppq, true);

            for (int i = 0; i < block; ++i)
                output.push_back (right[(size_t) i]);

            ppq += (double) block * ppqPerSample;
        }

        double sumSquares = 0.0;
        float peak = 0.0f;
        double sum = 0.0;
        for (float value : output)
        {
            peak = std::max (peak, std::abs (value));
            sumSquares += (double) value * (double) value;
            sum += value;
        }

        const double rms = std::sqrt (sumSquares / (double) output.size());
        const bool wrote = writeWav (path, output, sampleRate);

        std::printf ("style=%s seed=%u temperature=%.2f digest=%s peak=%.4f rms=%.4f samples=%zu wav=%s\n",
                     jungle::styleId (style), seed, temperature,
                     jungle::digest (pattern).c_str(), peak, rms, output.size(), wrote ? "ok" : "failed");

        if (! wrote || peak < 0.02f || rms < 0.002)
        {
            std::fprintf (stderr, "render produced silence or failed to write\n");
            return 1;
        }

        std::printf ("ok\n");
        return 0;
    }

    return usage();
}
