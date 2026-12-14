#include "PluginEditor.h"
#include "Presets.h"
#include "BinaryData.h"

namespace briiz::ui
{
// ============================================================================ fonts
namespace
{
    juce::Typeface::Ptr semiBold()
    {
        static auto tf = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedSemiBold_ttf,
                                                                 BinaryData::BarlowCondensedSemiBold_ttfSize);
        return tf;
    }
    juce::Typeface::Ptr bold()
    {
        static auto tf = juce::Typeface::createSystemTypefaceFor (BinaryData::BarlowCondensedBold_ttf,
                                                                 BinaryData::BarlowCondensedBold_ttfSize);
        return tf;
    }

    // Geometric lower-case "briiz" wordmark (joined i-dots are the Briiz signature).
    const char* wordmarkSvg = R"SVG(<svg xmlns="http://www.w3.org/2000/svg" viewBox="-2 -2 248 104">
<g fill="none" stroke="#111111" stroke-width="14" stroke-linecap="butt" stroke-linejoin="miter">
<path d="M7 0V100"/><circle cx="30" cy="70" r="23"/>
<path d="M82 100V70A23 23 0 0 1 105 47H112"/>
<path d="M137 40V100M167 40V100"/>
<path d="M137 18H167" stroke-linecap="round"/>
<path d="M188 47H236L192 93H240"/></g></svg>)SVG";
}

juce::Font labelFont (float height, bool isBold, float tracking)
{
    return juce::Font (juce::FontOptions (isBold ? bold() : semiBold()).withHeight (height).withKerningFactor (tracking));
}

// ============================================================================ look and feel
LookAndFeel::LookAndFeel()
{
    setColour (juce::BubbleComponent::backgroundColourId, juce::Colour (0xf0101010));
    setColour (juce::BubbleComponent::outlineColourId, colours::accent);
    setColour (juce::TooltipWindow::textColourId, colours::label);
    setColour (juce::ComboBox::textColourId, juce::Colour (0xff1a1a1a));
    setColour (juce::ComboBox::arrowColourId, juce::Colour (0xff1a1a1a));
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff141414));
    setColour (juce::PopupMenu::textColourId, colours::label);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::accent);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                    float startAngle, float endAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const auto c = bounds.getCentre();
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;

    // Scale ticks: one per position on stepped switches, 0..10 on continuous knobs.
    const auto range = slider.getRange();
    const int steps = (slider.getInterval() >= 1.0 && range.getLength() <= 12.0) ? (int) range.getLength() + 1 : 11;
    g.setColour (colours::tick);
    for (int i = 0; i < steps; ++i)
    {
        const float a = startAngle + (endAngle - startAngle) * (float) i / (float) (steps - 1);
        const bool major = steps != 11 || i % 5 == 0;
        const float r1 = r * (major ? 0.78f : 0.84f), r2 = r * 0.97f;
        juce::Line<float> line (c.getPointOnCircumference (r1, a), c.getPointOnCircumference (r2, a));
        g.drawLine (line, major ? 1.8f : 1.3f);
    }

    // Shadow
    const float skirtR = r * 0.72f;
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillEllipse (juce::Rectangle<float> (skirtR * 2.0f + 4.0f, skirtR * 2.0f + 4.0f).withCentre (c.translated (0.0f, 3.0f)));

    // Silver knurled skirt
    {
        auto skirt = juce::Rectangle<float> (skirtR * 2.0f, skirtR * 2.0f).withCentre (c);
        juce::ColourGradient grad (juce::Colour (0xfffafafa), c.x - skirtR * 0.3f, c.y - skirtR * 0.4f,
                                   juce::Colour (0xff6a6a6a), c.x + skirtR, c.y + skirtR, true);
        grad.addColour (0.45, juce::Colour (0xffbdbdbd));
        g.setGradientFill (grad);
        g.fillEllipse (skirt);

        const float rot = startAngle + pos * (endAngle - startAngle);
        for (int i = 0; i < 48; ++i)
        {
            const float a = rot + juce::MathConstants<float>::twoPi * (float) i / 48.0f;
            g.setColour (i % 2 == 0 ? juce::Colours::black.withAlpha (0.20f) : juce::Colours::white.withAlpha (0.18f));
            g.drawLine (juce::Line<float> (c.getPointOnCircumference (skirtR * 0.80f, a), c.getPointOnCircumference (skirtR, a)), 1.2f);
        }
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawEllipse (skirt, 0.8f);
    }

    // Black cap with white pointer
    {
        const float capR = skirtR * 0.66f;
        auto cap = juce::Rectangle<float> (capR * 2.0f, capR * 2.0f).withCentre (c);
        juce::ColourGradient grad (juce::Colour (0xff3a3a3a), c.x - capR * 0.25f, c.y - capR * 0.35f,
                                   juce::Colour (0xff0d0d0d), c.x + capR, c.y + capR, true);
        g.setGradientFill (grad);
        g.fillEllipse (cap);

        const float a = startAngle + pos * (endAngle - startAngle);
        juce::Path p;
        p.addRoundedRectangle (-1.5f, -capR + 2.0f, 3.0f, capR * 0.7f, 1.5f);
        g.setColour (juce::Colour (0xfff2f2f2));
        g.fillPath (p, juce::AffineTransform::rotation (a).translated (c));
    }
}

void LookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float, float, float,
                                    juce::Slider::SliderStyle, juce::Slider& slider)
{
    // Wheels: a ribbed drum in a recessed well.
    auto well = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    g.setColour (juce::Colour (0xff050505));
    g.fillRoundedRectangle (well, 4.0f);

    auto drum = well.reduced (3.0f, 2.0f);
    const float norm = (float) slider.valueToProportionOfLength (slider.getValue());
    const float offset = (1.0f - norm) * 40.0f;
    g.saveState();
    g.reduceClipRegion (drum.toNearestInt());
    for (float ry = drum.getY() - 10.0f + std::fmod (offset, 5.0f); ry < drum.getBottom(); ry += 5.0f)
    {
        g.setColour (juce::Colour (0xff3a3a3a));
        g.fillRect (drum.getX(), ry, drum.getWidth(), 2.0f);
        g.setColour (juce::Colour (0xff1f1f1f));
        g.fillRect (drum.getX(), ry + 2.0f, drum.getWidth(), 3.0f);
    }
    // Index mark
    const float markY = drum.getBottom() - norm * drum.getHeight();
    g.setColour (colours::label);
    g.fillRect (drum.getX(), juce::jlimit (drum.getY(), drum.getBottom() - 3.0f, markY - 1.5f), drum.getWidth(), 3.0f);
    g.restoreState();

    // Curvature shading
    juce::ColourGradient shade (juce::Colours::black.withAlpha (0.85f), 0.0f, drum.getY(),
                                juce::Colours::black.withAlpha (0.85f), 0.0f, drum.getBottom(), false);
    shade.addColour (0.3, juce::Colours::transparentBlack);
    shade.addColour (0.7, juce::Colours::transparentBlack);
    g.setGradientFill (shade);
    g.fillRect (drum);
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colour (0x22000000));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (juce::Colour (0xff3a3a3a));
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    juce::Path arrow;
    const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 5.0f, ay - 3.0f, ax + 5.0f, ay - 3.0f, ax, ay + 4.0f);
    g.setColour (juce::Colour (0xff1a1a1a));
    g.fillPath (arrow);
}

void LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

int LookAndFeel::getSliderPopupPlacement (juce::Slider& s)
{
    // The value bubble normally sits above the knob. Knobs in the top row have no room for it
    // there (it would be drawn outside the window), so their bubble goes below instead.
    if (auto* panel = s.findParentComponentOfClass<Panel>())
        if (panel->getLocalArea (&s, s.getLocalBounds()).getY() < 60)
            return juce::BubbleComponent::below;

    return juce::BubbleComponent::above;
}

// ============================================================================ knob
Knob::Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& labelText,
            bool shouldShowValue, juce::Component* popupParent)
    : label (labelText.toUpperCase()), showValue (shouldShowValue), param (state.getParameter (paramID))
{
    slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity (220);
    slider.setPopupDisplayEnabled (true, true, popupParent, 1200);
    slider.setScrollWheelEnabled (true);
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, slider);
    slider.onValueChange = [this] { if (showValue) repaint(); };
    slider.setTitle (param != nullptr ? param->getName (64) : labelText);
}

