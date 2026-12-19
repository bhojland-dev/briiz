#include "PluginEditor.h"
#include "Presets.h"
#include "UserPresets.h"
#include "BinaryData.h"

namespace briiz::ui
{
// ============================================================================ resources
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

    // An embedded image, by its file name in Resources/UI.
    juce::Image loadImage (const char* fileName)
    {
        for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
        {
            if (juce::String (BinaryData::originalFilenames[i]) == fileName)
            {
                int size = 0;
                if (auto* data = BinaryData::getNamedResource (BinaryData::namedResourceList[i], size))
                    return juce::ImageCache::getFromMemory (data, size);
            }
        }
        jassertfalse;   // run tools/ui/render-assets.js and rebuild
        return {};
    }

    juce::Rectangle<int> toInt (const geometry::Rect& r)
    {
        return juce::Rectangle<float> (r.x, r.y, r.w, r.h).getSmallestIntegerContainer();
    }

    juce::Rectangle<float> boundsOf (const geometry::Quad& q)
    {
        return juce::Rectangle<float>::findAreaContainingPoints (std::array<juce::Point<float>, 4> {
            juce::Point<float> { q.x0, q.y0 }, { q.x1, q.y1 }, { q.x2, q.y2 }, { q.x3, q.y3 } }.data(), 4);
    }
}

juce::Font panelFont (float size, bool isBold, float tracking)
{
    return juce::Font (juce::FontOptions (isBold ? bold() : semiBold()).withPointHeight (size).withKerningFactor (tracking));
}

juce::AffineTransform toTransform (const geometry::Frame& f)
{
    return { f.xx, f.yx, f.ox, f.xy, f.yy, f.oy };
}

juce::Path toPath (const geometry::Quad& q)
{
    juce::Path p;
    p.startNewSubPath (q.x0, q.y0);
    p.lineTo (q.x1, q.y1);
    p.lineTo (q.x2, q.y2);
    p.lineTo (q.x3, q.y3);
    p.closeSubPath();
    return p;
}

juce::Path toPath (const geometry::Outline& o)
{
    juce::Path p;
    p.startNewSubPath (o.points[0].x, o.points[0].y);
    for (int i = 1; i < o.size; ++i)
        p.lineTo (o.points[i].x, o.points[i].y);
    p.closeSubPath();
    return p;
}

// ============================================================================ look and feel
LookAndFeel::LookAndFeel()
{
    setColour (juce::BubbleComponent::backgroundColourId, juce::Colour (0xf0101010));
    setColour (juce::BubbleComponent::outlineColourId, colours::accent);
    setColour (juce::TooltipWindow::textColourId, colours::label);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff141414));
    setColour (juce::PopupMenu::textColourId, colours::label);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, colours::accent);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::black);
    setColour (juce::PopupMenu::headerTextColourId, colours::accent);

    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a2a2a));
    setColour (juce::TextButton::buttonOnColourId, colours::accent);
    setColour (juce::TextButton::textColourOffId, colours::label);
    setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff3c3c3c));   // the buttons' outline

    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0b0b0b));
    setColour (juce::TextEditor::textColourId, colours::label);
    setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff3c3c3c));
    setColour (juce::TextEditor::focusedOutlineColourId, colours::accent);
    setColour (juce::TextEditor::highlightColourId, colours::accent.withAlpha (0.35f));
    setColour (juce::TextEditor::highlightedTextColourId, colours::label);
    setColour (juce::CaretComponent::caretColourId, colours::accent);
}

void LookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name)
{
    g.setFont (panelFont (13.0f, true, 0.12f));
    g.setColour (findColour (juce::PopupMenu::headerTextColourId));
    g.drawFittedText (name.toUpperCase(), area.reduced (12, 0).withTrimmedTop (4), juce::Justification::bottomLeft, 1);
}

int LookAndFeel::getSliderPopupPlacement (juce::Slider& s)
{
    // The value bubble normally sits above the control. Where there is no room for it above
    // (it would be drawn outside the window), it goes below instead.
    if (auto* panel = s.findParentComponentOfClass<Panel>())
        if (panel->getLocalArea (&s, s.getLocalBounds()).getY() < 50)
            return juce::BubbleComponent::below;

    return juce::BubbleComponent::above;
}

