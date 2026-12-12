#include "PluginEditor.h"

using namespace juce;

Font uiFont (float h, bool bold)
{
    auto o = FontOptions (h);
    return Font (bold ? o.withStyle ("Bold") : o);
}

static constexpr float kStart = MathConstants<float>::pi * 1.2f, kEnd = MathConstants<float>::pi * 2.8f;

//==============================================================================
//  Look
//==============================================================================
RackLook::RackLook()
{
    setColour (PopupMenu::backgroundColourId, Pal::panel);
    setColour (PopupMenu::textColourId, Pal::text);
    setColour (PopupMenu::highlightedBackgroundColourId, Pal::blue.withAlpha (0.35f));
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (ComboBox::textColourId, Pal::text);
    setColour (ComboBox::backgroundColourId, Pal::panel);
    setColour (ComboBox::outlineColourId, Pal::panelEdge);
    setColour (ComboBox::arrowColourId, Pal::dim);
    setColour (TextButton::textColourOffId, Pal::text);
    setColour (Label::textColourId, Pal::text);
    setColour (Label::textWhenEditingColourId, Pal::text);
    setColour (TextEditor::backgroundColourId, Pal::panel);
    setColour (TextEditor::textColourId, Pal::text);
    setColour (TextEditor::highlightColourId, Pal::blue.withAlpha (0.4f));
    setColour (TextEditor::outlineColourId, Pal::blue);
    setColour (TextEditor::focusedOutlineColourId, Pal::blue);
    setColour (CaretComponent::caretColourId, Pal::text);
    setColour (AlertWindow::backgroundColourId, Pal::panel);
    setColour (AlertWindow::textColourId, Pal::text);
    setColour (AlertWindow::outlineColourId, Pal::panelEdge);
}

void RackLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    const int macroIndex = (int) s.getProperties().getWithDefault ("macro", -1);
    const bool big = macroIndex >= 0;
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f * (big ? 0.74f : 0.72f);
    const auto c = b.getCentre();
    const float angle = start + pos * (end - start);
    auto angleOf = [&] (float v) { return start + jlimit (0.0f, 1.0f, v) * (end - start); };

    // track
    {
        Path tr;
        tr.addCentredArc (c.x, c.y, r * 1.14f, r * 1.14f, 0.0f, start, end, true);
        g.setColour (Pal::faint.withAlpha (0.7f));
        g.strokePath (tr, PathStrokeType ((big ? 4.0f : 2.0f) * uiScale, PathStrokeType::curved, PathStrokeType::rounded));
    }
    // value arc
    if (pos > 0.001f)
    {
        Path arc;
        arc.addCentredArc (c.x, c.y, r * 1.14f, r * 1.14f, 0.0f, start, angle, true);
        g.setColour ((big ? Pal::macro (macroIndex) : Pal::blue).withAlpha (s.isMouseOverOrDragging() ? 1.0f : 0.85f));
        g.strokePath (arc, PathStrokeType ((big ? 4.0f : 2.0f) * uiScale, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // Bitwig-style modulation range + live position on macro knobs
    if (big && proc != nullptr && proc->getType (macroIndex) != mods::off)
    {
        const float knobV = proc->getKnob (macroIndex);
        const float depth = proc->getDepth (macroIndex);
        const float to = jlimit (0.0f, 1.0f, knobV + depth);
        if (std::abs (to - knobV) > 0.002f)
        {
            Path mod;
            mod.addCentredArc (c.x, c.y, r * 1.30f, r * 1.30f, 0.0f, angleOf (jmin (knobV, to)), angleOf (jmax (knobV, to)), true);
            g.setColour (Pal::gold.withAlpha (0.9f));
            g.strokePath (mod, PathStrokeType (3.0f * uiScale, PathStrokeType::curved, PathStrokeType::rounded));
        }
        const auto p = c.getPointOnCircumference (r * 1.30f, angleOf (proc->macroOut[(size_t) macroIndex].load()));
        const float d = 7.0f * uiScale;
        g.setColour (Pal::live);
        g.fillEllipse (p.x - d * 0.5f, p.y - d * 0.5f, d, d);
    }

    // body
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillEllipse (c.x - r, c.y - r + 2.0f * uiScale, r * 2, r * 2);
    g.setGradientFill (ColourGradient (Pal::knobTop, c.x, c.y - r, Pal::knobBottom, c.x, c.y + r, false));
    g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
    g.setColour (Colours::white.withAlpha (0.12f));
    g.drawEllipse (c.x - r + 0.5f, c.y - r + 0.5f, r * 2 - 1, r * 2 - 1, 1.0f);

    if (big)
    {
        const float ri = r * 0.80f;
        g.setColour (Colour (0xff131c26));
        g.fillEllipse (c.x - ri, c.y - ri, ri * 2, ri * 2);
        g.setColour (Pal::text);
        g.setFont (uiFont (r * 0.36f, true));
        g.drawText (String (roundToInt (pos * 100.0f)) + "%", Rectangle<float> (c.x - ri, c.y - r * 0.22f, ri * 2, r * 0.44f), Justification::centred);
    }

    const auto p1 = c.getPointOnCircumference (big ? r * 0.84f : r * 0.3f, angle);
    const auto p2 = c.getPointOnCircumference (r * 0.97f, angle);
    g.setColour (Colours::white);
    g.drawLine ({ p1, p2 }, (big ? 3.0f : 2.2f) * uiScale);
}

void RackLook::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const bool learn = (bool) b.getProperties().getWithDefault ("learn", false);
    const float rad = r.getHeight() * 0.5f;
    if (on)
    {
        g.setColour (learn ? Pal::gold : Pal::blue);
        g.fillRoundedRectangle (r, rad);
        return;
    }
    g.setColour (down ? Pal::blue.withAlpha (0.25f) : (over ? Colour (0xff1a2633) : Pal::panel));
    g.fillRoundedRectangle (r, rad);
    g.setColour (over ? Pal::blue.withAlpha (0.7f) : Pal::panelEdge);
    g.drawRoundedRectangle (r, rad, 1.0f);
}

void RackLook::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    g.setColour (b.getToggleState() ? Pal::badge : Pal::text);
    g.setFont (uiFont (12.5f * uiScale, true));
    g.drawText (b.getButtonText(), b.getLocalBounds().reduced ((int) (6 * uiScale), 0), Justification::centred);
}


void RackLook::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (box.isMouseOver (true) ? Colour (0xff1a2633) : Pal::panel);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (box.isMouseOver (true) ? Pal::blue.withAlpha (0.7f) : Pal::panelEdge);
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    Path arrow;
    const float ax = (float) w - 14.0f * uiScale, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4 * uiScale, ay - 2 * uiScale, ax + 4 * uiScale, ay - 2 * uiScale, ax, ay + 3 * uiScale);
    g.setColour (Pal::dim);
    g.fillPath (arrow);
}

Font RackLook::getComboBoxFont (ComboBox&) { return uiFont (12.5f * uiScale, true); }
Font RackLook::getPopupMenuFont() { return uiFont (14.0f * uiScale); }
Font RackLook::getLabelFont (Label& l) { return uiFont (l.getHeight() * 0.62f, true); }
void RackLook::positionComboBoxText (ComboBox& box, Label& l)
{
    l.setBounds ((int) (10 * uiScale), 0, box.getWidth() - (int) (26 * uiScale), box.getHeight());
    l.setFont (getComboBoxFont (box));
}

//==============================================================================
//  SmallKnob
//==============================================================================
SmallKnob::SmallKnob (const String& t) : title (t)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (kStart, kEnd, true);
    slider.setMouseDragSensitivity (200);
    addAndMakeVisible (slider);
    slider.addListener (this);
    slider.addMouseListener (this, false);
}

SmallKnob::~SmallKnob() { slider.removeListener (this); }

void SmallKnob::attach (AudioProcessorValueTreeState& s, const String& id)
{
    attachment.reset();
    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
    if (auto* p = s.getParameter (id))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    repaint();
}

void SmallKnob::resized()
{
    auto b = getLocalBounds();
    b.removeFromBottom ((int) (16 * uiScale));
    slider.setBounds (b);
}

void SmallKnob::paint (Graphics& g)
{
    auto lab = getLocalBounds().removeFromBottom ((int) (16 * uiScale)).toFloat();
    const bool active = slider.isMouseOverOrDragging();
    g.setFont (uiFont (11.0f * uiScale, true));
    g.setColour (active ? Pal::blue : Pal::dim);
    g.drawText (active ? slider.getTextFromValue (slider.getValue()) : title, lab, Justification::centred);
}

//==============================================================================
//  Scope
//==============================================================================
void ScopeView::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Pal::panel);
    g.fillRoundedRectangle (r, 6.0f * uiScale);
    g.setColour (Pal::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f * uiScale, 1.0f);

    auto in = r.reduced (6.0f * uiScale);
    g.setColour (Pal::faint.withAlpha (0.4f));
    g.drawHorizontalLine ((int) in.getCentreY(), in.getX(), in.getRight());

    Path p;
    const int n = (int) hist.size();
    for (int i = 0; i < n; ++i)
    {
        const float v = hist[(size_t) ((pos + i) % n)];
        const float x = in.getX() + in.getWidth() * (float) i / (float) (n - 1);
        const float y = in.getBottom() - v * in.getHeight();
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (colour);
    g.strokePath (p, PathStrokeType (1.8f * uiScale, PathStrokeType::curved, PathStrokeType::rounded));

    g.setColour (Pal::dim);
    g.setFont (uiFont (10.0f * uiScale, true));
    g.drawText ("MACRO OUTPUT", r.reduced (8 * uiScale, 4 * uiScale), Justification::topLeft);
}

//==============================================================================
//  Modulator strip
//==============================================================================
ModStrip::ModStrip (PlugMacroRackProcessor& p) : proc (p)
{
    const char* names[] = { "OFF", "LFO", "ADSR", "FOLLOWER" };
    for (int i = 0; i < 4; ++i)
    {
        auto* b = typeButtons.add (new TextButton (names[i]));
        b->onClick = [this, i] { setType (i); };
        addAndMakeVisible (b);
    }

    StringArray shapes { "Sine", "Triangle", "Saw up", "Saw down", "Square", "Random", "Smooth random" };
    shape.addItemList (shapes, 1);
    for (auto* d : mods::divisionNames) division.addItem (d, division.getNumItems() + 1);
    retrig.addItemList ({ "Free running", "Restart on play", "Restart on MIDI note" }, 1);
    for (auto* t : mods::envTriggerNames) envTrig.addItem (t, envTrig.getNumItems() + 1);
    folSrc.addItemList ({ "This track", "Sidechain 3/4" }, 1);
    for (auto* c : { &shape, &division, &retrig, &envTrig, &folSrc })
        addChildComponent (c);

    sync.setClickingTogglesState (true);
    sync.setTooltip ("Sync the LFO to the project tempo");
    addChildComponent (sync);

    for (auto* k : { &rate, &phase, &smooth, &depth, &attack, &decay, &sustain, &release, &fAttack, &fRelease, &fGain })
        addChildComponent (k);
    depth.slider.setTooltip ("How far the modulator moves the macro. Negative = downwards.");

    addAndMakeVisible (scope);
    setMacro (0);
}