void Knob::resized()
{
    slider.setBounds (getLocalBounds().withHeight (72).withSizeKeepingCentre (72, 72));
}

void Knob::paint (juce::Graphics& g)
{
    g.setColour (colours::label);
    g.setFont (labelFont (13.0f, false, 0.08f));
    g.drawFittedText (label, getLocalBounds().withTrimmedTop (74).withHeight (14), juce::Justification::centred, 1);
    if (showValue && param != nullptr)
    {
        g.setColour (colours::accent);
        g.setFont (labelFont (12.0f, true, 0.05f));
        g.drawFittedText (param->getCurrentValueAsText().toUpperCase(),
                          getLocalBounds().withTrimmedTop (88).withHeight (13), juce::Justification::centred, 1);
    }
}

// ============================================================================ rocker
Rocker::Rocker (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, Tint t)
    : juce::Button (paramID), tint (t)
{
    setClickingTogglesState (true);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, paramID, *this);
    if (auto* p = state.getParameter (paramID))
        setTitle (p->getName (64));
}

void Rocker::paintButton (juce::Graphics& g, bool over, bool)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 4.0f);
    g.setColour (juce::Colour (0xff050505));
    g.fillRoundedRectangle (r, 4.0f);

    juce::Colour top, bottom;
    switch (tint)
    {
        case Tint::blue:   top = juce::Colour (0xff5aa7e8); bottom = juce::Colour (0xff1f5f9e); break;
        case Tint::orange: top = juce::Colour (0xffffb25c); bottom = juce::Colour (0xffd4621a); break;
        case Tint::white:  top = juce::Colour (0xffffffff); bottom = juce::Colour (0xffbdbdbd); break;
    }
    auto face = r.reduced (2.0f);
    auto upper = face.removeFromTop (face.getHeight() * 0.5f);
    auto lower = face;
    const bool on = getToggleState();

    auto paintHalf = [&] (juce::Rectangle<float> area, float brightness, bool raised)
    {
        auto c1 = top.withMultipliedBrightness (brightness), c2 = bottom.withMultipliedBrightness (brightness);
        g.setGradientFill (juce::ColourGradient (raised ? c1 : c2, 0.0f, area.getY(), raised ? c2 : c1, 0.0f, area.getBottom(), false));
        g.fillRoundedRectangle (area, 2.0f);
    };
    paintHalf (upper, on ? 1.1f : 0.6f, on);
    paintHalf (lower, on ? 0.55f : 1.05f, ! on);

    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawHorizontalLine ((int) upper.getBottom(), upper.getX(), upper.getRight());
    if (over)
    {
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.fillRoundedRectangle (r, 4.0f);
    }
}

// ============================================================================ wheel
Wheel::Wheel (bool spring) : springBack (spring)
{
    setSliderStyle (juce::Slider::LinearVertical);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setSliderSnapsToMousePosition (false);
    if (springBack)
    {
        setRange (-1.0, 1.0);
        setValue (0.0, juce::dontSendNotification);
        setDoubleClickReturnValue (true, 0.0);
    }
}

void Wheel::mouseUp (const juce::MouseEvent& e)
{
    juce::Slider::mouseUp (e);
    if (springBack)
        setValue (0.0, juce::sendNotificationSync);
}

// ============================================================================ panel
namespace layout
{
    // Section boundaries in design coordinates.
    constexpr int panelX = 44, panelRight = 1396, panelBottom = 404;
    constexpr int controllers = 44, oscBank = 234, mixer = 564, modifiers = 794, output = 1246;
    constexpr int titleY = 370;
    constexpr int plateTop = 404, plateBottom = 466, keysTop = 469;
}

