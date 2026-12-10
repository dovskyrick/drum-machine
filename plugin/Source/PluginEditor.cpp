#include "PluginEditor.h"

#include <array>
#include <optional>
#include <utility>

namespace
{
    const juce::Colour kBackground = juce::Colour::fromRGB (10, 11, 9);
    const juce::Colour kPanel = juce::Colour::fromRGB (16, 19, 16);
    const juce::Colour kPanel2 = juce::Colour::fromRGB (20, 24, 19);
    const juce::Colour kLine = juce::Colour::fromRGB (36, 41, 31);
    const juce::Colour kLineStrong = juce::Colour::fromRGB (54, 61, 47);
    const juce::Colour kInk = juce::Colour::fromRGB (232, 236, 225);
    const juce::Colour kMuted = juce::Colour::fromRGB (139, 147, 127);
    const juce::Colour kAccent = juce::Colour::fromRGB (216, 255, 74);

    juce::Font monoFont (float size, bool bold = false)
    {
        const int style = bold ? juce::Font::bold : juce::Font::plain;
        return juce::Font (juce::Font::getDefaultMonospacedFontName(), size, style);
    }

    juce::StringArray voiceNames { "kick", "snare", "hat", "perc" };

    class JungleLook : public juce::LookAndFeel_V4
    {
    public:
        JungleLook()
        {
            setColour (juce::Slider::rotarySliderFillColourId, kAccent);
            setColour (juce::Slider::rotarySliderOutlineColourId, kLine);
            setColour (juce::Slider::textBoxTextColourId, kInk);
            setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
            setColour (juce::ComboBox::backgroundColourId, kPanel2);
            setColour (juce::ComboBox::outlineColourId, kLine);
            setColour (juce::ComboBox::textColourId, kInk);
            setColour (juce::ComboBox::arrowColourId, kMuted);
            setColour (juce::PopupMenu::backgroundColourId, kPanel2);
            setColour (juce::PopupMenu::textColourId, kInk);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, kAccent);
            setColour (juce::PopupMenu::highlightedTextColourId, kBackground);
            setColour (juce::TextButton::buttonColourId, kPanel2);
            setColour (juce::TextButton::buttonOnColourId, kAccent);
            setColour (juce::TextButton::textColourOffId, kInk);
            setColour (juce::TextButton::textColourOnId, kBackground);
            setColour (juce::Label::textColourId, kInk);
            setColour (juce::TooltipWindow::backgroundColourId, kPanel2);
            setColour (juce::TooltipWindow::textColourId, kInk);
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float position, float startAngle, float endAngle,
                               juce::Slider&) override
        {
            auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height)
                              .reduced (7.0f);
            const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 3.0f;
            const auto centre = bounds.getCentre();
            const float angle = startAngle + position * (endAngle - startAngle);

            if (radius <= 0.0f)
                return;

            juce::Path track;
            track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f,
                                 startAngle, endAngle, true);
            g.setColour (kLine);
            g.strokePath (track, juce::PathStrokeType (2.0f));

            if (position > 0.001f)
            {
                juce::Path value;
                value.addCentredArc (centre.x, centre.y, radius, radius, 0.0f,
                                     startAngle, angle, true);
                g.setColour (kAccent);
                g.strokePath (value, juce::PathStrokeType (2.0f));
            }

            const auto thumb = centre.getPointOnCircumference (radius, angle);
            g.setColour (kAccent);
            g.fillRect (juce::Rectangle<float> (7.0f, 7.0f).withCentre (thumb));

            g.setColour (kLineStrong);
            g.drawLine (centre.x, centre.y + radius - 9.0f, centre.x, centre.y + radius - 4.0f, 1.0f);
        }
    };
} // namespace