void ModStrip::setMacro (int m)
{
    macro = m;
    auto& s = proc.apvts;
    aShape = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, pmr::pid (m, "lfoShape"), shape);
    aDiv = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, pmr::pid (m, "lfoDiv"), division);
    aRetrig = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, pmr::pid (m, "lfoRetrig"), retrig);
    aEnvTrig = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, pmr::pid (m, "envTrig"), envTrig);
    aFolSrc = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, pmr::pid (m, "folSrc"), folSrc);
    aSync = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (s, pmr::pid (m, "lfoSync"), sync);
    rate.attach (s, pmr::pid (m, "lfoRate"));
    phase.attach (s, pmr::pid (m, "lfoPhase"));
    smooth.attach (s, pmr::pid (m, "lfoSmooth"));
    depth.attach (s, pmr::pid (m, "depth"));
    attack.attach (s, pmr::pid (m, "envA"));
    decay.attach (s, pmr::pid (m, "envD"));
    sustain.attach (s, pmr::pid (m, "envS"));
    release.attach (s, pmr::pid (m, "envR"));
    fAttack.attach (s, pmr::pid (m, "folAtk"));
    fRelease.attach (s, pmr::pid (m, "folRel"));
    fGain.attach (s, pmr::pid (m, "folGain"));
    shownType = -1;
    scope.clear();
    scope.colour = Pal::macro (m);
    refresh();
}

void ModStrip::setType (int t)
{
    if (auto* p = proc.apvts.getParameter (pmr::pid (macro, "type")))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) t));
        p->endChangeGesture();
    }
    refresh();
}

void ModStrip::refresh()
{
    const int t = proc.getType (macro);
    const bool syncOn = sync.getToggleState();
    if (t != shownType || syncOn != shownSync)
    {
        shownType = t;
        shownSync = syncOn;
        for (int i = 0; i < typeButtons.size(); ++i)
            typeButtons[i]->setToggleState (i == t, dontSendNotification);
        layoutControls();
        repaint();
    }
}

void ModStrip::resized()
{
    auto b = getLocalBounds().reduced ((int) (12 * uiScale), (int) (10 * uiScale));
    typeArea = b.removeFromLeft ((int) (210 * uiScale));
    b.removeFromLeft ((int) (14 * uiScale));
    scopeArea = b.removeFromRight ((int) (220 * uiScale));
    b.removeFromRight ((int) (14 * uiScale));
    controlsArea = b;

    // 2 x 2 type buttons
    auto ta = typeArea.withSizeKeepingCentre (typeArea.getWidth(), (int) (70 * uiScale));
    const int bw = (ta.getWidth() - (int) (6 * uiScale)) / 2, bh = (ta.getHeight() - (int) (6 * uiScale)) / 2;
    for (int i = 0; i < 4; ++i)
        typeButtons[i]->setBounds (ta.getX() + (i % 2) * (bw + (int) (6 * uiScale)), ta.getY() + (i / 2) * (bh + (int) (6 * uiScale)), bw, bh);

    scope.uiScale = uiScale;
    scope.setBounds (scopeArea);
    for (auto* k : { &rate, &phase, &smooth, &depth, &attack, &decay, &sustain, &release, &fAttack, &fRelease, &fGain })
        k->uiScale = uiScale;
    layoutControls();
}

void ModStrip::layoutControls()
{
    for (auto* c : { (Component*) &shape, (Component*) &division, (Component*) &retrig, (Component*) &envTrig, (Component*) &folSrc, (Component*) &sync,
                     (Component*) &rate, (Component*) &phase, (Component*) &smooth, (Component*) &depth, (Component*) &attack, (Component*) &decay,
                     (Component*) &sustain, (Component*) &release, (Component*) &fAttack, (Component*) &fRelease, (Component*) &fGain })
        c->setVisible (false);
    captions.clear();

    auto b = controlsArea;
    const int comboW = (int) (150 * uiScale), comboH = (int) (26 * uiScale), knobW = (int) (68 * uiScale), gap = (int) (10 * uiScale);
    const int capH = (int) (14 * uiScale);
    auto comboColumn = [&] (Component& top, const String& topCap, Component* bottom, const String& bottomCap)
    {
        auto col = b.removeFromLeft (comboW);
        b.removeFromLeft (gap);
        auto half1 = col.removeFromTop (col.getHeight() / 2);
        captions.add ({ half1.removeFromTop (capH), topCap });
        top.setBounds (half1.removeFromTop (comboH));
        top.setVisible (true);
        if (bottom != nullptr)
        {
            captions.add ({ col.removeFromTop (capH), bottomCap });
            bottom->setBounds (col.removeFromTop (comboH));
            bottom->setVisible (true);
        }
    };
    auto knob = [&] (SmallKnob& k)
    {
        k.setBounds (b.removeFromLeft (knobW).withSizeKeepingCentre (knobW, jmin (b.getHeight(), (int) (84 * uiScale))));
        k.setVisible (true);
    };

    const int t = shownType < 0 ? proc.getType (macro) : shownType;
    if (t == mods::lfo)
    {
        comboColumn (shape, "SHAPE", &retrig, "RETRIGGER");
        if (sync.getToggleState())
            comboColumn (sync, "TIMING", &division, "RATE");
        else
        {
            comboColumn (sync, "TIMING", nullptr, {});
            knob (rate);
        }
        knob (phase);
        knob (smooth);
        knob (depth);
    }
    else if (t == mods::adsr)
    {
        comboColumn (envTrig, "TRIGGER", nullptr, {});
        knob (attack);
        knob (decay);
        knob (sustain);
        knob (release);
        knob (depth);
    }
    else if (t == mods::follower)
    {
        comboColumn (folSrc, "SOURCE", nullptr, {});
        knob (fAttack);
        knob (fRelease);
        knob (fGain);
        knob (depth);
    }
}

void ModStrip::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f * uiScale);
    g.setColour (Pal::panel.withAlpha (0.7f));
    g.fillRoundedRectangle (r, 8.0f * uiScale);
    g.setColour (Pal::panelEdge);
    g.drawRoundedRectangle (r, 8.0f * uiScale, 1.0f);

    g.setColour (Pal::dim);
    g.setFont (uiFont (10.5f * uiScale, true));
    for (auto& c : captions)
        g.drawText (c.text, c.r.translated ((int) (4 * uiScale), 0), Justification::centredLeft);

    g.setFont (uiFont (10.5f * uiScale, true));
    g.drawText ("MODULATOR  -  " + proc.macroNames[(size_t) macro].toUpperCase(),
                typeArea.withHeight ((int) (16 * uiScale)), Justification::centredLeft);

    if (shownType == mods::off)
    {
        g.setColour (Pal::dim);
        g.setFont (uiFont (13.0f * uiScale));
        g.drawFittedText ("No modulator: the knob works as a plain macro.\nPick LFO, ADSR or Follower to make it move on its own.",
                          controlsArea, Justification::centredLeft, 2);
    }
    else if (shownType == mods::follower)
    {
        g.setColour (Pal::faint.brighter (0.3f));
        g.setFont (uiFont (11.0f * uiScale));
        auto hint = controlsArea.removeFromBottom ((int) (14 * uiScale));
        g.drawText ("Sidechain: send audio to channels 3/4 of this track.", hint.withTrimmedLeft ((int) (160 * uiScale)), Justification::centredLeft);
    }
}

void RackLook::drawScrollbar (Graphics& g, ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool down)
{
    auto t = vertical ? Rectangle<int> (x, thumbStart, w, thumbSize) : Rectangle<int> (thumbStart, y, thumbSize, h);
    g.setColour ((down ? Pal::blue : over ? Pal::dim : Pal::faint).withAlpha (0.9f));
    g.fillRoundedRectangle (t.toFloat().reduced (2.0f), 3.0f);
}

void RackLook::drawTooltip (Graphics& g, const String& text, int width, int height)
{
    g.fillAll (Pal::panel);
    g.setColour (Pal::panelEdge);
    g.drawRect (0, 0, width, height);
    g.setColour (Pal::text);
    g.setFont (uiFont (13.0f));
    g.drawFittedText (text, Rectangle<int> (width, height).reduced (6, 2), Justification::centredLeft, 4);
}

//==============================================================================
//  Global macro cell
//==============================================================================
GlobalCell::GlobalCell (PlugMacroRackProcessor& p, int i) : proc (p), index (i)
{
    knob.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    knob.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    knob.setRotaryParameters (kStart, kEnd, true);
    knob.setMouseDragSensitivity (240);
    knob.getProperties().set ("macro", index);
    knob.setDoubleClickReturnValue (true, 0.0);
    addAndMakeVisible (knob);
    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, pmr::macroId (index), knob);
    knob.addMouseListener (this, false);

    name.setText (proc.macroNames[(size_t) index], dontSendNotification);
    name.setJustificationType (Justification::centredLeft);
    name.setEditable (false, true, false);
    name.setTooltip ("Double-click to rename");
    name.onTextChange = [this]
    {
        auto t = name.getText().trim();
        if (t.isEmpty()) t = pmr::defaultName (index);
        proc.macroNames[(size_t) index] = t;
        name.setText (t, dontSendNotification);
    };
    name.addMouseListener (this, false);
    addAndMakeVisible (name);

    assign.getProperties().set ("learn", true);
    assign.setTooltip ("Click, then click knobs on the cards (or move knobs in any plug-in window on this track). Click DONE when finished.");
    assign.onClick = [this] { if (onAssign) onAssign (index); };
    addAndMakeVisible (assign);
}

void GlobalCell::setLearning (bool l)
{
    learning = l;
    assign.setToggleState (l, dontSendNotification);
    assign.setButtonText (l ? "DONE" : "ASSIGN");
    repaint();
}

void GlobalCell::mouseDown (const MouseEvent&)
{
    if (onSelect) onSelect (index);
}

void GlobalCell::refresh()
{
    if (name.getText() != proc.macroNames[(size_t) index] && ! name.isBeingEdited())
        name.setText (proc.macroNames[(size_t) index], dontSendNotification);
    knob.repaint();
    repaint();
}

void GlobalCell::resized()
{
    auto b = getLocalBounds().reduced ((int) (8 * uiScale));
    const int k = b.getHeight();
    knob.setBounds (b.removeFromLeft (k));
    b.removeFromLeft ((int) (6 * uiScale));
    auto col = b.withSizeKeepingCentre (b.getWidth(), (int) (78 * uiScale));
    name.setBounds (col.removeFromTop ((int) (26 * uiScale)));
    col.removeFromTop ((int) (20 * uiScale));    // info line
    col.removeFromTop ((int) (4 * uiScale));
    assign.setBounds (col.removeFromTop ((int) (26 * uiScale)).withWidth (jmin (col.getWidth(), (int) (110 * uiScale))));
}

void GlobalCell::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f * uiScale);
    const auto col = Pal::macro (index);
    g.setColour (selected ? Pal::cardHover : Pal::card.withAlpha (0.6f));
    g.fillRoundedRectangle (r, 8.0f * uiScale);
    g.setColour (selected ? col.withAlpha (0.9f) : Pal::panelEdge);
    g.drawRoundedRectangle (r, 8.0f * uiScale, selected ? 1.6f * uiScale : 1.0f);

    // colour tag
    g.setColour (col);
    g.fillRoundedRectangle (Rectangle<float> (r.getX() + 6 * uiScale, r.getY() + 8 * uiScale, 3 * uiScale, r.getHeight() - 16 * uiScale), 1.5f * uiScale);

    auto info = name.getBounds().translated (0, name.getHeight()).withHeight ((int) (20 * uiScale)).toFloat();
    const int type = proc.getType (index);
    const int n = proc.countTargets (index);
    String left = type == mods::lfo ? "LFO" : type == mods::adsr ? "ADSR" : type == mods::follower ? "FOLLOWER" : "";
    g.setFont (uiFont (11.0f * uiScale, true));
    if (left.isNotEmpty())
    {
        g.setColour (Pal::gold);
        g.drawText (left + "  " + String (roundToInt (proc.macroOut[(size_t) index].load() * 100.0f)) + "%", info, Justification::centredLeft);
        info.removeFromLeft (GlyphArrangement::getStringWidth (uiFont (11.0f * uiScale, true), left + "  100%") + 10 * uiScale);
    }
    g.setColour (n == 0 ? Pal::faint.brighter (0.3f) : Pal::dim);
    g.drawText (n == 0 ? "no targets" : String (n) + (n == 1 ? " target" : " targets"), info, Justification::centredLeft);
}