// ============================================================================ knob
Knob::Knob (juce::AudioProcessorValueTreeState& state, const geometry::Knob& g)
    : geo (g), param (state.getParameter (g.param))
{
    jassert (param != nullptr);
    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    setMouseDragSensitivity (220);
    setScrollWheelEnabled (true);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, g.param, *this);
    setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    setTitle (param->getName (64));
    setBounds (toInt (g.hit));
}

void Knob::paint (juce::Graphics& g)
{
    // The design's pointer: a 3 x 12 px bar, 2 px in from the edge of the 36 px cap, turning
    // through 270 degrees. The cap's frame carries the panel's tilt and perspective.
    const auto pos = (float) valueToProportionOfLength (getValue());
    const float angle = juce::degreesToRadians (-135.0f + 270.0f * pos);

    g.addTransform (juce::AffineTransform::rotation (angle)
                        .followedBy (toTransform (geo.cap))
                        .translated ((float) -getX(), (float) -getY()));
    juce::Path bar;
    bar.addRoundedRectangle (-1.5f, -16.0f, 3.0f, 12.0f, 1.5f);

    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.strokePath (bar, juce::PathStrokeType (3.0f));
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.strokePath (bar, juce::PathStrokeType (1.4f));
    g.setGradientFill (juce::ColourGradient (juce::Colours::white, 0.0f, -16.0f, juce::Colour (0xffd8d8d8), 0.0f, -4.0f, false));
    g.fillPath (bar);
}

// ============================================================================ switch
Switch::Switch (juce::AudioProcessorValueTreeState& state, const geometry::Switch& s)
    : juce::Button (s.param), onImage (loadImage (s.image))
{
    setClickingTogglesState (true);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, s.param, *this);
    if (auto* p = state.getParameter (s.param))
        setTitle (p->getName (64));
    setBounds (toInt (s.area));
}

void Switch::paintButton (juce::Graphics& g, bool over, bool)
{
    if (getToggleState() && onImage.isValid())
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (onImage, getLocalBounds().toFloat());
    }
    if (over)
    {
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (2.0f), 3.0f);
    }
}

// ============================================================================ wheel
Wheel::Wheel (const geometry::Wheel& g, bool spring)
    : geo (g), springBack (spring)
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
    const auto area = boundsOf (g.face).getSmallestIntegerContainer();
    setBounds (area);
    face = toPath (g.face);
    face.applyTransform (juce::AffineTransform::translation ((float) -area.getX(), (float) -area.getY()));
}

bool Wheel::hitTest (int x, int y)
{
    return face.getBounds().expanded (4.0f).contains ((float) x, (float) y);
}

void Wheel::paint (juce::Graphics& g)
{
    // Drawn in the face's own coordinates (30 x 100 design px), like the design's CSS:
    // ribs of 3 px dark, 1 px light, 2 px mid, under the drum's curvature shading.
    const float w = geometry::wheelFaceWidth, h = geometry::wheelFaceHeight;
    const auto norm = (float) valueToProportionOfLength (getValue());
    const float markY = h * (0.9f - 0.8f * norm);   // index mark: bottom = minimum, top = maximum

    g.reduceClipRegion (face);
    g.addTransform (toTransform (geo.frame).translated ((float) -getX(), (float) -getY()));

    g.setColour (juce::Colour (0xff121212));
    g.fillRect (0.0f, 0.0f, w, h);
    const float phase = std::fmod (markY, 6.0f);
    for (float y = phase - 6.0f; y < h; y += 6.0f)
    {
        g.setColour (juce::Colour (0xff555555));
        g.fillRect (0.0f, y + 3.0f, w, 1.0f);
        g.setColour (juce::Colour (0xff262626));
        g.fillRect (0.0f, y + 4.0f, w, 2.0f);
    }
    g.setColour (juce::Colour (0xffbdbdbd));
    g.fillRect (0.0f, markY - 1.0f, w, 2.0f);

    juce::ColourGradient across (juce::Colours::black.withAlpha (0.55f), 0.0f, 0.0f, juce::Colours::black.withAlpha (0.55f), w, 0.0f, false);
    across.addColour (0.45, juce::Colours::white.withAlpha (0.10f));
    g.setGradientFill (across);
    g.fillRect (0.0f, 0.0f, w, h);

    juce::ColourGradient along (juce::Colours::black.withAlpha (0.92f), 0.0f, 0.0f, juce::Colours::black.withAlpha (0.92f), 0.0f, h, false);
    along.addColour (0.32, juce::Colours::transparentBlack);
    along.addColour (0.50, juce::Colour (0x1affecd2));
    along.addColour (0.68, juce::Colours::transparentBlack);
    g.setGradientFill (along);
    g.fillRect (0.0f, 0.0f, w, h);
}

