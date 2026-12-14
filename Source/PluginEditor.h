#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace briiz::ui
{
    namespace colours
    {
        inline const juce::Colour panelTop    { 0xff1b1b1b };
        inline const juce::Colour panelBottom { 0xff101010 };
        inline const juce::Colour divider     { 0xff2b2b2b };
        inline const juce::Colour label       { 0xffededed };
        inline const juce::Colour accent      { 0xfff39a3b };
        inline const juce::Colour tick        { 0xffcfcfcf };
        inline const juce::Colour walnutDark  { 0xff3b2414 };
        inline const juce::Colour walnutLight { 0xff7a4a2a };
    }

    juce::Font labelFont (float height, bool bold = false, float tracking = 0.08f);

    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();
        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                               float startAngle, float endAngle, juce::Slider&) override;
        void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos,
                               float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
        juce::Font getSliderPopupFont (juce::Slider&) override { return labelFont (15.0f, true, 0.04f); }
        int getSliderPopupPlacement (juce::Slider&) override { return juce::BubbleComponent::above; }
        void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override { return labelFont (15.0f, true, 0.06f); }
        juce::Font getPopupMenuFont() override { return labelFont (16.0f, true, 0.04f); }
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    };

    // Rotary control with its name (and optionally its value) printed underneath.
    class Knob : public juce::Component
    {
    public:
        Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramID, const juce::String& label,
              bool showValue, juce::Component* popupParent);
        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        juce::Slider slider;
        juce::String label;
        bool showValue;
        juce::RangedAudioParameter* param = nullptr;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    // Two-position rocker switch in the panel's blue / orange / white.
    class Rocker : public juce::Button
    {
    public:
        enum class Tint { blue, orange, white };
        Rocker (juce::AudioProcessorValueTreeState&, const juce::String& paramID, Tint);
        void paintButton (juce::Graphics&, bool over, bool down) override;

    private:
        Tint tint;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
    };

    // Pitch / modulation wheel. The pitch wheel springs back to centre.
    class Wheel : public juce::Slider
    {
    public:
        explicit Wheel (bool springBack);
        void mouseUp (const juce::MouseEvent&) override;

    private:
        bool springBack;
    };

    // The full instrument at its design size (1440 x 640); the editor scales it.
    class Panel : public juce::Component
    {
    public:
        static constexpr int designWidth = 1440, designHeight = 640;

        explicit Panel (BriizProcessor&);
        ~Panel() override;
        void paint (juce::Graphics&) override;
        void resized() override {}
        void refreshPreset();

    private:
        struct Text { juce::String text; juce::Rectangle<float> area; juce::Colour colour; float size; bool bold; juce::Justification just; };

        Knob& knob (const char* id, const juce::String& label, int x, int y, bool showValue = false);
        Rocker& rocker (const char* id, Rocker::Tint, int x, int y, const juce::String& label = {});
        void text (const juce::String& t, juce::Rectangle<float> area, juce::Colour c, float size, bool bold = true,
                   juce::Justification j = juce::Justification::centred);

        void paintWood (juce::Graphics&, juce::Rectangle<float>, bool leftSide);
        void paintNamePlate (juce::Graphics&, juce::Rectangle<float>);

        BriizProcessor& proc;
        LookAndFeel lnf;
        std::vector<std::unique_ptr<Knob>> knobs;
        std::vector<std::unique_ptr<Rocker>> rockers;
        std::vector<Text> texts;

        Wheel pitchWheel { true }, modWheel { false };
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modWheelAttachment;
        juce::MidiKeyboardComponent keyboard;
        juce::ComboBox presets;
        std::unique_ptr<juce::Drawable> wordmark;
        int shownProgram = -1;
    };
}

class BriizEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BriizEditor (BriizProcessor&);
    ~BriizEditor() override = default;
    void paint (juce::Graphics&) override {}
    void resized() override;

private:
    void timerCallback() override { panel.refreshPreset(); }

    briiz::ui::Panel panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BriizEditor)
};