//==============================================================================
//  Parameter picker
//==============================================================================
ParamPicker::ParamPicker (PlugMacroRackProcessor& p, int c, float scale) : proc (p), card (c), sc (scale)
{
    const auto& cd = proc.cards[(size_t) card];
    if (cd.fx >= 0)
    {
        const int n = proc.reaper.getNumParams (proc.currentTrack(), cd.fx);
        for (int i = 0; i < n; ++i)
            allNames.add (proc.reaper.getParamName (proc.currentTrack(), cd.fx, i));
    }

    search.setTextToShowWhenEmpty ("Search parameters...", Pal::dim);
    search.setFont (uiFont (14.0f * sc));
    search.setColour (TextEditor::backgroundColourId, Pal::panel);
    search.setColour (TextEditor::outlineColourId, Pal::panelEdge);
    search.setColour (TextEditor::focusedOutlineColourId, Pal::blue);
    search.setIndents ((int) (8 * sc), (int) (6 * sc));
    search.onTextChange = [this] { filter(); };
    addAndMakeVisible (search);

    list.setModel (this);
    list.setRowHeight ((int) (24 * sc));
    list.setColour (ListBox::backgroundColourId, Colours::transparentBlack);
    list.setColour (ListBox::outlineColourId, Colours::transparentBlack);
    addAndMakeVisible (list);

    filter();
    setSize ((int) (340 * sc), (int) (460 * sc));
}

void ParamPicker::filter()
{
    const auto q = search.getText().trim();
    filtered.clear();
    for (int i = 0; i < allNames.size(); ++i)
        if (q.isEmpty() || allNames[i].containsIgnoreCase (q) || String (i + 1) == q)
            filtered.add (i);
    list.updateContent();
    list.repaint();
}

void ParamPicker::resized()
{
    auto b = getLocalBounds().reduced ((int) (8 * sc));
    b.removeFromTop ((int) (22 * sc));
    search.setBounds (b.removeFromTop ((int) (30 * sc)));
    b.removeFromTop ((int) (6 * sc));
    b.removeFromBottom ((int) (34 * sc));
    list.setBounds (b);
}

void ParamPicker::paint (Graphics& g)
{
    const auto& cd = proc.cards[(size_t) card];
    auto b = getLocalBounds().reduced ((int) (8 * sc));
    g.setColour (Pal::text);
    g.setFont (uiFont (13.0f * sc, true));
    g.drawText (cd.name.toUpperCase() + "  -  PARAMETERS", b.removeFromTop ((int) (20 * sc)), Justification::centredLeft, true);

    auto foot = getLocalBounds().reduced ((int) (8 * sc)).removeFromBottom ((int) (32 * sc));
    g.setColour (Pal::dim);
    g.setFont (uiFont (11.0f * sc));
    String t = String (cd.params.size()) + " of " + String (pmr::maxParamsPerCard) + " on the card.  Click to add or remove.";
    if (allNames.isEmpty()) t = "This plug-in can't be found in the FX chain.";
    g.drawFittedText (t + "\nTip: TOUCH TO ADD adds knobs you move in the plug-in's own window.", foot, Justification::centredLeft, 2);
}

void ParamPicker::paintListBoxItem (int row, Graphics& g, int w, int h, bool)
{
    if (! isPositiveAndBelow (row, filtered.size())) return;
    const int p = filtered[row];
    const bool on = proc.cardHasParam (card, p);
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (1.0f);
    if (list.getRowContainingPosition (list.getMouseXYRelative().x, list.getMouseXYRelative().y) == row && list.isMouseOver (true))
    {
        g.setColour (Pal::cardHover);
        g.fillRoundedRectangle (r, 4.0f * sc);
    }
    auto box = Rectangle<float> (r.getX() + 6 * sc, r.getCentreY() - 7 * sc, 14 * sc, 14 * sc);
    g.setColour (on ? Pal::blue : Pal::faint);
    if (on) g.fillRoundedRectangle (box, 3 * sc); else g.drawRoundedRectangle (box, 3 * sc, 1.2f * sc);
    if (on)
    {
        Path tick;
        tick.startNewSubPath (box.getX() + 3 * sc, box.getCentreY());
        tick.lineTo (box.getX() + 6 * sc, box.getBottom() - 3.5f * sc);
        tick.lineTo (box.getRight() - 3 * sc, box.getY() + 3.5f * sc);
        g.setColour (Pal::badge);
        g.strokePath (tick, PathStrokeType (1.8f * sc));
    }
    g.setColour (on ? Pal::text : Pal::text.withAlpha (0.8f));
    g.setFont (uiFont (13.0f * sc, on));
    g.drawText (allNames[p], r.withTrimmedLeft (28 * sc).withTrimmedRight (40 * sc), Justification::centredLeft, true);
    g.setColour (Pal::faint.brighter (0.3f));
    g.setFont (uiFont (11.0f * sc));
    g.drawText (String (p + 1), r.withTrimmedRight (6 * sc), Justification::centredRight);
}

void ParamPicker::listBoxItemClicked (int row, const MouseEvent&)
{
    if (! isPositiveAndBelow (row, filtered.size())) return;
    const int p = filtered[row];
    if (proc.cardHasParam (card, p))
        proc.removeParam (card, p);
    else
    {
        String msg;
        proc.addParam (card, p, msg);
    }
    list.repaint();
    repaint();
    if (onChange) onChange();
}

//==============================================================================
//  Rack view (plug-in cards)
//==============================================================================
namespace geo
{
    constexpr float pad = 2, gap = 12, sb = 10, inner = 8, title = 28, cellH = 66, macrosH = 100, ghostH = 144;
    constexpr float knobR = 17, macroR = 21;
}

RackView::RackView (PlugMacroRackProcessor& p) : proc (p)
{
    nameEditor.setJustification (Justification::centred);
    nameEditor.onReturnKey = [this] { nameEditor.giveAwayKeyboardFocus(); };
    nameEditor.onEscapeKey = [this] { renaming = -1; nameEditor.setVisible (false); };
    nameEditor.onFocusLost = [this]
    {
        if (renaming >= 0)
        {
            auto t = nameEditor.getText().trim();
            proc.macroNames[(size_t) renaming] = t.isEmpty() ? pmr::defaultName (renaming) : t;
        }
        renaming = -1;
        nameEditor.setVisible (false);
        repaint();
    };
    addChildComponent (nameEditor);
}

Array<int> RackView::orderedCards() const
{
    Array<int> out;
    for (int c = 0; c < pmr::maxCards; ++c)
        if (proc.cards[(size_t) c].used) out.add (c);
    std::stable_sort (out.begin(), out.end(), [this] (int a, int b)
    {
        const int fa = proc.cards[(size_t) a].fx, fb = proc.cards[(size_t) b].fx;
        if ((fa < 0) != (fb < 0)) return fb < 0;      // missing plug-ins last
        return fa < fb;
    });
    return out;
}

int RackView::cardMaxRow (int c) const
{
    const auto& cd = proc.cards[(size_t) c];
    const int cells = cd.params.size() + (cd.params.size() < pmr::visibleParams ? 1 : 0);   // the + cell only while there's room; the title + always works
    return jmax (0, (cells + 2) / 3 - 2);
}

RackView::Layout RackView::makeLayout() const
{
    using namespace geo;
    Layout L;
    const float s = uiScale;
    const float W = (float) getWidth() - sb * s - gap * s * 0.5f;
    const float cw = (W - 2.0f * gap * s) / 3.0f;
    const auto order = orderedCards();

    float y = pad * s - scroll, rowH = 0.0f;
    int col = 0;
    auto place = [&] (float h) -> Rectangle<float>
    {
        auto r = Rectangle<float> ((float) col * (cw + gap * s), y, cw, h);
        rowH = jmax (rowH, h);
        if (++col == 3) { col = 0; y += rowH + gap * s; rowH = 0.0f; }
        return r;
    };

    for (int c : order)
    {
        auto& cd = proc.cards[(size_t) c];
        const float h = (inner + title + (cd.collapsed ? 0.0f : 2 * cellH + 4) + macrosH + inner) * s;
        CardL cl;
        cl.card = c;
        cl.r = place (h);
        auto b = cl.r.reduced (inner * s);
        cl.title = b.removeFromTop (title * s);
        cl.collapseBtn = cl.title.withWidth (22 * s);
        cl.addBtn = cl.title.withTrimmedLeft (cl.title.getWidth() - 24 * s);
        if (! cd.collapsed)
        {
            cl.params = b.removeFromTop (2 * cellH * s);
            b.removeFromTop (4 * s);
            const float cellW = cl.params.getWidth() / 3.0f;
            const int cells = cd.params.size() + (cd.params.size() < pmr::visibleParams ? 1 : 0);   // the + cell only while there's room; the title + always works
            cl.rows = (cells + 2) / 3;
            const int first = jlimit (0, cardMaxRow (c), cd.scrollRow) * 3;
            for (int i = first; i < jmin (cells, first + pmr::visibleParams); ++i)
            {
                const int slot = i - first;
                auto cell = Rectangle<float> (cl.params.getX() + (float) (slot % 3) * cellW, cl.params.getY() + (float) (slot / 3) * cellH * s, cellW, cellH * s);
                if (i >= cd.params.size()) { cl.addCell = cell; continue; }
                KnobL k;
                k.listIdx = i;
                k.param = cd.params[i];
                k.cell = cell;
                k.r = knobR * s;
                k.c = { cell.getCentreX(), cell.getY() + 4 * s + k.r * 1.3f };
                cl.knobs.push_back (k);
            }
        }
        cl.macros = b.removeFromTop (macrosH * s);
        for (int k = 0; k < pmr::macrosPerCard; ++k)
        {
            auto half = cl.macros.withWidth (cl.macros.getWidth() / pmr::macrosPerCard).translated ((float) k * cl.macros.getWidth() / pmr::macrosPerCard, 0);
            MacroL m;
            m.m = pmr::pluginMacro (c, k);
            m.r = macroR * s;
            m.c = { half.getCentreX(), half.getY() + 6 * s + m.r * 1.35f };
            m.nameR = Rectangle<float> (half.getX() + 4 * s, m.c.y + m.r * 1.35f + 2 * s, half.getWidth() - 8 * s, 15 * s);
            m.assignR = Rectangle<float> (half.getCentreX() - 33 * s, m.nameR.getBottom() + 2 * s, 66 * s, 16 * s);
            cl.macro[(size_t) k] = m;
        }
        L.cards.push_back (cl);
    }

    if (order.size() < pmr::maxCards)
        L.ghost = order.isEmpty() ? Rectangle<float> (0, pad * s - scroll, W, jmin ((float) getHeight() - 2 * pad * s, 260 * s))
                                  : place (ghostH * s);
    if (col != 0) y += rowH;
    else y -= gap * s;
    if (order.isEmpty()) y = L.ghost.getBottom();
    L.contentH = y + scroll + pad * s;

    const float H = (float) getHeight();
    if (L.contentH > H + 1.0f)
    {
        L.track = Rectangle<float> ((float) getWidth() - sb * s, 0, sb * s, H);
        const float th = jmax (30.0f * s, H * H / L.contentH);
        const float ty = (H - th) * (scroll / jmax (1.0f, L.contentH - H));
        L.thumb = Rectangle<float> (L.track.getX(), ty, sb * s, th);
    }
    return L;
}

void RackView::clampScroll (const Layout& L)
{
    scroll = jlimit (0.0f, jmax (0.0f, L.contentH - (float) getHeight()), scroll);
}

void RackView::scrollToCard (int card)
{
    auto L = makeLayout();
    for (auto& c : L.cards)
        if (c.card == card)
        {
            if (c.r.getY() < 0) scroll += c.r.getY();
            else if (c.r.getBottom() > (float) getHeight()) scroll += c.r.getBottom() - (float) getHeight();
        }
    clampScroll (makeLayout());
    repaint();
}