void Wheel::mouseUp (const juce::MouseEvent& e)
{
    juce::Slider::mouseUp (e);
    if (springBack)
        setValue (0.0, juce::sendNotificationSync);
}

// ============================================================================ keys
Keys::Keys (juce::MidiKeyboardState& s, const juce::Image& panelImage) : state (s), backdrop (panelImage)
{
    juce::Rectangle<float> area;
    int white = 0, blackIndex = 0;
    for (int i = 0; i < numKeys; ++i)
    {
        static constexpr bool isBlack[12] { false, true, false, true, false, false, true, false, true, false, true, false };
        black[(size_t) i] = isBlack[i % 12];
        auto& key = keys[(size_t) i];
        if (black[(size_t) i])
        {
            key = toPath (geometry::blackKeys[blackIndex++]);
        }
        else
        {
            key = toPath (geometry::whiteKeys[white]);           // top
            key.addPath (toPath (geometry::whiteKeyFronts[white])); // and front face
            ++white;
        }
        area = area.isEmpty() ? key.getBounds() : area.getUnion (key.getBounds());
    }
    jassert (white == 29 && blackIndex == 20);

    const auto bounds = area.getSmallestIntegerContainer();
    for (auto& k : keys)
        k.applyTransform (juce::AffineTransform::translation ((float) -bounds.getX(), (float) -bounds.getY()));
    setBounds (bounds);
    setTitle ("Keyboard");
    startTimerHz (30);
}

int Keys::noteAt (juce::Point<float> p) const
{
    for (int pass = 0; pass < 2; ++pass)          // black keys lie on top
        for (int i = 0; i < numKeys; ++i)
            if (black[(size_t) i] == (pass == 0) && keys[(size_t) i].contains (p))
                return geometry::lowestNote + i;
    return -1;
}

float Keys::velocityAt (int note, juce::Point<float> p) const
{
    const auto r = keys[(size_t) (note - geometry::lowestNote)].getBounds();
    return juce::jlimit (0.3f, 1.0f, 0.3f + 0.7f * (p.y - r.getY()) / juce::jmax (1.0f, r.getHeight()));
}

void Keys::play (int note, juce::Point<float> p)
{
    if (note == mouseNote)
        return;
    if (mouseNote >= 0)
        state.noteOff (1, mouseNote, 0.0f);
    mouseNote = note;
    if (note >= 0)
        state.noteOn (1, note, velocityAt (note, p));
    timerCallback();
}

void Keys::mouseDown (const juce::MouseEvent& e) { play (noteAt (e.position), e.position); }
void Keys::mouseDrag (const juce::MouseEvent& e) { play (noteAt (e.position), e.position); }
void Keys::mouseUp (const juce::MouseEvent& e)   { play (-1, e.position); }

void Keys::timerCallback()
{
    for (int i = 0; i < numKeys; ++i)
    {
        const bool on = state.isNoteOnForChannels (0xffff, geometry::lowestNote + i);
        if (on != lit[(size_t) i])
        {
            lit[(size_t) i] = on;
            repaint (keys[(size_t) i].getBounds().getSmallestIntegerContainer().expanded (1));
        }
    }
}