Panel::Panel (BriizProcessor& p)
    : proc (p), keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    setSize (designWidth, designHeight);
    using T = Rocker::Tint;
    const auto accent = colours::accent;

    // ---- CONTROLLERS
    knob (pid::tune, "Tune", 54, 14, true);
    knob (pid::glide, "Glide", 139, 14);
    knob (pid::modMix, "Mod Mix", 54, 124);
    knob (pid::bendRange, "Bend Range", 139, 124, true);
    rocker (pid::oscMod, T::orange, 125, 252, "Osc Mod");
    text ("OSC 3", { 38, 184, 33, 11 }, colours::label, 10.0f, false, juce::Justification::centredRight);
    text ("NOISE", { 121, 184, 34, 11 }, colours::label, 10.0f, false, juce::Justification::centredLeft);

    // ---- OSCILLATOR BANK
    const int ox[] { 298, 383, 468 };
    const int oy[] { 14, 128, 242 };
    knob (pid::osc1Range, "Range", ox[0], oy[0], true);
    knob (pid::osc1Wave, "Waveform", ox[2], oy[0], true);
    knob (pid::osc2Range, "Range", ox[0], oy[1], true);
    knob (pid::osc2Freq, "Frequency", ox[1], oy[1], true);
    knob (pid::osc2Wave, "Waveform", ox[2], oy[1], true);
    knob (pid::osc3Range, "Range", ox[0], oy[2], true);
    knob (pid::osc3Freq, "Frequency", ox[1], oy[2], true);
    knob (pid::osc3Wave, "Waveform", ox[2], oy[2], true);
    for (int i = 0; i < 3; ++i)
        text ("OSC " + juce::String (i + 1), { 244.0f, (float) oy[i] + 22.0f, 54.0f, 18.0f }, accent, 15.0f);
    rocker (pid::osc3Ctrl, T::orange, 258, oy[2] + 44, {});
    text ("KBD CTRL", { 244, (float) oy[2] + 90, 54, 13 }, colours::label, 11.0f, false);

    // ---- MIXER
    const char* mixKnobs[] { pid::mix1, pid::mix2, pid::mix3, pid::mixNoise };
    const char* mixOn[] { pid::mix1On, pid::mix2On, pid::mix3On, pid::mixNoiseOn };
    const char* mixNames[] { "OSC 1", "OSC 2", "OSC 3", "NOISE" };
    for (int i = 0; i < 4; ++i)
    {
        const int y = 14 + i * 84;
        knob (mixKnobs[i], {}, 574, y - 4);
        text (mixNames[i], { 662, (float) y + 26, 48, 16 }, colours::label, 14.0f, true, juce::Justification::centredLeft);
        rocker (mixOn[i], i == 3 ? T::white : T::blue, 712, y + 11);
    }
    rocker (pid::noiseColor, T::white, 750, 14 + 3 * 84 + 11);
    text ("ON", { 707, 8, 38, 12 }, colours::label, 11.0f, false);
    text ("PINK", { 745, 14 + 3 * 84 + 57, 38, 12 }, colours::label, 11.0f, false);

    // ---- MODIFIERS
    const int mx[] { 880, 970, 1060, 1150 };
    knob (pid::cutoff, "Cutoff", mx[0], oy[0]);
    knob (pid::emphasis, "Emphasis", mx[1], oy[0]);
    knob (pid::contour, "Contour Amt", mx[2], oy[0]);
    rocker (pid::filterMod, T::orange, mx[3] + 29, oy[0] + 15, "Filter Mod");
    knob (pid::fAttack, "Attack", mx[0], oy[1]);
    knob (pid::fDecay, "Decay", mx[1], oy[1]);
    knob (pid::fSustain, "Sustain", mx[2], oy[1]);
    rocker (pid::kbd1, T::orange, mx[3] + 10, oy[1] + 15, {});
    rocker (pid::kbd2, T::orange, mx[3] + 48, oy[1] + 15, {});
    text ("KBD 1", { (float) mx[3] + 2, (float) oy[1] + 62, 42, 13 }, colours::label, 11.0f, false);
    text ("KBD 2", { (float) mx[3] + 40, (float) oy[1] + 62, 42, 13 }, colours::label, 11.0f, false);
    knob (pid::lAttack, "Attack", mx[0], oy[2]);
    knob (pid::lDecay, "Decay", mx[1], oy[2]);
    knob (pid::lSustain, "Sustain", mx[2], oy[2]);
    text ("FILTER", { 804, (float) oy[0] + 22, 74, 18 }, accent, 14.0f, true, juce::Justification::centredLeft);
    text ("FILTER\nCONTOUR", { 804, (float) oy[1] + 14, 74, 34 }, accent, 14.0f, true, juce::Justification::centredLeft);
    text ("LOUDNESS\nCONTOUR", { 804, (float) oy[2] + 14, 74, 34 }, accent, 14.0f, true, juce::Justification::centredLeft);

    // ---- OUTPUT
    knob (pid::volume, "Volume", 1279, 14);
    rocker (pid::a440, T::white, 1280, 150, "A-440");
    text ("POWER", { 1322, 197, 60, 14 }, colours::label, 12.0f, false);

    // ---- Section titles
    text ("CONTROLLERS", { (float) layout::controllers, (float) layout::titleY, (float) (layout::oscBank - layout::controllers), 34 }, juce::Colours::white, 15.0f);
    text ("OSCILLATOR BANK", { (float) layout::oscBank, (float) layout::titleY, (float) (layout::mixer - layout::oscBank), 34 }, juce::Colours::white, 15.0f);
    text ("MIXER", { (float) layout::mixer, (float) layout::titleY, (float) (layout::modifiers - layout::mixer), 34 }, juce::Colours::white, 15.0f);
    text ("MODIFIERS", { (float) layout::modifiers, (float) layout::titleY, (float) (layout::output - layout::modifiers), 34 }, juce::Colours::white, 15.0f);
    text ("OUTPUT", { (float) layout::output, (float) layout::titleY, (float) (layout::panelRight - layout::output), 34 }, juce::Colours::white, 15.0f);

    // ---- Keyboard section: glide / decay switches and wheels
    rocker (pid::glideOn, T::blue, 78, 490, "Glide");
    rocker (pid::decayOn, T::blue, 78, 556, "Decay");
    pitchWheel.setBounds (140, 486, 34, 116);
    modWheel.setBounds (194, 486, 34, 116);
    pitchWheel.onValueChange = [this] { proc.uiPitchBend.store ((float) pitchWheel.getValue()); };
    pitchWheel.setTitle ("Pitch wheel");
    modWheel.setTitle ("Modulation wheel");
    modWheelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.state, pid::modWheel, modWheel);
    addAndMakeVisible (pitchWheel);
    addAndMakeVisible (modWheel);
    text ("PITCH", { 132, 608, 50, 13 }, colours::label, 12.0f, false);
    text ("MOD", { 186, 608, 50, 13 }, colours::label, 12.0f, false);

    keyboard.setAvailableRange (36, 84);
    keyboard.setBounds (272, 484, 1110, 142);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setLowestVisibleKey (36);
    keyboard.setKeyWidth (1110.0f / 29.0f);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xfff4f0e6));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff111111));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff8a8070));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, colours::accent.withAlpha (0.55f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, colours::accent.withAlpha (0.18f));
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colour (0x66000000));
    keyboard.setKeyPressBaseOctave (4);
    keyboard.setOctaveForMiddleC (4);
    addAndMakeVisible (keyboard);

    // ---- Name plate: presets
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presets.addItem (proc.getProgramName (i), i + 1);
    presets.setBounds (1170, 419, 200, 32);
    presets.setTitle ("Preset");
    presets.onChange = [this]
    {
        const int idx = presets.getSelectedItemIndex();
        if (idx >= 0 && idx != proc.getCurrentProgram())
            proc.setCurrentProgram (idx);
        shownProgram = idx;
    };
    addAndMakeVisible (presets);
    text ("PRESET", { 1110, 419, 56, 32 }, juce::Colour (0xff262626), 13.0f, true, juce::Justification::centredRight);
    text ("MONOPHONIC ANALOG-STYLE SYNTHESIZER", { 420, 419, 600, 32 }, juce::Colour (0xff262626), 14.0f);

    if (auto xml = juce::XmlDocument::parse (wordmarkSvg))
        wordmark = juce::Drawable::createFromSVG (*xml);

    refreshPreset();
}