Point<float> RackView::ringPoint (Point<float> c, float r, double v) const
{
    return c.getPointOnCircumference (r, kStart + (float) jlimit (0.0, 1.0, v) * (kEnd - kStart));
}

RackView::Hit RackView::hitTest (const Layout& L, Point<float> p) const
{
    Hit h;
    if (! L.thumb.isEmpty() && L.thumb.contains (p)) { h.part = Part::thumb; return h; }
    if (! L.track.isEmpty() && L.track.contains (p)) { h.part = Part::track; return h; }
    const int sel = proc.selectedMacro;
    const float grab = 9.0f * uiScale;

    for (auto& c : L.cards)
    {
        if (! c.r.contains (p)) continue;
        h.card = c.card;
        const auto& cd = proc.cards[(size_t) c.card];
        if (c.collapseBtn.contains (p)) { h.part = Part::collapse; return h; }
        if (c.addBtn.contains (p) && ! cd.collapsed) { h.part = Part::add; return h; }
        if (c.title.contains (p)) { h.part = Part::title; return h; }

        for (auto& k : c.knobs)
        {
            const int s = proc.slotFor (cd.fx, k.param);
            if (s >= 0 && proc.links[(size_t) s].find (sel) >= 0)
            {
                const auto& li = proc.links[(size_t) s];
                const float dS = p.getDistanceFrom (ringPoint (k.c, k.r * 1.3f, li.start));
                const float dE = p.getDistanceFrom (ringPoint (k.c, k.r * 1.3f, proc.getEnd (s, sel)));
                if (jmin (dS, dE) <= grab)
                {
                    h.idx = k.param;
                    h.part = dE <= dS ? Part::endDot : Part::startDot;
                    return h;
                }
            }
        }
        for (auto& k : c.knobs)
            if (k.cell.contains (p)) { h.part = Part::param; h.idx = k.param; return h; }
        if (! c.addCell.isEmpty() && c.addCell.contains (p)) { h.part = Part::addCell; return h; }

        for (int i = 0; i < pmr::macrosPerCard; ++i)
        {
            const auto& m = c.macro[(size_t) i];
            h.idx = m.m;
            if (pmr::isGlobal (sel) && proc.gLinked[(size_t) sel][(size_t) (m.m - pmr::numGlobal)])
            {
                const float amt = proc.gAmount[(size_t) sel][(size_t) (m.m - pmr::numGlobal)];
                if (p.getDistanceFrom (ringPoint (m.c, m.r * 1.52f, proc.getKnob (m.m) + amt)) <= grab) { h.part = Part::macroEnd; return h; }
            }
            if (p.getDistanceFrom (m.c) <= m.r * 1.45f) { h.part = Part::macro; return h; }
            if (m.nameR.contains (p)) { h.part = Part::macroName; return h; }
            if (m.assignR.contains (p)) { h.part = Part::macroAssign; return h; }
        }
        h.idx = -1;
        return h;
    }
    if (! L.ghost.isEmpty() && L.ghost.contains (p)) { h.part = Part::ghost; return h; }
    return {};
}

//------------------------------------------------------------------------------
void RackView::paint (Graphics& g)
{
    auto L = makeLayout();
    const float s = uiScale;

    for (auto& c : L.cards)
        if (c.r.getBottom() >= 0 && c.r.getY() <= (float) getHeight())
            drawCard (g, c);

    if (! L.ghost.isEmpty())
    {
        const bool hot = hover.part == Part::ghost;
        auto r = L.ghost.reduced (1.0f);
        Path outline;
        outline.addRoundedRectangle (r, 10.0f * s);
        Path dashed;
        const float dashes[] = { 6.0f * s, 5.0f * s };
        PathStrokeType (1.4f * s).createDashedStroke (dashed, outline, dashes, 2);
        g.setColour (hot ? Pal::blue : Pal::faint.brighter (0.2f));
        g.fillPath (dashed);
        if (hot)
        {
            g.setColour (Pal::blue.withAlpha (0.06f));
            g.fillRoundedRectangle (r, 10.0f * s);
        }
        g.setColour (hot ? Pal::blue : Pal::dim);
        const bool empty = L.cards.empty();
        g.setFont (uiFont ((empty ? 18.0f : 13.0f) * s, true));
        auto tr = r.reduced (16 * s);
        if (empty)
        {
            String sub;
            switch (proc.status)
            {
                case PlugMacroRackProcessor::Status::notReaper: sub = "Controlling other plug-ins needs REAPER. The macros and modulators still work as automation."; break;
                case PlugMacroRackProcessor::Status::noTrack:   sub = "PlugMacroRack needs to be on a track's FX chain."; break;
                case PlugMacroRackProcessor::Status::notFound:  sub = "Looking for PlugMacroRack in this track's FX chain..."; break;
                default: sub = "Pick a plug-in from this track's FX chain, then choose which of its parameters show up on its card.\nOr turn on TOUCH TO ADD and move knobs in the plug-in's own window."; break;
            }
            g.drawText ("+  ADD PLUGIN FROM CHAIN", tr.removeFromTop (tr.getHeight() * 0.5f), Justification::centredBottom);
            g.setColour (Pal::dim);
            g.setFont (uiFont (13.0f * s));
            g.drawFittedText (sub, tr.withTrimmedTop (12 * s).toNearestInt(), Justification::centredTop, 3);
        }
        else
            g.drawText ("+  ADD PLUGIN FROM CHAIN", tr, Justification::centred);
    }

    if (! L.thumb.isEmpty())
    {
        g.setColour (Pal::panel.withAlpha (0.6f));
        g.fillRoundedRectangle (L.track.reduced (2.0f * s, 0), 4.0f * s);
        const bool hot = hover.part == Part::thumb || drag.part == Part::thumb;
        g.setColour (hot ? Pal::blue : Colour (0xff6d87a3));
        g.fillRoundedRectangle (L.thumb.reduced (2.0f * s, 1.0f), 4.0f * s);
    }
}

void RackView::drawCard (Graphics& g, const CardL& c)
{
    const float s = uiScale;
    const auto& cd = proc.cards[(size_t) c.card];
    const bool missing = cd.fx < 0;
    const int sel = proc.selectedMacro;
    const bool ownsSel = pmr::cardOf (sel) == c.card;

    g.setColour (Pal::panel.withAlpha (0.55f));
    g.fillRoundedRectangle (c.r, 10.0f * s);
    g.setColour (ownsSel ? Pal::macro (sel).withAlpha (0.55f) : Colour (0xff4a6178));
    g.drawRoundedRectangle (c.r.reduced (0.5f), 10.0f * s, 1.3f * s);

    // title bar
    {
        const bool hotC = hover.card == c.card && hover.part == Part::collapse;
        Path chev;
        const auto cc = c.collapseBtn.getCentre();
        const float a = 4.0f * s;
        if (cd.collapsed) chev.addTriangle (cc.x - a * 0.6f, cc.y - a, cc.x - a * 0.6f, cc.y + a, cc.x + a * 0.8f, cc.y);
        else              chev.addTriangle (cc.x - a, cc.y - a * 0.6f, cc.x + a, cc.y - a * 0.6f, cc.x, cc.y + a * 0.8f);
        g.setColour (hotC ? Pal::text : Pal::dim);
        g.fillPath (chev);

        g.setColour (missing ? Pal::red : Pal::text);
        g.setFont (uiFont (15.0f * s, true));
        auto tr = c.title.withTrimmedLeft (26 * s).withTrimmedRight (28 * s);
        g.drawText ((missing ? "MISSING: " : "") + cd.name.toUpperCase(), tr, Justification::centred, true);

        if (! cd.collapsed)
        {
            const bool hotA = hover.card == c.card && hover.part == Part::add;
            auto ab = c.addBtn.withSizeKeepingCentre (20 * s, 20 * s);
            g.setColour (hotA ? Pal::blue.withAlpha (0.25f) : Pal::panel);
            g.fillRoundedRectangle (ab, 5 * s);
            g.setColour (hotA ? Pal::blue : Pal::dim);
            g.drawRoundedRectangle (ab, 5 * s, 1.0f);
            g.fillRect (ab.withSizeKeepingCentre (9 * s, 1.6f * s));
            g.fillRect (ab.withSizeKeepingCentre (1.6f * s, 9 * s));
        }
        else
        {
            g.setColour (Pal::faint.brighter (0.3f));
            g.setFont (uiFont (11.0f * s));
            g.drawText (String (cd.params.size()), c.addBtn, Justification::centred);
        }
    }

    if (! cd.collapsed)
    {
        for (auto& k : c.knobs) drawParam (g, c, k);

        if (! c.addCell.isEmpty())
        {
            const bool hot = hover.card == c.card && hover.part == Part::addCell;
            const auto ctr = Point<float> (c.addCell.getCentreX(), c.addCell.getY() + 4 * s + geo::knobR * s * 1.3f);
            const float r = geo::knobR * s;
            Path circ;
            circ.addEllipse (ctr.x - r, ctr.y - r, r * 2, r * 2);
            Path dashed;
            const float dashes[] = { 3.0f * s, 3.0f * s };
            PathStrokeType (1.2f * s).createDashedStroke (dashed, circ, dashes, 2);
            g.setColour (hot ? Pal::blue : Pal::faint.brighter (0.2f));
            g.fillPath (dashed);
            g.fillRect (Rectangle<float> (8 * s, 1.5f * s).withCentre (ctr));
            g.fillRect (Rectangle<float> (1.5f * s, 8 * s).withCentre (ctr));
            g.setFont (uiFont (10.5f * s, true));
            g.drawText (cd.params.isEmpty() ? "ADD PARAMETERS" : "ADD", c.addCell.withTop (c.addCell.getBottom() - 16 * s), Justification::centred);
        }

        // scroll indicator for more than 6 parameters
        const int maxRow = cardMaxRow (c.card);
        if (maxRow > 0)
        {
            auto tr = Rectangle<float> (c.params.getRight() - 2 * s, c.params.getY() + 4 * s, 3 * s, c.params.getHeight() - 8 * s);
            g.setColour (Pal::faint.withAlpha (0.6f));
            g.fillRoundedRectangle (tr, 1.5f * s);
            const float th = tr.getHeight() * 2.0f / (float) c.rows;
            const float ty = tr.getY() + (tr.getHeight() - th) * (float) jlimit (0, maxRow, cd.scrollRow) / (float) maxRow;
            g.setColour (Pal::dim);
            g.fillRoundedRectangle (tr.withY (ty).withHeight (th), 1.5f * s);
        }

        // divider
        g.setColour (Pal::panelEdge.withAlpha (0.7f));
        g.drawHorizontalLine ((int) (c.macros.getY() - 2 * s), c.macros.getX() + 10 * s, c.macros.getRight() - 10 * s);
    }

    for (auto& m : c.macro) drawMacro (g, c, m);

    if (missing)
    {
        g.setColour (Pal::bgBottom.withAlpha (0.35f));
        g.fillRoundedRectangle (c.r.withTrimmedTop (c.title.getBottom() - c.r.getY()), 10.0f * s);
    }
}