void Keys::paint (juce::Graphics& g)
{
    bool anyWhite = false;
    for (int i = 0; i < numKeys; ++i)
    {
        if (! lit[(size_t) i] || black[(size_t) i])
            continue;
        // A pressed key dips under the name plate's shadow and picks up the accent colour.
        const auto& key = keys[(size_t) i];
        const auto r = key.getBounds();
        juce::ColourGradient dip (juce::Colours::black.withAlpha (0.30f), 0.0f, r.getY(),
                                  juce::Colours::black.withAlpha (0.06f), 0.0f, r.getBottom(), false);
        g.setGradientFill (dip);
        g.fillPath (key);
        g.setColour (colours::accent.withAlpha (0.16f));
        g.fillPath (key);
        anyWhite = true;
    }

    // The black keys stand above the white ones: put them back over any white key's shading.
    const auto clip = g.getClipBounds().toFloat();
    for (int i = 0; i < numKeys; ++i)
    {
        const auto& key = keys[(size_t) i];
        if (! black[(size_t) i] || ! key.getBounds().intersects (clip))
            continue;
        if (anyWhite)
        {
            juce::Graphics::ScopedSaveState saved (g);
            g.reduceClipRegion (key);
            g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
            g.drawImage (backdrop, juce::Rectangle<float> ((float) -getX(), (float) -getY(), geometry::width, geometry::height));
        }
        if (lit[(size_t) i])
        {
            g.setColour (colours::accent.withAlpha (0.38f));
            g.fillPath (key);
        }
    }
}

// ============================================================================ backdrop
Backdrop::Backdrop (const juce::Image& im) : image (im)
{
    setOpaque (true);
    setInterceptsMouseClicks (false, false);
    setBufferedToImage (true);   // drawn once per window size, then only copied
}

void Backdrop::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (image, getLocalBounds().toFloat());
}

// ============================================================================ panel
Panel::Panel (BriizProcessor& p)
    : proc (p), background (loadImage ("panel.jpg")), keys (p.keyboardState, background)
{
    setLookAndFeel (&lnf);
    setSize (designWidth, designHeight);
    setOpaque (true);

    backdrop.setBounds (getLocalBounds());
    addAndMakeVisible (backdrop);
    overlay.setBounds (getLocalBounds());
    addAndMakeVisible (overlay);

    for (const auto& k : geometry::knobs)
    {
        auto knob = std::make_unique<Knob> (proc.state, k);
        knob->setPopupDisplayEnabled (true, true, this, 1200);
        if (k.hasValue)
        {
            const auto area = valueArea (k);
            knob->onValueChange = [this, area] { overlay.repaint (area); };
        }
        addAndMakeVisible (*knob);
        knobs.push_back (std::move (knob));
    }

    for (const auto& s : geometry::switches)
    {
        switches.push_back (std::make_unique<Switch> (proc.state, s));
        addAndMakeVisible (*switches.back());
    }

    pitchWheel.onValueChange = [this] { proc.uiPitchBend.store ((float) pitchWheel.getValue()); };
    pitchWheel.setTitle ("Pitch wheel");
    modWheel.setTitle ("Modulation wheel");
    modWheelAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.state, pid::modWheel, modWheel);
    modWheel.setPopupDisplayEnabled (true, true, this, 1200);
    addAndMakeVisible (pitchWheel);
    addAndMakeVisible (modWheel);

    addAndMakeVisible (keys);

    presetButton.setBounds (toInt (geometry::presetBox));
    presetButton.onClick = [this] { showPresetMenu(); };
    addAndMakeVisible (presetButton);

    refreshPreset();
}

Panel::~Panel()
{
    setLookAndFeel (nullptr);
}

juce::Rectangle<int> Panel::valueArea (const geometry::Knob& k) const
{
    // Generous: wide enough for the longest read-out, tall enough for the font.
    return juce::Rectangle<float> (-48.0f, -k.valueSize, 96.0f, k.valueSize * 2.0f)
               .transformedBy (toTransform (k.value))
               .getSmallestIntegerContainer();
}

void Panel::refreshPreset()
{
    const int change = proc.presets.getChangeCount();
    if (change != shownPresetChange)
    {
        shownPresetChange = change;
        overlay.repaint (presetArea());
    }
}

juce::Rectangle<int> Panel::presetArea() const
{
    return toInt (geometry::presetBox).expanded (4);
}