struct JungleMachineEditor::Grid : public juce::Component
{
    explicit Grid (JungleMachineProcessor& owner) : processor (owner)
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void paint (juce::Graphics& g) override
    {
        const auto pattern = processor.getPatternCopy();
        const int current = processor.getCurrentStep();

        const int gap = 3;
        const int labelWidth = 56;
        const int rowHeight = juce::jmax (18, (getHeight() - 3 * gap) / 4);
        const int columns = jungle::kSteps;
        const int cellWidth = juce::jmax (8, (getWidth() - labelWidth - (columns - 1) * gap) / columns);

        for (int v = 0; v < jungle::kVoices; ++v)
        {
            const int y = v * (rowHeight + gap);

            g.setFont (monoFont (10.0f));
            g.setColour (v == jungle::kick ? kInk : kMuted);
            g.drawText (voiceNames[v].toUpperCase(), 0, y, labelWidth - 8, rowHeight,
                        juce::Justification::centredLeft, false);

            for (int s = 0; s < columns; ++s)
            {
                const int x = labelWidth + s * (cellWidth + gap);
                juce::Rectangle<int> cell (x, y, cellWidth, rowHeight);
                const auto& step = pattern.steps[(size_t) v][(size_t) s];

                g.setColour (kPanel2);
                g.fillRoundedRectangle (cell.toFloat(), 2.0f);
                g.setColour (s % 4 == 0 ? kLineStrong : kLine);
                g.drawRoundedRectangle (cell.toFloat().reduced (0.5f), 2.0f, 1.0f);

                if (step.on)
                {
                    const float alpha = 0.35f + 0.6f * (float) step.velocity / 127.0f;
                    g.setColour (kAccent.withAlpha (alpha));
                    g.fillRoundedRectangle (cell.toFloat().reduced (1.0f), 1.5f);

                    if (step.ratchet > 1)
                    {
                        g.setColour (kBackground);
                        g.setFont (monoFont (9.0f, true));
                        g.drawText (juce::String (step.ratchet), cell, juce::Justification::centred, false);
                    }

                    if (step.micro > 0)
                    {
                        g.setColour (kBackground.withAlpha (0.7f));
                        g.fillRect (juce::Rectangle<int> (cell.getRight() - 6, cell.getBottom() - 4, 4, 2));
                    }
                }

                if (s == current)
                {
                    g.setColour (kAccent.withAlpha (0.85f));
                    g.drawRoundedRectangle (cell.toFloat().reduced (0.5f), 2.0f, 1.4f);
                }
            }
        }
    }

    void mouseDown (const juce::MouseEvent& event) override
    {
        const auto cell = cellAt (event.getPosition());
        if (! cell)
            return;

        paintOn = !processor.getPatternCopy().steps[(size_t) cell->first][(size_t) cell->second].on;
        apply (*cell);
    }

    void mouseDrag (const juce::MouseEvent& event) override
    {
        const auto cell = cellAt (event.getPosition());
        if (cell)
            apply (*cell);
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        paintOn.reset();
    }

private:
    std::optional<std::pair<int, int>> cellAt (juce::Point<int> position) const
    {
        const int gap = 3;
        const int labelWidth = 56;
        const int rowHeight = juce::jmax (18, (getHeight() - 3 * gap) / 4);
        const int columns = jungle::kSteps;
        const int cellWidth = juce::jmax (8, (getWidth() - labelWidth - (columns - 1) * gap) / columns);

        if (position.x < labelWidth)
            return std::nullopt;

        const int v = position.y / (rowHeight + gap);
        const int s = (position.x - labelWidth) / (cellWidth + gap);

        if (v < 0 || v >= jungle::kVoices || s < 0 || s >= jungle::kSteps)
            return std::nullopt;

        return std::make_pair (v, s);
    }

    void apply (const std::pair<int, int>& cell)
    {
        if (! paintOn.has_value())
            return;
        processor.applyStep (cell.first, cell.second, *paintOn);
        repaint();
    }

    JungleMachineProcessor& processor;
    std::optional<bool> paintOn;
};