void RackView::drawParam (Graphics& g, const CardL& c, const KnobL& k)
{
    const float s = uiScale;
    const auto& cd = proc.cards[(size_t) c.card];
    const int sel = proc.selectedMacro;
    const int slot = proc.slotFor (cd.fx, k.param);
    const bool missing = cd.fx < 0;
    const double live = missing ? 0.0 : proc.paramValue (cd.fx, k.param);
    const bool hot = (hover.card == c.card && hover.idx == k.param && (hover.part == Part::param || hover.part == Part::startDot || hover.part == Part::endDot))
                  || (drag.card == c.card && drag.idx == k.param && drag.part != Part::none);
    const float ringR = k.r * 1.3f;
    auto angle = [&] (double v) { return kStart + (float) jlimit (0.0, 1.0, v) * (kEnd - kStart); };
    auto arc = [&] (float rad, double a, double b, Colour col, float w)
    {
        if (std::abs (a - b) < 0.002) return;
        Path p;
        p.addCentredArc (k.c.x, k.c.y, rad, rad, 0.0f, angle (jmin (a, b)), angle (jmax (a, b)), true);
        g.setColour (col);
        g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded));
    };

    arc (ringR, 0.0, 1.0, Pal::faint.withAlpha (0.7f), 3.0f * s);

    bool selHere = false;
    if (slot >= 0)
    {
        const auto& li = proc.links[(size_t) slot];
        int stack = 0;
        for (auto& a : li.as)
        {
            if (a.macro < 0 || a.macro == sel) continue;
            arc (ringR + (5.0f + 3.5f * (float) stack++) * s, li.start, li.start + a.span, Pal::macro (a.macro).withAlpha (0.8f), 2.0f * s);
        }
        selHere = li.find (sel) >= 0;
        if (selHere) arc (ringR, li.start, proc.getEnd (slot, sel), Pal::macro (sel), 4.0f * s);
    }
    else if (! missing)
        arc (ringR, 0.0, live, Pal::blue.withAlpha (0.55f), 3.0f * s);

    // body
    const float r = k.r;
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillEllipse (k.c.x - r, k.c.y - r + 1.5f * s, r * 2, r * 2);
    g.setGradientFill (ColourGradient (Pal::knobTop, k.c.x, k.c.y - r, Pal::knobBottom, k.c.x, k.c.y + r, false));
    g.fillEllipse (k.c.x - r, k.c.y - r, r * 2, r * 2);
    g.setColour (Colours::white.withAlpha (hot ? 0.3f : 0.12f));
    g.drawEllipse (k.c.x - r + 0.5f, k.c.y - r + 0.5f, r * 2 - 1, r * 2 - 1, 1.0f);

    if (! missing)
    {
        const float a = angle (live);
        g.setColour (slot >= 0 ? Pal::live : Colours::white);
        g.drawLine ({ k.c.getPointOnCircumference (r * 0.25f, a), k.c.getPointOnCircumference (r * 0.92f, a) }, 2.2f * s);
        if (slot >= 0)
        {
            const auto o = ringPoint (k.c, ringR, live);
            const float d = 4.0f * s;
            g.fillEllipse (o.x - d * 0.5f, o.y - d * 0.5f, d, d);
        }
    }

    // range dots for the selected macro
    if (selHere)
    {
        const auto& li = proc.links[(size_t) slot];
        auto dot = [&] (double v, bool isEnd)
        {
            const auto p = ringPoint (k.c, ringR, v);
            const bool hov = hover.card == c.card && hover.idx == k.param && hover.part == (isEnd ? Part::endDot : Part::startDot);
            const float rad = (isEnd ? 4.6f : 4.0f) * s + (hov ? 1.2f * s : 0.0f);
            g.setColour (isEnd ? Pal::gold : Colours::white);
            g.fillEllipse (p.x - rad, p.y - rad, rad * 2, rad * 2);
            if (isEnd)
            {
                g.setColour (Pal::badge);
                const float ir = 1.6f * s;
                g.fillEllipse (p.x - ir, p.y - ir, ir * 2, ir * 2);
            }
        };
        dot (li.start, false);
        dot (proc.getEnd (slot, sel), true);
    }

    // assign mode
    if (learnMacro >= 0 && ! missing)
    {
        const bool allowed = pmr::isGlobal (learnMacro) || pmr::cardOf (learnMacro) == c.card;
        const bool on = slot >= 0 && proc.links[(size_t) slot].find (learnMacro) >= 0;
        if (allowed)
        {
            const float pulse = 0.55f + 0.45f * std::sin ((float) Time::getMillisecondCounter() * 0.006f);
            const auto col = Pal::macro (learnMacro);
            const float rr = ringR + 7.0f * s;
            if (on)
            {
                g.setColour (col);
                g.drawEllipse (k.c.x - rr, k.c.y - rr, rr * 2, rr * 2, 2.0f * s);
            }
            else
            {
                Path circ;
                circ.addEllipse (k.c.x - rr, k.c.y - rr, rr * 2, rr * 2);
                Path dashed;
                const float dashes[] = { 3.0f * s, 3.0f * s };
                PathStrokeType (1.4f * s).createDashedStroke (dashed, circ, dashes, 2);
                g.setColour (col.withAlpha (pulse));
                g.fillPath (dashed);
            }
        }
        else
        {
            g.setColour (Pal::bgBottom.withAlpha (0.5f));
            g.fillEllipse (k.c.x - ringR, k.c.y - ringR, ringR * 2, ringR * 2);
        }
    }

    // label
    auto lab = k.cell.withTop (k.cell.getBottom() - 16 * s).reduced (2 * s, 0);
    g.setFont (uiFont (10.5f * s, true));
    if (hot && ! missing)
    {
        g.setColour (Pal::blue);
        g.drawText (proc.formatValue (cd.fx, k.param, live), lab, Justification::centred, true);
    }
    else
    {
        g.setColour (slot >= 0 ? Pal::text.withAlpha (0.85f) : Pal::dim);
        g.drawText (cd.paramNames[k.listIdx].toUpperCase(), lab, Justification::centred, true);
    }
}

void RackView::drawMacro (Graphics& g, const CardL& c, const MacroL& m)
{
    const float s = uiScale;
    const int sel = proc.selectedMacro;
    const bool isSel = sel == m.m;
    const auto col = Pal::macro (m.m);
    const float knobV = proc.getKnob (m.m);
    const float out = proc.macroOut[(size_t) m.m].load();
    const float r = m.r;
    const int j = m.m - pmr::numGlobal;
    auto angle = [&] (double v) { return kStart + (float) jlimit (0.0, 1.0, v) * (kEnd - kStart); };
    auto arc = [&] (float rad, double a, double b, Colour cl, float w)
    {
        if (std::abs (a - b) < 0.002) return;
        Path p;
        p.addCentredArc (m.c.x, m.c.y, rad, rad, 0.0f, angle (jmin (a, b)), angle (jmax (a, b)), true);
        g.setColour (cl);
        g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded));
    };

    if (isSel)
    {
        auto hl = Rectangle<float> (m.c.x - r * 1.9f, m.c.y - r * 1.55f, r * 3.8f, m.assignR.getBottom() - (m.c.y - r * 1.55f) + 3 * s);
        g.setColour (Pal::cardHover);
        g.fillRoundedRectangle (hl, 8 * s);
        g.setColour (col.withAlpha (0.8f));
        g.drawRoundedRectangle (hl, 8 * s, 1.3f * s);
    }

    arc (r * 1.18f, 0.0, 1.0, Pal::faint.withAlpha (0.7f), 3.5f * s);
    arc (r * 1.18f, 0.0, knobV, col.withAlpha (0.9f), 3.5f * s);

    const bool modOn = proc.getType (m.m) != mods::off;
    if (modOn) arc (r * 1.34f, knobV, knobV + proc.getDepth (m.m), Pal::gold.withAlpha (0.85f), 2.5f * s);

    bool anyGlobal = false;
    int stack = 0;
    for (int g2 = 0; g2 < pmr::numGlobal; ++g2)
    {
        if (! proc.gLinked[(size_t) g2][(size_t) j]) continue;
        anyGlobal = true;
        const float amt = proc.gAmount[(size_t) g2][(size_t) j];
        if (g2 == sel)
        {
            arc (r * 1.52f, knobV, knobV + amt, Pal::macro (g2), 3.5f * s);
            const auto p = ringPoint (m.c, r * 1.52f, knobV + amt);
            const float rad = 4.6f * s;
            g.setColour (Pal::gold);
            g.fillEllipse (p.x - rad, p.y - rad, rad * 2, rad * 2);
            g.setColour (Pal::badge);
            g.fillEllipse (p.x - 1.6f * s, p.y - 1.6f * s, 3.2f * s, 3.2f * s);
        }
        else
            arc (r * 1.52f + 3.5f * s * (float) stack++, knobV, knobV + amt, Pal::macro (g2).withAlpha (0.75f), 2.0f * s);
    }
    if (modOn || anyGlobal)
    {
        const auto p = ringPoint (m.c, r * 1.34f, out);
        const float d = 5.5f * s;
        g.setColour (Pal::live);
        g.fillEllipse (p.x - d * 0.5f, p.y - d * 0.5f, d, d);
    }

    // body
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillEllipse (m.c.x - r, m.c.y - r + 2.0f * s, r * 2, r * 2);
    g.setGradientFill (ColourGradient (Pal::knobTop, m.c.x, m.c.y - r, Pal::knobBottom, m.c.x, m.c.y + r, false));
    g.fillEllipse (m.c.x - r, m.c.y - r, r * 2, r * 2);
    const float ri = r * 0.80f;
    g.setColour (Colour (0xff131c26));
    g.fillEllipse (m.c.x - ri, m.c.y - ri, ri * 2, ri * 2);
    g.setColour (Pal::text);
    g.setFont (uiFont (r * 0.42f, true));
    g.drawText (String (roundToInt ((modOn || anyGlobal ? out : knobV) * 100.0f)) + "%", Rectangle<float> (m.c.x - ri, m.c.y - r * 0.25f, ri * 2, r * 0.5f), Justification::centred);
    const float a = angle (knobV);
    g.setColour (Colours::white);
    g.drawLine ({ m.c.getPointOnCircumference (r * 0.84f, a), m.c.getPointOnCircumference (r * 0.98f, a) }, 2.5f * s);

    // global assign mode
    if (pmr::isGlobal (learnMacro))
    {
        const auto gc = Pal::macro (learnMacro);
        const float rr = r * 1.7f;
        if (proc.gLinked[(size_t) learnMacro][(size_t) j])
        {
            g.setColour (gc);
            g.drawEllipse (m.c.x - rr, m.c.y - rr, rr * 2, rr * 2, 2.0f * s);
        }
        else
        {
            const float pulse = 0.55f + 0.45f * std::sin ((float) Time::getMillisecondCounter() * 0.006f);
            Path circ;
            circ.addEllipse (m.c.x - rr, m.c.y - rr, rr * 2, rr * 2);
            Path dashed;
            const float dashes[] = { 3.0f * s, 3.0f * s };
            PathStrokeType (1.4f * s).createDashedStroke (dashed, circ, dashes, 2);
            g.setColour (gc.withAlpha (pulse));
            g.fillPath (dashed);
        }
    }

    // name + assign pill
    if (renaming != m.m)
    {
        g.setColour (isSel ? col : Pal::text.withAlpha (0.85f));
        g.setFont (uiFont (12.0f * s, true));
        g.drawText (proc.macroNames[(size_t) m.m].toUpperCase(), m.nameR, Justification::centred, true);
    }
    const bool learning = learnMacro == m.m;
    const bool hotA = hover.card == c.card && hover.idx == m.m && hover.part == Part::macroAssign;
    auto ar = m.assignR;
    if (learning)
    {
        g.setColour (Pal::gold);
        g.fillRoundedRectangle (ar, ar.getHeight() * 0.5f);
    }
    else
    {
        g.setColour (hotA ? Colour (0xff1a2633) : Pal::panel);
        g.fillRoundedRectangle (ar, ar.getHeight() * 0.5f);
        g.setColour (hotA ? col : Pal::panelEdge);
        g.drawRoundedRectangle (ar, ar.getHeight() * 0.5f, 1.0f);
    }
    g.setColour (learning ? Pal::badge : (hotA ? Pal::text : Pal::dim));
    g.setFont (uiFont (10.0f * s, true));
    g.drawText (learning ? "DONE" : "ASSIGN", ar, Justification::centred);
}