void Panel::paintOverlay (juce::Graphics& g)
{
    // Orange read-outs under the knobs, on the tilted panel.
    for (const auto& knob : knobs)
    {
        const auto& k = knob->geo;
        if (! k.hasValue)
            continue;
        juce::Graphics::ScopedSaveState saved (g);
        g.addTransform (toTransform (k.value));
        g.setColour (juce::Colour (k.valueColour));
        g.setFont (panelFont (k.valueSize, false, k.valueTracking));
        g.drawText (knob->param->getCurrentValueAsText().toUpperCase(),
                    juce::Rectangle<float> (-48.0f, -k.valueSize * 0.5f, 96.0f, k.valueSize),
                    juce::Justification::centred, false);
    }

    // The preset's name, in the name plate's perspective.
    {
        juce::Graphics::ScopedSaveState saved (g);
        g.addTransform (toTransform (geometry::presetText));
        g.setColour (juce::Colour (geometry::presetColour));
        g.setFont (panelFont (geometry::presetTextSize, true, 0.0f));
        const float h = geometry::presetTextSize * 1.4f;
        g.drawText (proc.presets.getName(), juce::Rectangle<float> (0.0f, -h * 0.5f, 160.0f, h),
                    juce::Justification::centredLeft, true);
    }
}

// ============================================================================ presets
namespace
{
    enum MenuIds { saveAsId = 9001, renameId, deleteId, userBaseId = 10000 };
}

void Panel::showPresetMenu()
{
    using Kind = PresetManager::Kind;
    const auto kind = proc.presets.getKind();
    const auto current = proc.presets.getName();

    juce::PopupMenu menu;
    menu.setLookAndFeel (&lnf);
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        menu.addItem (i + 1, proc.getProgramName (i), true, kind == Kind::factory && proc.getCurrentProgram() == i);

    menu.addSectionHeader ("User");
    const auto files = userPresets::list();
    for (int i = 0; i < files.size(); ++i)
    {
        const auto name = files[i].getFileNameWithoutExtension();
        menu.addItem (userBaseId + i, name, true, kind == Kind::user && name.equalsIgnoreCase (current));
    }
    if (files.isEmpty())
        menu.addItem (juce::PopupMenu::Item ("No saved presets yet").setEnabled (false));

    const bool userPresetShown = proc.presets.currentFile().existsAsFile();
    menu.addSeparator();
    menu.addItem (saveAsId, juce::String::fromUTF8 ("Save As\u2026"));
    menu.addItem (renameId, juce::String::fromUTF8 ("Rename\u2026"), userPresetShown);
    menu.addItem (deleteId, "Delete", userPresetShown);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetButton)
                                                  .withMinimumWidth (presetButton.getWidth()),
                        [safe = juce::Component::SafePointer<Panel> (this), files] (int id)
    {
        if (safe == nullptr || id == 0)
            return;
        auto& self = *safe;

        if (id >= userBaseId && id - userBaseId < files.size())
        {
            const auto& file = files[id - userBaseId];
            if (! self.proc.presets.load (file))
                self.openDialog (Dialog::Options::notice ("Can't open the preset",
                                                           "\"" + file.getFileNameWithoutExtension() + "\" could not be read."));
        }
        else if (id == saveAsId)   self.saveAs();
        else if (id == renameId)   self.rename();
        else if (id == deleteId)   self.remove();
        else if (id >= 1 && id <= self.proc.getNumPrograms())
            self.proc.setCurrentProgram (id - 1);

        self.refreshPreset();
    });
}

namespace
{
    juce::String quoted (const juce::String& name)
    {
        return juce::String::fromUTF8 ("\u201c") + name + juce::String::fromUTF8 ("\u201d");
    }

    constexpr auto noName = "Type a name for the preset.";
}

void Panel::showProblem (const juce::String& title, const juce::Result& result)
{
    if (result.failed())
        openDialog (Dialog::Options::notice (title, result.getErrorMessage()));
    refreshPreset();
}

void Panel::replaceIfAllowed (const juce::File& existing, std::function<void()> action)
{
    if (! existing.existsAsFile())
    {
        action();
        return;
    }
    openDialog (Dialog::Options::confirm ("Replace preset?",
                                          "A preset called " + quoted (existing.getFileNameWithoutExtension())
                                              + " already exists. Do you want to replace it?",
                                          "Replace", std::move (action)));
}