Panel::~Panel()
{
    setLookAndFeel (nullptr);
}

Knob& Panel::knob (const char* id, const juce::String& label, int x, int y, bool showValue)
{
    auto k = std::make_unique<Knob> (proc.state, id, label, showValue, this);
    k->setBounds (x, y, 84, 104);
    addAndMakeVisible (*k);
    knobs.push_back (std::move (k));
    return *knobs.back();
}

Rocker& Panel::rocker (const char* id, Rocker::Tint tint, int x, int y, const juce::String& label)
{
    auto r = std::make_unique<Rocker> (proc.state, id, tint);
    r->setBounds (x, y, 28, 44);
    addAndMakeVisible (*r);
    if (label.isNotEmpty())
        text (label.toUpperCase(), { (float) x - 26.0f, (float) y + 47.0f, 80.0f, 14.0f }, colours::label, 12.0f, false);
    rockers.push_back (std::move (r));
    return *rockers.back();
}

void Panel::text (const juce::String& t, juce::Rectangle<float> area, juce::Colour c, float size, bool isBold, juce::Justification j)
{
    texts.push_back ({ t, area, c, size, isBold, j });
}

void Panel::refreshPreset()
{
    const int current = proc.getCurrentProgram();
    if (current != shownProgram)
    {
        shownProgram = current;
        presets.setSelectedItemIndex (current, juce::dontSendNotification);
    }
}

