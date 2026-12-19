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
        juce::Font getPopupMenuFont() override { return panelFont (15.0f, true, 0.04f); }
        juce::Font getTextButtonFont (juce::TextButton&, int) override { return panelFont (15.0f, true, 0.06f); }
        void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;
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

    // The name plate: clicking it opens the preset menu. The name itself is drawn by the panel.
    class PresetButton : public juce::Button
    {
    public:
        PresetButton() : juce::Button ("Preset")
        {
            setTriggeredOnMouseDown (true);
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }
        void paintButton (juce::Graphics&, bool, bool) override {}
    };

    // A small dark box over the panel that asks for a name, or asks before something is replaced
    // or deleted, or tells about a problem.
    class Dialog : public juce::Component
    {
    public:
        struct Options
        {
            juce::String title, message, okText;
            bool canCancel = true;
            bool asksForName = false;
            juce::String name;   // the name to start from
            // Called with the typed name. Returns an error to show (the box stays open) or
            // an empty string (the box closes).
            std::function<juce::String (const juce::String&)> onOk;

            // Tells something; only an OK button.
            static Options notice (const juce::String& title, const juce::String& message);
            // Asks before doing something; OK does it.
            static Options confirm (const juce::String& title, const juce::String& message,
                                    const juce::String& okText, std::function<void()> action);
            // Asks for a name, starting from `start`.
            static Options askName (const juce::String& title, const juce::String& message, const juce::String& okText,
                                    const juce::String& start, std::function<juce::String (const juce::String&)> onOk);
        };

        Dialog (Options, std::function<void (Dialog*)> close);
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override {}   // the panel behind can't be used
        bool keyPressed (const juce::KeyPress&) override;
        void start();   // once on screen: takes the keyboard

    private:
        juce::Rectangle<int> box() const;
        void ok();

        Options options;
        std::function<void (Dialog*)> close;
        juce::String error;
        juce::TextEditor field;
        juce::TextButton cancelButton { "Cancel" }, okButton;
        juce::Rectangle<int> titleArea, messageArea, errorArea;
    };

    // The panel photo. It never changes, so it is drawn once at the window's size and kept
    // (scaling the large image again for every turn of a knob costs time).
    class Backdrop : public juce::Component
    {
    public:
        explicit Backdrop (const juce::Image&);
        void paint (juce::Graphics&) override;

    private:
        const juce::Image& image;
    };

    // The whole instrument at its design size; the editor scales it.
    class Panel : public juce::Component
    {
    public:
        static constexpr int designWidth = (int) geometry::width, designHeight = (int) geometry::height;

        explicit Panel (BriizProcessor&);
        ~Panel() override;
        void paint (juce::Graphics&) override {}   // the backdrop covers it
        void refreshPreset();

    private:
        // What changes on the panel itself: the orange read-outs and the preset name.
        struct Overlay : juce::Component
        {
            explicit Overlay (Panel& p) : panel (p) { setInterceptsMouseClicks (false, false); }
            void paint (juce::Graphics& g) override { panel.paintOverlay (g); }
            Panel& panel;
        };

        void paintOverlay (juce::Graphics&);
        juce::Rectangle<int> valueArea (const geometry::Knob&) const;
        juce::Rectangle<int> presetArea() const;

        void showPresetMenu();
        void saveAs();
        void rename();
        void remove();
        void openDialog (Dialog::Options);
        void closeDialog (Dialog* which = nullptr);   // which: only if that box is still open
        void showProblem (const juce::String& title, const juce::Result&);
        // Asks before `action` replaces the existing preset `existing`; runs it at once if none.
        void replaceIfAllowed (const juce::File& existing, std::function<void()> action);

        BriizProcessor& proc;
        LookAndFeel lnf;
        juce::Image background;
        Backdrop backdrop { background };
        Overlay overlay { *this };
        std::vector<std::unique_ptr<Knob>> knobs;
        std::vector<std::unique_ptr<Switch>> switches;
        Wheel pitchWheel { geometry::wheels[0], true }, modWheel { geometry::wheels[1], false };
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modWheelAttachment;
        Keys keys;
        PresetButton presetButton;
        std::unique_ptr<Dialog> dialog;
        int shownPresetChange = -1;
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