void Panel::saveAs()
{
    const auto start = proc.presets.getKind() == PresetManager::Kind::none ? juce::String() : proc.presets.getName();

    openDialog (Dialog::Options::askName ("Save preset", "Give your sound a name.", "Save", start,
                                          [this] (const juce::String& typed) -> juce::String
    {
        const auto name = userPresets::cleanName (typed);
        if (name.isEmpty())
            return noName;

        replaceIfAllowed (userPresets::find (name), [this, name]
        {
            showProblem ("Can't save the preset", proc.presets.save (name));
        });
        return {};
    }));
}

void Panel::rename()
{
    const auto from = proc.presets.getName();
    openDialog (Dialog::Options::askName ("Rename preset", {}, "Rename", from,
                                          [this, from] (const juce::String& typed) -> juce::String
    {
        const auto name = userPresets::cleanName (typed);
        if (name.isEmpty())
            return noName;
        if (name == from)
            return {};

        // Another preset already has the name (only the capitals changing is fine).
        const auto existing = name.equalsIgnoreCase (from) ? juce::File() : userPresets::find (name);
        replaceIfAllowed (existing, [this, name]
        {
            showProblem ("Can't rename the preset", proc.presets.rename (name));
        });
        return {};
    }));
}

void Panel::remove()
{
    openDialog (Dialog::Options::confirm ("Delete preset?",
                                          "Do you want to delete " + quoted (proc.presets.getName()) + "? It is moved to the Trash.",
                                          "Delete", [this]
    {
        showProblem ("Can't delete the preset", proc.presets.remove());
    }));
}

void Panel::openDialog (Dialog::Options options)
{
    closeDialog();
    dialog = std::make_unique<Dialog> (std::move (options), [this] (Dialog* d) { closeDialog (d); });
    dialog->setBounds (getLocalBounds());
    addAndMakeVisible (*dialog);
    dialog->start();
}

void Panel::closeDialog (Dialog* which)
{
    if (dialog == nullptr || (which != nullptr && dialog.get() != which))
        return;

    // The box may be closing from one of its own buttons: delete it once that call is over.
    auto* d = dialog.release();
    removeChildComponent (d);
    juce::MessageManager::callAsync ([d] { delete d; });
}

// ============================================================================ dialog
Dialog::Options Dialog::Options::notice (const juce::String& title, const juce::String& message)
{
    Options o;
    o.title = title;
    o.message = message;
    o.okText = "OK";
    o.canCancel = false;
    return o;
}

Dialog::Options Dialog::Options::confirm (const juce::String& title, const juce::String& message,
                                          const juce::String& okText, std::function<void()> action)
{
    Options o;
    o.title = title;
    o.message = message;
    o.okText = okText;
    o.onOk = [action = std::move (action)] (const juce::String&) { action(); return juce::String(); };
    return o;
}

Dialog::Options Dialog::Options::askName (const juce::String& title, const juce::String& message, const juce::String& okText,
                                          const juce::String& start, std::function<juce::String (const juce::String&)> onOk)
{
    Options o;
    o.title = title;
    o.message = message;
    o.okText = okText;
    o.asksForName = true;
    o.name = start;
    o.onOk = std::move (onOk);
    return o;
}

Dialog::Dialog (Options o, std::function<void (Dialog*)> closeFn)
    : options (std::move (o)), close (std::move (closeFn))
{
    setWantsKeyboardFocus (true);

    if (options.asksForName)
    {
        field.setFont (panelFont (17.0f, false, 0.02f));
        field.setIndents (10, 7);
        field.setInputRestrictions (40);
        field.setText (options.name, false);
        field.setSelectAllWhenFocused (true);
        field.setTitle (options.title);
        field.onReturnKey = [this] { ok(); };
        field.onEscapeKey = [this] { close (this); };
        field.onTextChange = [this] { if (error.isNotEmpty()) { error.clear(); repaint (errorArea); } };
        addAndMakeVisible (field);
    }

    okButton.setButtonText (options.okText);
    okButton.setToggleState (true, juce::dontSendNotification);   // drawn in the accent colour
    okButton.setClickingTogglesState (false);
    okButton.onClick = [this] { ok(); };
    cancelButton.onClick = [this] { close (this); };

    if (options.canCancel)
        addAndMakeVisible (cancelButton);
    addAndMakeVisible (okButton);
}