void Panel::paintWood (juce::Graphics& g, juce::Rectangle<float> area, bool leftSide)
{
    juce::Path shape;
    shape.addRoundedRectangle (area.getX(), area.getY(), area.getWidth(), area.getHeight(), 10.0f, 10.0f,
                               leftSide, ! leftSide, leftSide, ! leftSide);
    g.saveState();
    g.reduceClipRegion (shape);
    juce::ColourGradient grad (colours::walnutDark, area.getX(), 0.0f, colours::walnutDark, area.getRight(), 0.0f, false);
    grad.addColour (0.5, colours::walnutLight);
    g.setGradientFill (grad);
    g.fillRect (area);

    juce::Random rng (leftSide ? 7 : 11);
    for (float x = area.getX(); x < area.getRight(); x += 1.0f + rng.nextFloat() * 2.5f)
    {
        g.setColour ((rng.nextBool() ? juce::Colours::black : juce::Colour (0xffd9a070)).withAlpha (0.06f + rng.nextFloat() * 0.12f));
        juce::Path grain;
        grain.startNewSubPath (x, area.getY());
        const float wobble = rng.nextFloat() * 3.0f;
        grain.cubicTo (x + wobble, area.getY() + area.getHeight() * 0.33f,
                       x - wobble, area.getY() + area.getHeight() * 0.66f, x + wobble * 0.5f, area.getBottom());
        g.strokePath (grain, juce::PathStrokeType (0.6f + rng.nextFloat() * 1.2f));
    }
    // Inner edge shadow
    juce::ColourGradient edge (juce::Colours::black.withAlpha (0.5f), leftSide ? area.getRight() : area.getX(), 0.0f,
                               juce::Colours::transparentBlack, leftSide ? area.getRight() - 10.0f : area.getX() + 10.0f, 0.0f, false);
    g.setGradientFill (edge);
    g.fillRect (area);
    g.restoreState();
}

void Panel::paintNamePlate (juce::Graphics& g, juce::Rectangle<float> area)
{
    juce::ColourGradient grad (juce::Colour (0xffd9d9d9), 0.0f, area.getY(), juce::Colour (0xffc4c4c4), 0.0f, area.getBottom(), false);
    grad.addColour (0.55, juce::Colour (0xffa9a9a9));
    g.setGradientFill (grad);
    g.fillRect (area);

    juce::Random rng (3);
    for (float y = area.getY(); y < area.getBottom(); y += 1.0f)
    {
        g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.03f + rng.nextFloat() * 0.04f));
        g.drawHorizontalLine ((int) y, area.getX(), area.getRight());
    }
    g.setColour (juce::Colour (0xfff0f0f0));
    g.fillRect (area.withHeight (2.0f));
    g.setColour (juce::Colour (0xff3a2a1c));
    g.fillRect (area.withTop (area.getBottom() - 3.0f));

    if (wordmark != nullptr)
        wordmark->drawWithin (g, { area.getX() + 28.0f, area.getY() + 9.0f, 112.0f, 46.0f },
                              juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid, 1.0f);
}

