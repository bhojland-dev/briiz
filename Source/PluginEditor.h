#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "PanelGeometry.h"

// The editor shows the photorealistic panel (tools/ui/panel.html) as an image. Only what moves is
// drawn on top of it: knob pointers, the orange value read-outs, switches that are on, the wheels,
// pressed keys and the preset name. tools/ui/render-assets.js makes the images and PanelGeometry.h.
namespace briiz::ui
{
    namespace colours
    {
        inline const juce::Colour label  { 0xffededed };
        inline const juce::Colour accent { 0xfff39a3b };
    }

    // Barlow Condensed (embedded). size is a CSS font size: the em size, as in the design.
    juce::Font panelFont (float size, bool bold, float tracking);

    juce::AffineTransform toTransform (const geometry::Frame&);
    juce::Path toPath (const geometry::Quad&);
    juce::Path toPath (const geometry::Outline&);

    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel();
        juce::Font getSliderPopupFont (juce::Slider&) override { return panelFont (14.0f, true, 0.04f); }
        int getSliderPopupPlacement (juce::Slider&) override;
        void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
        juce::Font getComboBoxFont (juce::ComboBox&) override;
        void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
        juce::Font getPopupMenuFont() override { return panelFont (15.0f, true, 0.04f); }
    };

    // An invisible rotary control over a knob in the image; it paints only the knob's pointer.
    class Knob : public juce::Slider
    {
    public:
        Knob (juce::AudioProcessorValueTreeState&, const geometry::Knob&);
        void paint (juce::Graphics&) override;

        const geometry::Knob& geo;
        juce::RangedAudioParameter* const param;

    private:
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    // A rocker switch: the image shows it off; when on, its "on" picture is drawn over it.
    class Switch : public juce::Button
    {
    public:
        Switch (juce::AudioProcessorValueTreeState&, const geometry::Switch&);
        void paintButton (juce::Graphics&, bool over, bool down) override;

    private:
        juce::Image onImage;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
    };

    // Pitch / modulation wheel. The ribs and the index mark move with the value; the pitch wheel
    // springs back to the centre.
    class Wheel : public juce::Slider
    {
    public:
        Wheel (const geometry::Wheel&, bool springBack);
        void paint (juce::Graphics&) override;
        bool hitTest (int x, int y) override;
        void mouseUp (const juce::MouseEvent&) override;

    private:
        const geometry::Wheel& geo;
        const bool springBack;
        juce::Path face;   // in local coordinates
    };

    // The keyboard, C2 to C6, played with the mouse; keys held via MIDI light up too.
    class Keys : public juce::Component, private juce::Timer
    {
    public:
        Keys (juce::MidiKeyboardState&, const juce::Image& panelImage);
        void paint (juce::Graphics&) override;
        bool hitTest (int x, int y) override { return noteAt ({ (float) x, (float) y }) >= 0; }
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

        static constexpr int numKeys = 49;

    private:
        void timerCallback() override;
        int noteAt (juce::Point<float>) const;
        float velocityAt (int note, juce::Point<float>) const;
        void play (int note, juce::Point<float>);

        juce::MidiKeyboardState& state;
        const juce::Image& backdrop;             // the panel image, to put black keys back on top
        std::array<juce::Path, numKeys> keys;    // index = note - lowest, local coordinates
        std::array<bool, numKeys> black {};
        std::array<bool, numKeys> lit {};
        int mouseNote = -1;
    };

    // The whole instrument at its design size; the editor scales it.
    class Panel : public juce::Component
    {
    public:
        static constexpr int designWidth = (int) geometry::width, designHeight = (int) geometry::height;

        explicit Panel (BriizProcessor&);
        ~Panel() override;
        void paint (juce::Graphics&) override;
        void refreshPreset();

    private:
        juce::Rectangle<int> valueArea (const geometry::Knob&) const;
        juce::Rectangle<int> presetArea() const;

        BriizProcessor& proc;
        LookAndFeel lnf;
        juce::Image background;
        std::vector<std::unique_ptr<Knob>> knobs;
        std::vector<std::unique_ptr<Switch>> switches;
        Wheel pitchWheel { geometry::wheels[0], true }, modWheel { geometry::wheels[1], false };
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modWheelAttachment;
        Keys keys;
        juce::ComboBox presets;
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