juce::Rectangle<int> Dialog::box() const
{
    const int h = options.asksForName ? (options.message.isEmpty() ? 182 : 206) : 168;
    return getLocalBounds().withSizeKeepingCentre (400, h);
}

void Dialog::resized()
{
    auto r = box().reduced (24, 20);
    titleArea = r.removeFromTop (28);
    auto buttons = r.removeFromBottom (34);
    okButton.setBounds (buttons.removeFromRight (108));
    buttons.removeFromRight (10);
    cancelButton.setBounds (buttons.removeFromRight (108));

    r.removeFromBottom (6);
    if (options.asksForName)
    {
        if (options.message.isNotEmpty())
            messageArea = r.removeFromTop (26);
        r.removeFromTop (6);
        field.setBounds (r.removeFromTop (36));
        errorArea = r.removeFromTop (24);
    }
    else
    {
        messageArea = r.withTrimmedTop (6);
        errorArea = {};
    }
}

void Dialog::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.55f));

    const auto b = box().toFloat();
    juce::Path shape;
    shape.addRoundedRectangle (b, 8.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.7f), 28, { 0, 10 }).drawForPath (g, shape);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff222222), b.getTopLeft(),
                                             juce::Colour (0xff141414), b.getBottomLeft(), false));
    g.fillPath (shape);
    g.setColour (juce::Colour (0xff3a3a3a));
    g.strokePath (shape, juce::PathStrokeType (1.0f));
    g.setColour (juce::Colours::white.withAlpha (0.06f));   // a little light on the top edge
    g.drawHorizontalLine ((int) b.getY() + 1, b.getX() + 8.0f, b.getRight() - 8.0f);

    g.setColour (colours::label);
    g.setFont (panelFont (21.0f, true, 0.04f));
    g.drawText (options.title, titleArea, juce::Justification::centredLeft, true);

    g.setColour (juce::Colour (0xffb4b4b4));
    g.setFont (panelFont (16.0f, false, 0.02f));
    g.drawFittedText (options.message, messageArea, juce::Justification::topLeft, 3, 1.0f);

    if (error.isNotEmpty())
    {
        g.setColour (colours::accent);
        g.setFont (panelFont (15.0f, false, 0.02f));
        g.drawText (error, errorArea, juce::Justification::centredLeft, true);
    }
}

bool Dialog::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)  { close (this); return true; }
    if (key == juce::KeyPress::returnKey)  { ok();    return true; }
    return true;   // the panel has no keyboard use while the box is open
}

void Dialog::start()
{
    if (options.asksForName)
        field.grabKeyboardFocus();
    else
        grabKeyboardFocus();
}

void Dialog::ok()
{
    const auto problem = options.onOk != nullptr ? options.onOk (field.getText()) : juce::String();
    if (problem.isNotEmpty())
    {
        error = problem;   // shown under the name; the box stays open
        repaint (errorArea);
        field.grabKeyboardFocus();
        return;
    }
    close (this);   // does nothing if onOk has already put another box in this one's place
}
}

// ============================================================================ editor
BriizEditor::BriizEditor (BriizProcessor& p)
    : AudioProcessorEditor (p), panel (p)
{
    using P = briiz::ui::Panel;
    addAndMakeVisible (panel);
    setResizable (true, true);
    setResizeLimits (juce::roundToInt (P::designWidth * 0.6), juce::roundToInt (P::designHeight * 0.6),
                     P::designWidth * 2, P::designHeight * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) P::designWidth / (double) P::designHeight);
    setSize (P::designWidth, P::designHeight);
    startTimerHz (10);
}

void BriizEditor::resized()
{
    const float scale = (float) getWidth() / (float) briiz::ui::Panel::designWidth;
    panel.setTransform (juce::AffineTransform::scale (scale));
}