JungleMachineEditor::JungleMachineEditor (JungleMachineProcessor& owner)
    : AudioProcessorEditor (&owner), processor (owner)
{
    look = std::make_unique<JungleLook>();
    setLookAndFeel (look.get());

    grid = std::make_unique<Grid> (processor);
    addAndMakeVisible (*grid);

    styleBox.addItemList (JungleMachineProcessor::styleNames(), 1);
    addAndMakeVisible (styleBox);
    styleAttachment = std::make_unique<ComboBoxAttachment> (processor.getState(), "style", styleBox);

    addAndMakeVisible (dice);
    dice.onClick = [this] { processor.randomizeSeed(); };

    configureKnob (temperature);
    configureKnob (swing);
    configureKnob (drive);
    configureKnob (gain);
    configureKnob (seed);

    seed.setNumDecimalPlacesToDisplay (0);

    temperatureAttachment = std::make_unique<SliderAttachment> (processor.getState(), "temperature", temperature);
    swingAttachment = std::make_unique<SliderAttachment> (processor.getState(), "swing", swing);
    driveAttachment = std::make_unique<SliderAttachment> (processor.getState(), "drive", drive);
    gainAttachment = std::make_unique<SliderAttachment> (processor.getState(), "gain", gain);
    seedAttachment = std::make_unique<SliderAttachment> (processor.getState(), "seed", seed);

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (900.0 / 400.0);
    setSize (900, 400);
    startTimerHz (30);
}

JungleMachineEditor::~JungleMachineEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void JungleMachineEditor::configureKnob (juce::Slider& slider)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 18);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                juce::MathConstants<float>::pi * 2.8f, true);
    addAndMakeVisible (slider);
}

void JungleMachineEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBackground);

    g.setColour (kInk);
    g.setFont (monoFont (15.0f, true));
    g.drawText ("JUNGLE MACHINE", 22, 20, 400, 20,
                juce::Justification::centredLeft, false);

    g.setColour (kMuted);
    g.setFont (monoFont (10.0f));
    g.drawText ("one engine, two products  ·  vst3  ·  host-synced",
                22, 41, 600, 14, juce::Justification::centredLeft, false);

    g.setColour (kLine);
    g.drawHorizontalLine (66, 22.0f, (float) getWidth() - 22.0f);

    // Control labels sit just above each child.
    auto label = [&] (const juce::String& text, juce::Rectangle<int> bounds)
    {
        g.setColour (kMuted);
        g.setFont (monoFont (9.5f));
        g.drawText (text, bounds.translated (0, -13).withHeight (12),
                    juce::Justification::centredLeft, false);
    };

    label ("style", styleBox.getBounds());
    label ("temperature", temperature.getBounds());
    label ("swing", swing.getBounds());
    label ("drive", drive.getBounds());
    label ("gain", gain.getBounds());
    label ("seed", seed.getBounds());

    auto footer = getLocalBounds().reduced (22).removeFromBottom (18);
    g.setColour (kMuted);
    g.setFont (monoFont (9.5f));
    g.drawText (processor.getDigest(), footer, juce::Justification::centredLeft, false);
    g.drawText ("midi 36 · 38 · 42 · 39", footer, juce::Justification::centredRight, false);

    g.setColour (kLine);
    g.drawHorizontalLine (getHeight() - 44, 22.0f, (float) getWidth() - 22.0f);

    g.setColour (kMuted.withAlpha (0.75f));
    g.drawText ("click or drag steps  ·  temperature moves the pattern, never the anchors",
                footer.translated (0, -18), juce::Justification::centredLeft, false);
}

void JungleMachineEditor::resized()
{
    auto area = getLocalBounds().reduced (22);
    area.removeFromTop (54);

    auto controls = area.removeFromTop (104);
    area.removeFromTop (12);

    auto styleArea = controls.removeFromLeft (142);
    styleBox.setBounds (styleArea.removeFromTop (44).withTrimmedTop (16));
    dice.setBounds (styleArea.removeFromTop (28).withTrimmedTop (6));

    controls.removeFromLeft (18);

    const int knobWidth = 94;
    const int knobGap = 7;
    const std::array<juce::Slider*, 5> knobs { &temperature, &swing, &drive, &gain, &seed };

    for (auto* knob : knobs)
    {
        auto column = controls.removeFromLeft (knobWidth);
        knob->setBounds (column.withTrimmedTop (14));
        controls.removeFromLeft (knobGap);
    }

    auto gridArea = area.removeFromTop (152);
    grid->setBounds (gridArea);

    repaint();
}

void JungleMachineEditor::timerCallback()
{
    grid->repaint();
    repaint (0, getHeight() - 46, getWidth(), 46);
}