//------------------------------------------------------------------------------
void RackView::mouseMove (const MouseEvent& e)
{
    const auto h = hitTest (makeLayout(), e.position);
    if (h.part != hover.part || h.card != hover.card || h.idx != hover.idx)
    {
        hover = h;
        setMouseCursor (h.part == Part::startDot || h.part == Part::endDot || h.part == Part::macroEnd ? MouseCursor::DraggingHandCursor
                        : h.part == Part::param || h.part == Part::macro ? MouseCursor::UpDownResizeCursor
                        : h.part == Part::none || h.part == Part::title ? MouseCursor::NormalCursor
                        : MouseCursor::PointingHandCursor);
        String tip;
        switch (h.part)
        {
            case Part::param:      tip = "Drag: change the value (moves every range with it). Right-click: assign, invert, curve, remove."; break;
            case Part::startDot:   tip = "Start of the range (macro at 0%). Double-click to type values."; break;
            case Part::endDot:     tip = "End of the range (macro at 100%). Double-click to type values."; break;
            case Part::macro:      tip = "Plug-in macro: only controls this plug-in. Click to select, drag to turn. Right-click for more."; break;
            case Part::macroEnd:   tip = "How far the selected global macro pushes this macro."; break;
            case Part::macroName:  tip = "Double-click to rename"; break;
            case Part::add: case Part::addCell: tip = "Choose which parameters show up on this card"; break;
            case Part::title:      tip = "Double-click: open the plug-in's window. Right-click for more."; break;
            default: break;
        }
        setTooltip (tip);
        repaint();
    }
}

void RackView::mouseExit (const MouseEvent&)
{
    hover = {};
    repaint();
}

void RackView::clickParam (int card, int param)
{
    const auto& cd = proc.cards[(size_t) card];
    if (cd.fx < 0) return;
    if (pmr::isPluginMacro (learnMacro) && pmr::cardOf (learnMacro) != card)
    {
        if (onToast) onToast (proc.macroNames[(size_t) learnMacro] + " only controls " + proc.cards[(size_t) pmr::cardOf (learnMacro)].name + ". Use a global macro for this one.", true);
        return;
    }
    const int s = proc.slotFor (cd.fx, param);
    if (s >= 0 && proc.links[(size_t) s].find (learnMacro) >= 0)
    {
        proc.unassign (s, learnMacro);
        if (onToast) onToast ("Removed from " + proc.macroNames[(size_t) learnMacro], false);
        return;
    }
    String msg;
    if (proc.assign (learnMacro, cd.fx, param, msg)) { if (onToast) onToast ("Assigned to " + proc.macroNames[(size_t) learnMacro] + ":  " + msg, false); }
    else if (msg.isNotEmpty() && onToast) onToast (msg, true);
}

void RackView::clickMacro (int m)
{
    proc.toggleMacroLink (learnMacro, m);
    const bool on = proc.gLinked[(size_t) learnMacro][(size_t) (m - pmr::numGlobal)];
    if (onToast) onToast ((on ? "Linked " : "Unlinked ") + proc.macroNames[(size_t) m] + " of " + proc.cards[(size_t) pmr::cardOf (m)].name
                          + (on ? " to " : " from ") + proc.macroNames[(size_t) learnMacro], false);
}

void RackView::mouseDown (const MouseEvent& e)
{
    auto L = makeLayout();
    const auto h = hitTest (L, e.position);
    drag = {};
    dragChanged = false;
    dragStarted = false;
    lastY = e.position.y;
    if (h.part == Part::none) return;

    if (e.mods.isPopupMenu())
    {
        if (h.part == Part::param || h.part == Part::startDot || h.part == Part::endDot) paramMenu (h.card, h.idx);
        else if (h.part == Part::macro || h.part == Part::macroName || h.part == Part::macroEnd || h.part == Part::macroAssign) macroMenu (h.card, h.idx);
        else if (h.card >= 0) cardMenu (h.card);
        return;
    }

    switch (h.part)
    {
        case Part::thumb:
            drag = h;
            thumbGrabY = e.position.y;
            thumbGrabScroll = scroll;
            return;
        case Part::track:
            scroll += (e.position.y < L.thumb.getY() ? -1.0f : 1.0f) * (float) getHeight() * 0.8f;
            clampScroll (L);
            repaint();
            return;
        case Part::collapse:
            proc.cards[(size_t) h.card].collapsed = ! proc.cards[(size_t) h.card].collapsed;
            clampScroll (makeLayout());
            repaint();
            return;
        case Part::add:
        case Part::addCell:
            openPicker (h.card);
            return;
        case Part::ghost:
            if (onAddPlugin) onAddPlugin();
            return;
        case Part::param:
        {
            if (learnMacro >= 0) { clickParam (h.card, h.idx); repaint(); return; }
            const auto& cd = proc.cards[(size_t) h.card];
            if (cd.fx < 0) return;
            const int s = proc.slotFor (cd.fx, h.idx);
            dragValue = s >= 0 ? proc.links[(size_t) s].start : proc.paramValue (cd.fx, h.idx);
            drag = h;
            return;
        }
        case Part::startDot:
        case Part::endDot:
            drag = h;
            return;
        case Part::macro:
            if (pmr::isGlobal (learnMacro)) { clickMacro (h.idx); repaint(); return; }
            if (onSelectMacro) onSelectMacro (h.idx);
            dragValue = proc.getKnob (h.idx);
            drag = h;
            return;
        case Part::macroEnd:
            drag = h;
            return;
        case Part::macroName:
            if (onSelectMacro) onSelectMacro (h.idx);
            return;
        case Part::macroAssign:
            if (onToggleLearn) onToggleLearn (h.idx);
            repaint();
            return;
        default:
            return;
    }
}

void RackView::mouseDrag (const MouseEvent& e)
{
    if (drag.part == Part::none) return;
    const bool fine = e.mods.isShiftDown();
    const float dy = lastY - e.position.y;
    lastY = e.position.y;
    const int sel = proc.selectedMacro;

    auto L = makeLayout();
    if (drag.part == Part::thumb)
    {
        if (L.thumb.isEmpty()) return;
        const float H = (float) getHeight();
        scroll = thumbGrabScroll + (e.position.y - thumbGrabY) * (L.contentH - H) / jmax (1.0f, H - L.thumb.getHeight());
        clampScroll (L);
        repaint();
        return;
    }

    // find the knob centre for angle-based dragging
    Point<float> centre;
    for (auto& c : L.cards)
        if (c.card == drag.card)
        {
            for (auto& k : c.knobs) if (k.param == drag.idx) centre = k.c;
            for (auto& m : c.macro) if (m.m == drag.idx) centre = m.c;
        }
    auto angleValue = [&] (Point<float> p)
    {
        const auto rel = p - centre;
        const float a = std::atan2 (rel.x, -rel.y);
        return (double) jlimit (0.0f, 1.0f, (a + 0.8f * MathConstants<float>::pi) / (1.6f * MathConstants<float>::pi));
    };

    const auto& cd = proc.cards[(size_t) drag.card];
    if (drag.part == Part::param)
    {
        dragValue = jlimit (0.0, 1.0, dragValue + dy * (fine ? 0.001 : 0.005));
        proc.setParamValue (cd.fx, drag.idx, dragValue);
        dragChanged = true;
    }
    else if (drag.part == Part::startDot || drag.part == Part::endDot)
    {
        const int s = proc.slotFor (cd.fx, drag.idx);
        if (s < 0 || proc.links[(size_t) s].find (sel) < 0) return;
        const double v = angleValue (e.position);
        if (drag.part == Part::endDot) proc.setEnd (s, sel, v, false);
        else proc.setRange (s, sel, v, proc.getEnd (s, sel), false);     // this macro's end stays put
        dragChanged = true;
    }
    else if (drag.part == Part::macro)
    {
        dragValue = jlimit (0.0, 1.0, dragValue + dy * (fine ? 0.001 : 0.005));
        proc.setKnob (drag.idx, (float) dragValue, ! dragStarted, false);
        dragStarted = true;
        dragChanged = true;
    }
    else if (drag.part == Part::macroEnd && pmr::isGlobal (sel))
    {
        proc.setMacroAmount (sel, drag.idx, (float) (angleValue (e.position) - proc.getKnob (drag.idx)));
        dragChanged = true;
    }
    repaint();
}

void RackView::mouseUp (const MouseEvent&)
{
    if (drag.part == Part::macro && dragStarted)
        proc.setKnob (drag.idx, (float) dragValue, false, true);
    else if (dragChanged && (drag.part == Part::param || drag.part == Part::startDot || drag.part == Part::endDot))
        proc.undo (drag.part == Part::param ? "change value" : "adjust range");
    drag = {};
    repaint();
}

void RackView::mouseDoubleClick (const MouseEvent& e)
{
    const auto h = hitTest (makeLayout(), e.position);
    if (h.part == Part::title && h.card >= 0)
        proc.reaper.showFX (proc.currentTrack(), proc.cards[(size_t) h.card].fx);
    else if (h.part == Part::macroName)
    {
        auto L = makeLayout();
        for (auto& c : L.cards)
            for (auto& m : c.macro)
                if (m.m == h.idx) rename (m.m, m.nameR);
    }
    else if (h.part == Part::macro && learnMacro < 0)
        proc.setKnob (h.idx, 0.0f, true, true);
    else if ((h.part == Part::param || h.part == Part::startDot || h.part == Part::endDot) && learnMacro < 0)
    {
        const int s = proc.slotFor (proc.cards[(size_t) h.card].fx, h.idx);
        if (s >= 0 && proc.links[(size_t) s].find (proc.selectedMacro) >= 0)
            typeRange (s, proc.selectedMacro);
    }
}

void RackView::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    auto L = makeLayout();
    for (auto& c : L.cards)
        if (! c.params.isEmpty() && c.params.contains (e.position) && cardMaxRow (c.card) > 0)
        {
            auto& cd = proc.cards[(size_t) c.card];
            cd.scrollRow = jlimit (0, cardMaxRow (c.card), cd.scrollRow + (w.deltaY > 0 ? -1 : 1));
            repaint();
            return;
        }
    scroll -= w.deltaY * 200.0f * uiScale;
    clampScroll (L);
    repaint();
}

//------------------------------------------------------------------------------
void RackView::paramMenu (int card, int param)
{
    const auto& cd = proc.cards[(size_t) card];
    if (cd.fx < 0) { cardMenu (card); return; }
    const int s = proc.slotFor (cd.fx, param);
    const int sel = proc.selectedMacro;
    const bool selHere = s >= 0 && proc.links[(size_t) s].find (sel) >= 0;

    auto on = [&] (int m) { return s >= 0 && proc.links[(size_t) s].find (m) >= 0; };
    PopupMenu menu, assignM, curveM;
    menu.addSectionHeader (cd.paramNames[cd.params.indexOf (param)] + "  -  " + cd.name);
    for (int g = 0; g < pmr::numGlobal; ++g)
        assignM.addItem (100 + g, proc.macroNames[(size_t) g], true, on (g));
    assignM.addSeparator();
    for (int k = 0; k < pmr::macrosPerCard; ++k)
    {
        const int m = pmr::pluginMacro (card, k);
        assignM.addItem (110 + k, proc.macroNames[(size_t) m] + "  (this plug-in)", true, on (m));
    }
    menu.addSubMenu ("Assign to", assignM);
    if (selHere)
    {
        const auto& sl = proc.links[(size_t) s];
        const float cur = sl.as[(size_t) sl.find (sel)].curve;
        menu.addSeparator();
        menu.addSectionHeader ("Range on " + proc.macroNames[(size_t) sel]);
        menu.addItem (1, "Invert (swap start and end)");
        menu.addItem (2, "Type exact values...");
        const float curves[] = { 0.0f, 0.5f, 1.0f, -0.5f, -1.0f };
        const char* names[] = { "Linear", "Moves more at the start", "Moves a lot more at the start", "Moves more at the end", "Moves a lot more at the end" };
        for (int i = 0; i < 5; ++i) curveM.addItem (200 + i, names[i], true, std::abs (cur - curves[i]) < 0.01f);
        menu.addSubMenu ("Curve", curveM);
        menu.addItem (3, "Remove from " + proc.macroNames[(size_t) sel]);
    }
    menu.addSeparator();
    menu.addItem (4, "Open plug-in window");
    menu.addItem (5, "Remove from card");

    SafePointer<RackView> safe (this);
    menu.showMenuAsync (PopupMenu::Options().withMousePosition(), [safe, card, param, s, sel] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& p = safe->proc;
        const int fx = p.cards[(size_t) card].fx;
        if (r >= 100 && r < 120)
        {
            const int m = r < 110 ? r - 100 : pmr::pluginMacro (card, r - 110);
            const int slot = p.slotFor (fx, param);
            if (slot >= 0 && p.links[(size_t) slot].find (m) >= 0) p.unassign (slot, m);
            else
            {
                String msg;
                if (p.assign (m, fx, param, msg)) { if (safe->onToast) safe->onToast ("Assigned to " + p.macroNames[(size_t) m] + ":  " + msg, false); }
                else if (msg.isNotEmpty() && safe->onToast) safe->onToast (msg, true);
            }
        }
        else if (r >= 200 && r < 205)
        {
            const float curves[] = { 0.0f, 0.5f, 1.0f, -0.5f, -1.0f };
            p.setCurve (s, sel, curves[r - 200]);
        }
        else if (r == 1) p.invert (s, sel);
        else if (r == 2) safe->typeRange (s, sel);
        else if (r == 3) p.unassign (s, sel);
        else if (r == 4) p.reaper.showFX (p.currentTrack(), fx);
        else if (r == 5) p.removeParam (card, param);
        safe->repaint();
    });
}