void Panel::paint (juce::Graphics& g)
{
    using namespace layout;
    g.fillAll (juce::Colour (0xff120c08));

    // Black panel
    const auto panel = juce::Rectangle<float> ((float) panelX, 0.0f, (float) (panelRight - panelX), (float) panelBottom);
    g.setGradientFill (juce::ColourGradient (colours::panelTop, 0.0f, 0.0f, colours::panelBottom, 0.0f, (float) panelBottom, false));
    g.fillRect (panel);
    g.setColour (juce::Colour (0xff0a0a0a));
    g.fillRect (panel.withHeight (6.0f));

    // Section dividers and title rules
    const int bounds[] { controllers, oscBank, mixer, modifiers, output, panelRight };
    for (int i = 0; i < 5; ++i)
    {
        if (i > 0)
        {
            g.setColour (colours::divider);
            g.fillRect ((float) bounds[i] - 1.0f, 6.0f, 2.0f, (float) panelBottom - 6.0f);
        }
        g.setColour (juce::Colour (0xff3a3a3a));
        g.fillRect ((float) bounds[i] + 10.0f, (float) titleY, (float) (bounds[i + 1] - bounds[i]) - 20.0f, 1.0f);
    }

    // Name plate and keyboard well
    paintNamePlate (g, { (float) panelX, (float) plateTop, (float) (panelRight - panelX), (float) (plateBottom + 3 - plateTop) });
    const auto keysArea = juce::Rectangle<float> ((float) panelX, (float) keysTop, (float) (panelRight - panelX), (float) (designHeight - keysTop));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a120c), 0.0f, keysArea.getY(), juce::Colour (0xff0e0906), 0.0f, keysArea.getBottom(), false));
    g.fillRect (keysArea);
    g.setColour (juce::Colour (0xff0a0a0a));
    g.fillRoundedRectangle (62.0f, 482.0f, 190.0f, 146.0f, 6.0f);

    // Power lamp
    {
        const auto c = juce::Point<float> (1352.0f, 172.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0x88ff8a2a), c.x, c.y, juce::Colour (0x00ff8a2a), c.x + 20.0f, c.y, true));
        g.fillEllipse (juce::Rectangle<float> (40.0f, 40.0f).withCentre (c));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffd9a0), c.x - 3.0f, c.y - 3.0f, juce::Colour (0xff8a2c00), c.x + 11.0f, c.y + 11.0f, true));
        g.fillEllipse (juce::Rectangle<float> (22.0f, 22.0f).withCentre (c));
    }

    paintWood (g, { 0.0f, 0.0f, (float) panelX, (float) designHeight }, true);
    paintWood (g, { (float) panelRight, 0.0f, (float) (designWidth - panelRight), (float) designHeight }, false);

    for (const auto& t : texts)
    {
        g.setColour (t.colour);
        g.setFont (labelFont (t.size, t.bold, t.bold ? 0.16f : 0.08f));
        g.drawFittedText (t.text, t.area.toNearestInt(), t.just, 2, 1.0f);
    }
}
}

// ============================================================================ editor
BriizEditor::BriizEditor (BriizProcessor& p)
    : AudioProcessorEditor (p), panel (p)
{
    using P = briiz::ui::Panel;
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (P::designWidth / 2, P::designHeight / 2, P::designWidth * 2, P::designHeight * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) P::designWidth / (double) P::designHeight);
    setSize (juce::roundToInt (P::designWidth * 0.85), juce::roundToInt (P::designHeight * 0.85));
    startTimerHz (10);
}

void BriizEditor::resized()
{
    const float scale = (float) getWidth() / (float) briiz::ui::Panel::designWidth;
    panel.setTransform (juce::AffineTransform::scale (scale));
}
