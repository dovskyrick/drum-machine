#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

namespace
{
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;

        parameters.push_back (std::make_unique<juce::AudioParameterFloat> (
            "temperature", "Temperature",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.35f));

        parameters.push_back (std::make_unique<juce::AudioParameterFloat> (
            "swing", "Swing",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.16f));

        parameters.push_back (std::make_unique<juce::AudioParameterFloat> (
            "drive", "Drive",
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.35f));

        parameters.push_back (std::make_unique<juce::AudioParameterFloat> (
            "gain", "Gain",
            juce::NormalisableRange<float> (-24.0f, 6.0f, 0.1f), 0.0f));

        parameters.push_back (std::make_unique<juce::AudioParameterChoice> (
            "style", "Style", JungleMachineProcessor::styleNames(), 0));

        parameters.push_back (std::make_unique<juce::AudioParameterInt> (
            "seed", "Seed", 0, 999999, 7));

        return { parameters.begin(), parameters.end() };
    }

    juce::String encodePattern (const jungle::Pattern& pattern)
    {
        juce::String text;
        text << (int) pattern.style << "|" << (int) pattern.seed << "|";
        text << juce::String (pattern.temperature, 3) << "|";
        text << juce::String (pattern.swing, 3) << "|";
        text << juce::String (pattern.bpm, 2) << "|";

        for (int v = 0; v < jungle::kVoices; ++v)
        {
            if (v > 0)
                text << ";";

            for (int s = 0; s < jungle::kSteps; ++s)
            {
                if (s > 0)
                    text << ",";

                const auto& step = pattern.steps[(size_t) v][(size_t) s];
                text << (step.on ? 1 : 0) << ":" << step.velocity << ":" << step.micro << ":" << step.ratchet;
            }
        }

        return text;
    }

    bool decodePattern (const juce::String& text, jungle::Pattern& pattern)
    {
        // Split header (first five fields) from the voice data at the fifth pipe.
        int pipes = 0;
        int split = -1;
        for (int i = 0; i < text.length(); ++i)
        {
            if (text[i] == '|')
            {
                ++pipes;
                if (pipes == 5)
                {
                    split = i;
                    break;
                }
            }
        }

        if (split < 0)
            return false;

        auto head = juce::StringArray::fromTokens (text.substring (0, split), "|", "");
        if (head.size() < 5)
            return false;

        pattern.style = jungle::styleFromIndex (head[0].getIntValue());
        pattern.seed = (std::uint32_t) head[1].getIntValue();
        pattern.temperature = head[2].getFloatValue();
        pattern.swing = head[3].getFloatValue();
        pattern.bpm = head[4].getFloatValue();

        auto voices = juce::StringArray::fromTokens (text.substring (split + 1), ";", "");
        if (voices.size() != jungle::kVoices)
            return false;

        for (int v = 0; v < jungle::kVoices; ++v)
        {
            auto steps = juce::StringArray::fromTokens (voices[v], ",", "");
            if (steps.size() != jungle::kSteps)
                return false;

            for (int s = 0; s < jungle::kSteps; ++s)
            {
                auto fields = juce::StringArray::fromTokens (steps[s], ":", "");
                if (fields.size() != 4)
                    return false;

                auto& step = pattern.steps[(size_t) v][(size_t) s];
                step.on = fields[0].getIntValue() != 0;
                step.velocity = fields[1].getIntValue();
                step.micro = fields[2].getIntValue();
                step.ratchet = juce::jmax (1, fields[3].getIntValue());
            }
        }

        return true;
    }

    float readParam (juce::AudioProcessorValueTreeState& state, const char* id)
    {
        if (auto* value = state.getRawParameterValue (id))
            return value->load();
        return 0.0f;
    }
} // namespace

juce::StringArray JungleMachineProcessor::styleNames()
{
    return { "two-step", "amen", "halftime", "ragga", "roller" };
}

JungleMachineProcessor::JungleMachineProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "PARAMETERS", createLayout())
{
    for (const char* id : { "temperature", "swing", "style", "seed" })
        state.addParameterListener (id, this);

    regenerate();
}

JungleMachineProcessor::~JungleMachineProcessor()
{
    for (const char* id : { "temperature", "swing", "style", "seed" })
        state.removeParameterListener (id, this);
}

void JungleMachineProcessor::prepareToPlay (double sampleRate, int)
{
    synth.prepare (sampleRate);
    syncPatternToAudio();
}

void JungleMachineProcessor::releaseResources()
{
}

void JungleMachineProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    syncPatternToAudio();

    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();
        if (message.isNoteOn())
            synth.noteOn (message.getNoteNumber(), message.getVelocity());
        else if (message.isAllNotesOff() || message.isAllSoundOff())
            synth.allNotesOff();
    }

    double bpm = 174.0;
    double ppq = 0.0;
    bool playing = false;

    if (auto* head = getPlayHead())
    {
        if (auto position = head->getPosition())
        {
            bpm = position->getBpm().orFallback (174.0);
            ppq = position->getPpqPosition().orFallback (0.0);
            playing = position->getIsPlaying();
        }
    }

    synth.setDrive (readParam (state, "drive"));
    synth.setGainDecibels (readParam (state, "gain"));

    const int numSamples = buffer.getNumSamples();
    if (buffer.getNumChannels() >= 2)
    {
        synth.render (buffer.getWritePointer (0), buffer.getWritePointer (1),
                      numSamples, bpm, ppq, playing);

        for (int channel = 2; channel < buffer.getNumChannels(); ++channel)
            buffer.clear (channel, 0, numSamples);
    }
    else if (buffer.getNumChannels() == 1)
    {
        synth.render (buffer.getWritePointer (0), buffer.getWritePointer (0),
                      numSamples, bpm, ppq, playing);
    }
}

juce::AudioProcessorEditor* JungleMachineProcessor::createEditor()
{
    return new JungleMachineEditor (*this);
}

void JungleMachineProcessor::parameterChanged (const juce::String&, float)
{
    triggerAsyncUpdate();
}

void JungleMachineProcessor::handleAsyncUpdate()
{
    regenerate();
}

void JungleMachineProcessor::regenerate()
{
    const auto style = jungle::styleFromIndex ((int) std::lround (readParam (state, "style")));
    const auto seed = (std::uint32_t) juce::jmax (0, (int) std::lround (readParam (state, "seed")));
    const float temperature = readParam (state, "temperature");
    const float swing = readParam (state, "swing");

    publish (jungle::generate (style, seed, temperature, swing, 174.0f));
}

void JungleMachineProcessor::publish (const jungle::Pattern& pattern)
{
    const juce::SpinLock::ScopedLockType lock (patternLock);
    sharedPattern = pattern;
    patternVersion.fetch_add (1, std::memory_order_release);
}

void JungleMachineProcessor::syncPatternToAudio()
{
    if (audioVersion == patternVersion.load (std::memory_order_acquire))
        return;

    const juce::SpinLock::ScopedTryLockType lock (patternLock);
    if (! lock.isLocked())
        return;

    const auto version = patternVersion.load (std::memory_order_acquire);
    synth.setPattern (sharedPattern);
    audioVersion = version;
}

jungle::Pattern JungleMachineProcessor::getPatternCopy() const
{
    const juce::SpinLock::ScopedLockType lock (patternLock);
    return sharedPattern;
}

void JungleMachineProcessor::applyStep (int voice, int step, bool on)
{
    if (voice < 0 || voice >= jungle::kVoices || step < 0 || step >= jungle::kSteps)
        return;

    {
        const juce::SpinLock::ScopedLockType lock (patternLock);
        auto& cell = sharedPattern.steps[(size_t) voice][(size_t) step];
        cell.on = on;
        cell.velocity = on ? (cell.velocity > 0 ? cell.velocity : 100) : 0;
        cell.micro = on ? cell.micro : 0;
        cell.ratchet = on ? juce::jmax (1, cell.ratchet) : 1;
        patternVersion.fetch_add (1, std::memory_order_release);
    }
}

void JungleMachineProcessor::randomizeSeed()
{
    const int value = juce::Random::getSystemRandom().nextInt (10000);

    if (auto* parameter = state.getParameter ("seed"))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 ((float) value));
}

juce::String JungleMachineProcessor::getDigest() const
{
    return juce::String (jungle::digest (getPatternCopy()));
}

void JungleMachineProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    auto xml = state.copyState().createXml();
    if (xml != nullptr)
    {
        xml->setAttribute ("pattern", encodePattern (getPatternCopy()));
        copyXmlToBinary (*xml, destination);
    }
}

void JungleMachineProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr)
        return;

    const auto patternText = xml->getStringAttribute ("pattern");
    xml->removeAttribute ("pattern");

    state.replaceState (juce::ValueTree::fromXml (*xml));
    cancelPendingUpdate();

    jungle::Pattern restored;
    if (patternText.isNotEmpty() && decodePattern (patternText, restored))
        publish (restored);
    else
        regenerate();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JungleMachineProcessor();
}