void RackView::macroMenu (int card, int m)
{
    PopupMenu menu;
    menu.addSectionHeader (proc.macroNames[(size_t) m] + "  -  " + proc.cards[(size_t) card].name);
    menu.addItem (1, "Rename...");
    menu.addItem (2, learnMacro == m ? "Stop assigning" : "Assign parameters...");
    menu.addItem (3, "Reset knob to 0%");
    const int j = m - pmr::numGlobal;
    bool anyG = false;
    for (int g = 0; g < pmr::numGlobal; ++g)
        if (proc.gLinked[(size_t) g][(size_t) j])
        {
            if (! anyG) { menu.addSeparator(); anyG = true; }
            menu.addItem (10 + g, "Amount from " + proc.macroNames[(size_t) g] + " ("
                                  + String (roundToInt (proc.gAmount[(size_t) g][(size_t) j] * 100.0f)) + "%)...");
            menu.addItem (20 + g, "Unlink from " + proc.macroNames[(size_t) g]);
        }
    menu.addSeparator();
    menu.addItem (4, "Remove all of this macro's ranges", proc.countTargets (m) > 0);

    SafePointer<RackView> safe (this);
    menu.showMenuAsync (PopupMenu::Options().withMousePosition(), [safe, m] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& p = safe->proc;
        if (r == 1)
        {
            auto L = safe->makeLayout();
            for (auto& c : L.cards) for (auto& mm : c.macro) if (mm.m == m) safe->rename (m, mm.nameR);
        }
        else if (r == 2) { if (safe->onToggleLearn) safe->onToggleLearn (m); }
        else if (r == 3) p.setKnob (m, 0.0f, true, true);
        else if (r == 4) { for (int s = 0; s < pmr::numSlots; ++s) if (p.links[(size_t) s].valid) p.unassign (s, m); }
        else if (r >= 10 && r < 14) safe->typeAmount (r - 10, m);
        else if (r >= 20 && r < 24) p.toggleMacroLink (r - 20, m);
        safe->repaint();
    });
}

void RackView::cardMenu (int card)
{
    const auto& cd = proc.cards[(size_t) card];
    PopupMenu menu;
    menu.addSectionHeader (cd.name);
    menu.addItem (1, cd.collapsed ? "Expand" : "Collapse");
    menu.addItem (2, "Choose parameters...", cd.fx >= 0);
    menu.addItem (3, "Open plug-in window", cd.fx >= 0);
    menu.addSeparator();
    menu.addItem (4, "Remove card (and its links)");
    SafePointer<RackView> safe (this);
    menu.showMenuAsync (PopupMenu::Options().withMousePosition(), [safe, card] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& p = safe->proc;
        if (r == 1) p.cards[(size_t) card].collapsed = ! p.cards[(size_t) card].collapsed;
        else if (r == 2) safe->openPicker (card);
        else if (r == 3) p.reaper.showFX (p.currentTrack(), p.cards[(size_t) card].fx);
        else if (r == 4)
        {
            p.removeCard (card);
            if (safe->onSelectMacro) safe->onSelectMacro (p.selectedMacro);
        }
        safe->clampScroll (safe->makeLayout());
        safe->repaint();
    });
}

void RackView::openPicker (int card)
{
    if (proc.cards[(size_t) card].fx < 0)
    {
        if (onToast) onToast ("This plug-in isn't in the FX chain anymore.", true);
        return;
    }
    auto L = makeLayout();
    Rectangle<float> area;
    for (auto& c : L.cards) if (c.card == card) area = c.addBtn;
    auto* top = findParentComponentOfClass<AudioProcessorEditor>();
    if (top == nullptr) return;
    auto content = std::make_unique<ParamPicker> (proc, card, uiScale);
    SafePointer<RackView> safe (this);
    content->onChange = [safe] { if (safe != nullptr) safe->repaint(); };
    auto& box = CallOutBox::launchAsynchronously (std::move (content), top->getLocalArea (this, area.toNearestInt()), top);
    box.setArrowSize (10.0f * uiScale);
    picker = &box;
}

void RackView::typeRange (int s, int macro)
{
    auto& li = proc.links[(size_t) s];
    const String pname = proc.reaper.getParamName (proc.currentTrack(), li.fx, li.param);
    auto* w = new AlertWindow ("Range: " + pname + " on " + proc.macroNames[(size_t) macro],
                               "Values from 0 to 100 (% of the parameter's range).\nNow: " + proc.formatValue (li.fx, li.param, li.start)
                                   + "  to  " + proc.formatValue (li.fx, li.param, proc.getEnd (s, macro)),
                               MessageBoxIconType::NoIcon);
    w->addTextEditor ("start", String (li.start * 100.0, 1), "Start (macro at 0%)");
    w->addTextEditor ("end", String (proc.getEnd (s, macro) * 100.0, 1), "End (macro at 100%)");
    w->addButton ("OK", 1, KeyPress (KeyPress::returnKey));
    w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    SafePointer<RackView> safe (this);
    w->enterModalState (true, ModalCallbackFunction::create ([safe, w, s, macro] (int r)
    {
        if (safe != nullptr && r == 1)
        {
            safe->proc.setRange (s, macro, w->getTextEditorContents ("start").getDoubleValue() / 100.0,
                                 w->getTextEditorContents ("end").getDoubleValue() / 100.0, true);
            safe->repaint();
        }
    }), true);
}

void RackView::typeAmount (int g, int pm)
{
    const int j = pm - pmr::numGlobal;
    auto* w = new AlertWindow ("Amount: " + proc.macroNames[(size_t) g] + "  >  " + proc.macroNames[(size_t) pm],
                               "How far " + proc.macroNames[(size_t) g] + " at 100% pushes this macro (-100 to 100).",
                               MessageBoxIconType::NoIcon);
    w->addTextEditor ("amt", String (proc.gAmount[(size_t) g][(size_t) j] * 100.0f, 1), "Amount %");
    w->addButton ("OK", 1, KeyPress (KeyPress::returnKey));
    w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    SafePointer<RackView> safe (this);
    w->enterModalState (true, ModalCallbackFunction::create ([safe, w, g, pm] (int r)
    {
        if (safe != nullptr && r == 1)
        {
            safe->proc.setMacroAmount (g, pm, (float) w->getTextEditorContents ("amt").getDoubleValue() / 100.0f);
            safe->repaint();
        }
    }), true);
}

void RackView::rename (int m, Rectangle<float> where)
{
    renaming = m;
    nameEditor.setFont (uiFont (12.0f * uiScale, true));
    nameEditor.setBounds (where.expanded (4 * uiScale, 3 * uiScale).toNearestInt());
    nameEditor.setText (proc.macroNames[(size_t) m], false);
    nameEditor.setVisible (true);
    nameEditor.grabKeyboardFocus();
    nameEditor.selectAll();
}

//==============================================================================
//  Editor
//==============================================================================
PlugMacroRackEditor::PlugMacroRackEditor (PlugMacroRackProcessor& p)
    : AudioProcessorEditor (p), proc (p), rack (p), strip (p)
{
    look.proc = &proc;
    setLookAndFeel (&look);

    for (int m = 0; m < pmr::numGlobal; ++m)
    {
        auto* c = cells.add (new GlobalCell (proc, m));
        c->onSelect = [this] (int i) { select (i); };
        c->onAssign = [this] (int i) { toggleLearn (i); };
        addAndMakeVisible (c);
    }

    rack.onSelectMacro = [this] (int m) { select (m); };
    rack.onToggleLearn = [this] (int m) { toggleLearn (m); };
    rack.onAddPlugin = [this] { addPluginMenu(); };
    rack.onToast = [this] (const String& t, bool w) { toast (t, w); };
    addAndMakeVisible (rack);
    addAndMakeVisible (strip);

    addButton.onClick = [this] { addPluginMenu(); };
    addButton.setTooltip ("Add a plug-in from this track's FX chain as a card");
    touchButton.setClickingTogglesState (true);
    touchButton.setToggleState (proc.touchToAdd, dontSendNotification);
    touchButton.onClick = [this]
    {
        proc.touchToAdd = touchButton.getToggleState();
        lastTouchValid = proc.reaper.getLastTouched (lastTouch);
        if (proc.touchToAdd) toast ("Move knobs in any plug-in window on this track: they get added to its card.");
    };
    touchButton.setTooltip ("When on, any knob you move in a plug-in's own window (on this track) is added to that plug-in's card");
    loadButton.onClick = [this] { loadPreset(); };
    saveButton.onClick = [this] { savePreset(); };
    loadButton.setTooltip ("Load a preset (modulators, names and knob positions)");
    saveButton.setTooltip ("Save modulators, names and knob positions as a preset file");
    for (auto* b : { &addButton, &touchButton, &loadButton, &saveButton })
        addAndMakeVisible (b);

    setWantsKeyboardFocus (true);

    // read the remembered size first: setResizeLimits() triggers resized(), which stores the size
    const int savedW = jlimit (900, 2600, proc.editorWidth), savedH = jlimit (720, 1800, proc.editorHeight);
    setResizable (true, true);
    setResizeLimits (900, 720, 2600, 1800);
    setSize (savedW, savedH);

    proc.refresh (true);
    select (proc.selectedMacro);
    lastTouchValid = proc.reaper.getLastTouched (lastTouch);
    startTimerHz (30);
}

PlugMacroRackEditor::~PlugMacroRackEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void PlugMacroRackEditor::select (int m)
{
    m = jlimit (0, pmr::numMacros - 1, m);
    if (pmr::isPluginMacro (m) && ! proc.cards[(size_t) pmr::cardOf (m)].used) m = 0;
    proc.selectedMacro = m;
    for (int i = 0; i < cells.size(); ++i)
        cells[i]->setSelected (i == m);
    strip.setMacro (m);
    repaint();
}

void PlugMacroRackEditor::toggleLearn (int m)
{
    if (learnMacro == m)
    {
        learnMacro = -1;
        rack.learnMacro = -1;
        if (pmr::isGlobal (m)) cells[m]->setLearning (false);
        rack.repaint();
        return;
    }
    if (! proc.reaper.isAvailable())
    {
        toast ("Assigning needs REAPER.", true);
        if (pmr::isGlobal (m)) cells[m]->setLearning (false);
        return;
    }
    if (pmr::isGlobal (learnMacro)) cells[learnMacro]->setLearning (false);
    learnMacro = m;
    rack.learnMacro = m;
    if (pmr::isGlobal (m)) cells[m]->setLearning (true);
    select (m);
    lastTouchValid = proc.reaper.getLastTouched (lastTouch);
    if (pmr::isGlobal (m))
        toast ("Click knobs on the cards (plug-in macros too), or move knobs in any plug-in window on this track. Click DONE when finished.");
    else
        toast ("Click knobs on the " + proc.cards[(size_t) pmr::cardOf (m)].name + " card, or move its knobs in its own window. Click DONE when finished.");
    rack.repaint();
}

void PlugMacroRackEditor::addPluginMenu()
{
    proc.refresh (true);
    if (! proc.reaper.isAvailable()) { toast ("Adding plug-ins needs REAPER.", true); return; }
    auto* track = proc.currentTrack();
    const int n = proc.reaper.getFXCount (track);
    PopupMenu menu;
    menu.addSectionHeader ("PLUG-INS IN THIS TRACK'S FX CHAIN");
    int count = 0;
    for (int fx = 0; fx < n; ++fx)
    {
        if (fx == proc.ourFx) continue;
        const bool already = proc.cardForFx (fx) >= 0;
        menu.addItem (1000 + fx, String (fx + 1) + ".  " + proc.reaper.getFXName (track, fx) + (already ? "   (already added)" : ""), ! already, already);
        ++count;
    }
    if (count == 0) menu.addItem (1, "No other plug-ins on this track yet", false);

    SafePointer<PlugMacroRackEditor> safe (this);
    menu.showMenuAsync (PopupMenu::Options().withTargetComponent (&addButton), [safe] (int r)
    {
        if (safe == nullptr || r < 1000) return;
        String msg;
        const int c = safe->proc.addCard (r - 1000, msg);
        if (c < 0) { safe->toast (msg, true); return; }
        safe->proc.undo ("add card");
        safe->toast (msg);
        safe->rack.scrollToCard (c);
        safe->rack.openPicker (c);
    });
}

void PlugMacroRackEditor::toast (const String& msg, bool warn)
{
    toastText = msg;
    toastWarn = warn;
    toastUntil = Time::getMillisecondCounterHiRes() * 0.001 + 4.5;
    repaint (headerArea);
}

bool PlugMacroRackEditor::keyPressed (const KeyPress& k)
{
    if (k == KeyPress::escapeKey && learnMacro >= 0)
    {
        toggleLearn (learnMacro);
        return true;
    }
    return false;
}

void PlugMacroRackEditor::handleTouched (const ReaperBridge::Touched& t)
{
    const bool wantAssign = learnMacro >= 0, wantAdd = proc.touchToAdd;
    if (! wantAssign && ! wantAdd) return;
    if (t.track != proc.currentTrack())
    {
        toast ("That knob is on another track. PlugMacroRack only controls plug-ins on its own track.", true);
        return;
    }
    if (t.fx == proc.ourFx || proc.ourFx < 0) return;

    String msg;
    if (wantAssign)
    {
        if (proc.assign (learnMacro, t.fx, t.param, msg)) toast ("Assigned to " + proc.macroNames[(size_t) learnMacro] + ":  " + msg);
        else if (msg.isNotEmpty()) toast (msg, true);
    }
    else
    {
        int c = proc.cardForFx (t.fx);
        if (c < 0) c = proc.addCard (t.fx, msg);
        if (c < 0) { toast (msg, true); return; }
        if (proc.cardHasParam (c, t.param)) return;
        if (proc.addParam (c, t.param, msg)) toast ("Added  " + msg);
        else toast (msg, true);
    }
    if (const int c = proc.cardForFx (t.fx); c >= 0) rack.scrollToCard (c);
}

void PlugMacroRackEditor::timerCallback()
{
    ++tick;

    const int fxCount = proc.reaper.isAvailable() ? proc.reaper.getFXCount (proc.currentTrack()) : 0;
    if (fxCount != lastFxCount) { lastFxCount = fxCount; proc.refresh (true); }
    else if (tick % 120 == 0) proc.refresh (true);
    else if (tick % 15 == 0) proc.refresh (false);

    if (pmr::isPluginMacro (proc.selectedMacro) && ! proc.cards[(size_t) pmr::cardOf (proc.selectedMacro)].used)
        select (0);
    if (pmr::isPluginMacro (learnMacro) && ! proc.cards[(size_t) pmr::cardOf (learnMacro)].used)
        toggleLearn (learnMacro);

    if (learnMacro >= 0 || proc.touchToAdd)
    {
        ReaperBridge::Touched t;
        if (proc.reaper.getLastTouched (t))
        {
            const bool changed = ! lastTouchValid || t.track != lastTouch.track || t.fx != lastTouch.fx || t.param != lastTouch.param;
            if (changed)
            {
                lastTouch = t;
                lastTouchValid = true;
                handleTouched (t);
            }
        }
    }

    strip.scope.push (proc.macroOut[(size_t) proc.selectedMacro].load());
    strip.scope.repaint();
    strip.refresh();
    for (auto* c : cells) c->refresh();
    rack.repaint();

    if (toastUntil > 0 && Time::getMillisecondCounterHiRes() * 0.001 > toastUntil)
    {
        toastUntil = 0;
        repaint (headerArea);
    }
}

void PlugMacroRackEditor::savePreset()
{
    chooser = std::make_unique<FileChooser> ("Save PlugMacroRack preset", File::getSpecialLocation (File::userDocumentsDirectory), "*.plugmacrorack");
    SafePointer<PlugMacroRackEditor> safe (this);
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                          [safe] (const FileChooser& fc)
    {
        if (safe == nullptr) return;
        auto f = fc.getResult();
        if (f == File()) return;
        if (! f.hasFileExtension ("plugmacrorack")) f = f.withFileExtension ("plugmacrorack");
        if (auto xml = safe->proc.makePresetTree().createXml())
            if (xml->writeTo (f))
                safe->toast ("Saved " + f.getFileName());
    });
}

void PlugMacroRackEditor::loadPreset()
{
    chooser = std::make_unique<FileChooser> ("Load PlugMacroRack preset", File::getSpecialLocation (File::userDocumentsDirectory), "*.plugmacrorack");
    SafePointer<PlugMacroRackEditor> safe (this);
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe] (const FileChooser& fc)
    {
        if (safe == nullptr) return;
        auto f = fc.getResult();
        if (! f.existsAsFile()) return;
        if (auto xml = XmlDocument::parse (f))
        {
            safe->proc.loadPresetTree (ValueTree::fromXml (*xml));
            safe->select (safe->proc.selectedMacro);
            safe->toast ("Loaded " + f.getFileName());
        }
    });
}

void PlugMacroRackEditor::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (Pal::bgTop, 0, 0, Pal::bgBottom, 0, (float) getHeight(), false));
    g.fillAll();

    // header
    auto h = headerArea.toFloat().reduced (16 * sc, 0);
    const auto titleFont = uiFont (22.0f * sc, true);
    const String a = "Plug", b = "MacroRack";
    const float aw = GlyphArrangement::getStringWidth (titleFont, a);
    const float bw = GlyphArrangement::getStringWidth (titleFont, b);
    g.setFont (titleFont);
    g.setColour (Pal::blue);
    g.drawText (a, h, Justification::centredLeft);
    g.setColour (Pal::text);
    g.drawText (b, h.withTrimmedLeft (aw), Justification::centredLeft);

    const float tx = aw + bw + 16 * sc;
    if (toastUntil > 0)
    {
        g.setColour (toastWarn ? Pal::gold : Pal::live);
        g.setFont (uiFont (12.5f * sc, true));
        g.drawText (toastText, h.withTrimmedLeft (tx).withTrimmedRight (180 * sc), Justification::centredLeft, true);
    }
    else
    {
        g.setColour (Pal::dim);
        g.setFont (uiFont (11.0f * sc, true));
        String st = "PER-PLUGIN + GLOBAL MACROS";
        if (proc.status == PlugMacroRackProcessor::Status::notReaper) st += "   |   CONTROLLING PLUG-INS NEEDS REAPER";
        else if (proc.status == PlugMacroRackProcessor::Status::multiple) st += "   |   ONE PLUGMACRORACK PER TRACK, PLEASE";
        g.drawText (st, h.withTrimmedLeft (tx), Justification::centredLeft);
    }
    g.setColour (Colours::black.withAlpha (0.35f));
    g.drawHorizontalLine (headerArea.getBottom(), 0.0f, (float) getWidth());

    // rack header hint
    g.setColour (Pal::dim);
    g.setFont (uiFont (11.0f * sc));
    const String sel = proc.macroNames[(size_t) proc.selectedMacro].toUpperCase()
                       + (pmr::isPluginMacro (proc.selectedMacro) ? " (" + proc.cards[(size_t) pmr::cardOf (proc.selectedMacro)].name + ")" : String());
    g.drawText ("Selected: " + sel + "   |   drag the dots to set ranges   |   Shift = fine   |   right-click = more",
                rackHeader.withTrimmedLeft (touchButton.getRight() - rackHeader.getX() + (int) (14 * sc)), Justification::centredRight, true);

    // globals header
    g.setColour (Pal::text);
    g.setFont (uiFont (12.5f * sc, true));
    g.drawText ("GLOBAL MACROS", globalsHeader, Justification::centredLeft);
    g.setColour (Pal::dim);
    g.setFont (uiFont (11.0f * sc));
    g.drawText ("control any card parameter and any plug-in macro", globalsHeader.withTrimmedLeft ((int) (120 * sc)), Justification::centredLeft);
}

void PlugMacroRackEditor::resized()
{
    proc.editorWidth = getWidth();
    proc.editorHeight = getHeight();
    sc = jmin (getWidth() / 1100.0f, getHeight() / 920.0f);
    look.uiScale = sc;

    auto b = getLocalBounds();
    headerArea = b.removeFromTop ((int) (52 * sc));
    auto hb = headerArea.reduced ((int) (16 * sc), (int) (12 * sc));
    saveButton.setBounds (hb.removeFromRight ((int) (86 * sc)));
    hb.removeFromRight ((int) (8 * sc));
    loadButton.setBounds (hb.removeFromRight ((int) (70 * sc)));

    b.reduce ((int) (14 * sc), 0);
    b.removeFromBottom ((int) (10 * sc));
    b.removeFromTop ((int) (8 * sc));
    rackHeader = b.removeFromTop ((int) (32 * sc));
    {
        auto rh = rackHeader.reduced (0, (int) (2 * sc));
        addButton.setBounds (rh.removeFromLeft ((int) (210 * sc)));
        rh.removeFromLeft ((int) (8 * sc));
        touchButton.setBounds (rh.removeFromLeft ((int) (126 * sc)));
    }
    b.removeFromTop ((int) (8 * sc));

    stripArea = b.removeFromBottom ((int) (120 * sc));
    strip.uiScale = sc;
    strip.setBounds (stripArea);
    b.removeFromBottom ((int) (8 * sc));
    globalsArea = b.removeFromBottom ((int) (110 * sc));
    globalsHeader = b.removeFromBottom ((int) (22 * sc));
    b.removeFromBottom ((int) (6 * sc));
    rackArea = b;

    const int cw = globalsArea.getWidth() / pmr::numGlobal;
    for (int i = 0; i < cells.size(); ++i)
    {
        cells[i]->uiScale = sc;
        cells[i]->setBounds (globalsArea.getX() + i * cw, globalsArea.getY(), cw, globalsArea.getHeight());
        cells[i]->name.setFont (uiFont (15.0f * sc, true));
    }
    rack.uiScale = sc;
    rack.setBounds (rackArea);
}
