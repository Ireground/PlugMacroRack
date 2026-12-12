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
//  Rack view (plug-in cards, one slider row per parameter)
//==============================================================================
namespace geo
{
    constexpr float pad = 2, gap = 12, sb = 10, inner = 8, title = 28, rowH = 26, ghostH = 92, ghostEmptyH = 200;
}

RackView::RackView (PlugMacroRackProcessor& p) : proc (p) {}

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
    const int rows = cd.params.size() + (cd.params.size() < pmr::visibleRows ? 1 : 0);
    return jmax (0, rows - pmr::visibleRows);
}

RackView::Layout RackView::makeLayout() const
{
    using namespace geo;
    Layout L;
    const float s = uiScale;
    const float W = (float) getWidth() - sb * s - gap * s * 0.5f;
    const float cw = (W - 2.0f * gap * s) / 3.0f;
    const auto order = orderedCards();

    float y = pad * s - scroll, rowHt = 0.0f;
    int col = 0;
    auto place = [&] (float h) -> Rectangle<float>
    {
        auto r = Rectangle<float> ((float) col * (cw + gap * s), y, cw, h);
        rowHt = jmax (rowHt, h);
        if (++col == 3) { col = 0; y += rowHt + gap * s; rowHt = 0.0f; }
        return r;
    };

    for (int c : order)
    {
        auto& cd = proc.cards[(size_t) c];
        const int total = cd.params.size() + (cd.params.size() < pmr::visibleRows ? 1 : 0);
        const int shown = cd.collapsed ? 0 : jmin (total, pmr::visibleRows);
        const float h = (inner + title + (float) shown * rowH + (shown > 0 ? 4.0f : 0.0f) + inner) * s;
        CardL cl;
        cl.card = c;
        cl.totalRows = total;
        cl.r = place (h);
        auto b = cl.r.reduced (inner * s);
        cl.title = b.removeFromTop (title * s);
        cl.collapseBtn = cl.title.withWidth (22 * s);
        cl.addBtn = cl.title.withTrimmedLeft (cl.title.getWidth() - 24 * s);
        if (shown > 0)
        {
            b.removeFromTop (4 * s);
            cl.params = b.removeFromTop ((float) shown * rowH * s).withTrimmedRight (6 * s);
            const int first = jlimit (0, cardMaxRow (c), cd.scrollRow);
            for (int i = first; i < first + shown; ++i)
            {
                auto row = Rectangle<float> (cl.params.getX(), cl.params.getY() + (float) (i - first) * rowH * s, cl.params.getWidth(), rowH * s);
                if (i >= cd.params.size()) { cl.addRow = row; continue; }
                RowL rl;
                rl.listIdx = i;
                rl.param = cd.params[i];
                rl.row = row;
                auto inside = row.reduced (4 * s, 0);
                rl.name = inside.removeFromLeft (jmax (80.0f * s, inside.getWidth() * 0.36f));
                rl.value = inside.removeFromRight (62 * s);
                rl.bar = inside.reduced (8 * s, 0);
                cl.rows.push_back (rl);
            }
        }
        L.cards.push_back (cl);
    }

    if (order.size() < pmr::maxCards)
        L.ghost = order.isEmpty() ? Rectangle<float> (0, pad * s - scroll, W, ghostEmptyH * s)
                                  : place (ghostH * s);
    if (col != 0) y += rowHt;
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

float RackView::contentHeight() const
{
    return makeLayout().contentH;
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

const RackView::RowL* RackView::findRow (const Layout& L, int card, int param) const
{
    for (auto& c : L.cards)
        if (c.card == card)
            for (auto& r : c.rows)
                if (r.param == param) return &r;
    return nullptr;
}

RackView::Hit RackView::hitTest (const Layout& L, Point<float> p) const
{
    Hit h;
    if (! L.thumb.isEmpty() && L.thumb.contains (p)) { h.part = Part::thumb; return h; }
    if (! L.track.isEmpty() && L.track.contains (p)) { h.part = Part::track; return h; }
    const int sel = proc.selectedMacro;
    const float grab = 8.0f * uiScale;

    for (auto& c : L.cards)
    {
        if (! c.r.contains (p)) continue;
        h.card = c.card;
        const auto& cd = proc.cards[(size_t) c.card];
        if (c.collapseBtn.contains (p)) { h.part = Part::collapse; return h; }
        if (c.addBtn.contains (p)) { h.part = Part::add; return h; }
        if (c.title.contains (p)) { h.part = Part::title; return h; }

        for (auto& r : c.rows)
        {
            if (! r.row.contains (p)) continue;
            h.idx = r.param;
            const int s = proc.slotFor (cd.fx, r.param);
            if (s >= 0 && proc.links[(size_t) s].find (sel) >= 0)
            {
                const float xs = r.bar.getX() + (float) proc.links[(size_t) s].start * r.bar.getWidth();
                const float xe = r.bar.getX() + (float) proc.getEnd (s, sel) * r.bar.getWidth();
                const float dS = std::abs (p.x - xs), dE = std::abs (p.x - xe);
                if (jmin (dS, dE) <= grab)
                {
                    h.part = dE <= dS ? Part::endDot : Part::startDot;
                    return h;
                }
            }
            h.part = Part::param;
            return h;
        }
        if (! c.addRow.isEmpty() && c.addRow.contains (p)) { h.part = Part::addRow; return h; }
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

    g.setColour (Pal::panel.withAlpha (0.55f));
    g.fillRoundedRectangle (c.r, 10.0f * s);
    g.setColour (Colour (0xff4a6178));
    g.drawRoundedRectangle (c.r.reduced (0.5f), 10.0f * s, 1.3f * s);

    // title bar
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
    String title = (missing ? "MISSING: " : "") + cd.name.toUpperCase();
    if (cd.collapsed && cd.params.size() > 0) title << "  (" << cd.params.size() << ")";
    g.drawText (title, tr, Justification::centred, true);

    const bool hotA = hover.card == c.card && hover.part == Part::add;
    auto ab = c.addBtn.withSizeKeepingCentre (20 * s, 20 * s);
    g.setColour (hotA ? Pal::blue.withAlpha (0.25f) : Pal::panel);
    g.fillRoundedRectangle (ab, 5 * s);
    g.setColour (hotA ? Pal::blue : Pal::dim);
    g.drawRoundedRectangle (ab, 5 * s, 1.0f);
    g.fillRect (ab.withSizeKeepingCentre (9 * s, 1.6f * s));
    g.fillRect (ab.withSizeKeepingCentre (1.6f * s, 9 * s));

    if (cd.collapsed) return;

    for (auto& r : c.rows) drawRow (g, c, r);

    if (! c.addRow.isEmpty())
    {
        const bool hot = hover.card == c.card && hover.part == Part::addRow;
        auto r = c.addRow.reduced (2 * s, 3 * s);
        Path outline;
        outline.addRoundedRectangle (r, 5.0f * s);
        Path dashed;
        const float dashes[] = { 3.0f * s, 3.0f * s };
        PathStrokeType (1.1f * s).createDashedStroke (dashed, outline, dashes, 2);
        g.setColour (hot ? Pal::blue : Pal::faint.brighter (0.2f));
        g.fillPath (dashed);
        g.setFont (uiFont (10.5f * s, true));
        g.drawText (cd.params.isEmpty() ? "+  ADD PARAMETERS" : "+  ADD", r, Justification::centred);
    }

    // scroll indicator when there are more rows than fit
    const int maxRow = cardMaxRow (c.card);
    if (maxRow > 0)
    {
        auto st = Rectangle<float> (c.params.getRight() + 2 * s, c.params.getY() + 2 * s, 3 * s, c.params.getHeight() - 4 * s);
        g.setColour (Pal::faint.withAlpha (0.6f));
        g.fillRoundedRectangle (st, 1.5f * s);
        const float th = st.getHeight() * (float) pmr::visibleRows / (float) c.totalRows;
        const float ty = st.getY() + (st.getHeight() - th) * (float) jlimit (0, maxRow, cd.scrollRow) / (float) maxRow;
        g.setColour (Pal::dim);
        g.fillRoundedRectangle (st.withY (ty).withHeight (th), 1.5f * s);
    }

    if (missing)
    {
        g.setColour (Pal::bgBottom.withAlpha (0.35f));
        g.fillRoundedRectangle (c.r.withTrimmedTop (c.title.getBottom() - c.r.getY()), 10.0f * s);
    }
}

void RackView::drawRow (Graphics& g, const CardL& c, const RowL& r)
{
    const float s = uiScale;
    const auto& cd = proc.cards[(size_t) c.card];
    const int sel = proc.selectedMacro;
    const int slot = proc.slotFor (cd.fx, r.param);
    const bool missing = cd.fx < 0;
    const double live = missing ? 0.0 : proc.paramValue (cd.fx, r.param);
    const bool hot = (hover.card == c.card && hover.idx == r.param && hover.part != Part::none)
                  || (drag.card == c.card && drag.idx == r.param && drag.part != Part::none);
    auto xAt = [&] (double v) { return r.bar.getX() + (float) jlimit (0.0, 1.0, v) * r.bar.getWidth(); };
    const float cy = r.row.getCentreY();
    const float th = 6.0f * s;

    if (hot)
    {
        g.setColour (Pal::cardHover.withAlpha (0.8f));
        g.fillRoundedRectangle (r.row.reduced (0, 1 * s), 5 * s);
    }

    // learn mode outline
    if (learnMacro >= 0 && ! missing)
    {
        const bool on = slot >= 0 && proc.links[(size_t) slot].find (learnMacro) >= 0;
        const auto col = Pal::macro (learnMacro);
        auto o = r.row.reduced (0.5f, 2 * s);
        if (on)
        {
            g.setColour (col);
            g.drawRoundedRectangle (o, 5 * s, 1.6f * s);
        }
        else
        {
            const float pulse = 0.5f + 0.45f * std::sin ((float) Time::getMillisecondCounter() * 0.006f);
            Path outline;
            outline.addRoundedRectangle (o, 5.0f * s);
            Path dashed;
            const float dashes[] = { 3.0f * s, 3.0f * s };
            PathStrokeType (1.2f * s).createDashedStroke (dashed, outline, dashes, 2);
            g.setColour (col.withAlpha (pulse));
            g.fillPath (dashed);
        }
    }

    // name
    g.setColour (slot >= 0 ? Pal::text.withAlpha (0.9f) : Pal::dim);
    g.setFont (uiFont (11.0f * s, slot >= 0));
    g.drawText (cd.paramNames[r.listIdx], r.name, Justification::centredLeft, true);

    // track
    auto track = Rectangle<float> (r.bar.getX(), cy - th * 0.5f, r.bar.getWidth(), th);
    g.setColour (Pal::badge);
    g.fillRoundedRectangle (track, th * 0.5f);
    g.setColour (Pal::faint.withAlpha (0.8f));
    g.drawRoundedRectangle (track, th * 0.5f, 1.0f);

    if (slot < 0)
    {
        if (! missing)
        {
            g.setColour (Pal::blue.withAlpha (0.75f));
            g.fillRoundedRectangle (track.withWidth (jmax (th, xAt (live) - track.getX())), th * 0.5f);
            const float rad = 4.5f * s;
            g.setColour (Colours::white);
            g.fillEllipse (xAt (live) - rad, cy - rad, rad * 2, rad * 2);
        }
    }
    else
    {
        const auto& li = proc.links[(size_t) slot];
        // other macros' ranges: thin lines under the track
        int stack = 0;
        for (auto& a : li.as)
        {
            if (a.macro < 0 || a.macro == sel) continue;
            const float yy = cy + th * 0.5f + (3.0f + 3.0f * (float) stack++) * s;
            const float x1 = xAt (li.start), x2 = xAt (li.start + a.span);
            g.setColour (Pal::macro (a.macro).withAlpha (0.9f));
            g.fillRoundedRectangle (Rectangle<float> (jmin (x1, x2), yy - 1.0f * s, jmax (2.0f * s, std::abs (x2 - x1)), 2.0f * s), 1.0f * s);
        }

        const bool selHere = li.find (sel) >= 0;
        if (selHere)
        {
            const float x1 = xAt (li.start), x2 = xAt (proc.getEnd (slot, sel));
            g.setColour (Pal::macro (sel).withAlpha (0.85f));
            g.fillRoundedRectangle (Rectangle<float> (jmin (x1, x2), track.getY(), jmax (th, std::abs (x2 - x1)), th), th * 0.5f);
        }
        else
        {
            // resting value tick
            g.setColour (Colours::white.withAlpha (0.7f));
            g.fillRect (Rectangle<float> (xAt (li.start) - 1.0f * s, track.getY() - 2 * s, 2 * s, th + 4 * s));
        }

        // live value
        if (! missing)
        {
            g.setColour (Pal::live);
            g.fillRoundedRectangle (Rectangle<float> (xAt (live) - 1.2f * s, cy - 7 * s, 2.4f * s, 14 * s), 1.2f * s);
        }

        if (selHere)
        {
            auto dot = [&] (double v, bool isEnd)
            {
                const bool hov = hover.card == c.card && hover.idx == r.param && hover.part == (isEnd ? Part::endDot : Part::startDot);
                const float rad = (isEnd ? 5.5f : 5.0f) * s + (hov ? 1.2f * s : 0.0f);
                const float x = xAt (v);
                g.setColour (Colours::black.withAlpha (0.4f));
                g.fillEllipse (x - rad, cy - rad + 1.0f * s, rad * 2, rad * 2);
                g.setColour (isEnd ? Pal::gold : Colours::white);
                g.fillEllipse (x - rad, cy - rad, rad * 2, rad * 2);
                if (isEnd)
                {
                    g.setColour (Pal::badge);
                    g.fillEllipse (x - 1.8f * s, cy - 1.8f * s, 3.6f * s, 3.6f * s);
                }
            };
            dot (li.start, false);
            dot (proc.getEnd (slot, sel), true);
        }
    }

    // value
    if (! missing)
    {
        g.setColour (hot ? Pal::blue : Pal::text.withAlpha (0.75f));
        g.setFont (uiFont (10.5f * s, hot));
        g.drawText (proc.formatValue (cd.fx, r.param, live), r.value, Justification::centredRight, true);
    }
}

//------------------------------------------------------------------------------
void RackView::mouseMove (const MouseEvent& e)
{
    const auto h = hitTest (makeLayout(), e.position);
    if (h.part != hover.part || h.card != hover.card || h.idx != hover.idx)
    {
        hover = h;
        setMouseCursor (h.part == Part::startDot || h.part == Part::endDot ? MouseCursor::LeftRightResizeCursor
                        : h.part == Part::param ? MouseCursor::LeftRightResizeCursor
                        : h.part == Part::none || h.part == Part::title ? MouseCursor::NormalCursor
                        : MouseCursor::PointingHandCursor);
        String tip;
        switch (h.part)
        {
            case Part::param:      tip = "Drag left/right: change the value (every range moves with it). Double-click: type it. Right-click: assign, invert, curve, remove."; break;
            case Part::startDot:   tip = "Start of the range (macro at 0%). Double-click to type values."; break;
            case Part::endDot:     tip = "End of the range (macro at 100%). Double-click to type values."; break;
            case Part::add: case Part::addRow: tip = "Choose which parameters show up on this card"; break;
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

void RackView::mouseDown (const MouseEvent& e)
{
    auto L = makeLayout();
    const auto h = hitTest (L, e.position);
    drag = {};
    dragChanged = false;
    lastX = e.position.x;
    if (h.part == Part::none) return;

    if (e.mods.isPopupMenu())
    {
        if (h.part == Part::param || h.part == Part::startDot || h.part == Part::endDot) paramMenu (h.card, h.idx);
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
        case Part::addRow:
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
            if (learnMacro >= 0) { clickParam (h.card, h.idx); repaint(); return; }
            drag = h;
            return;
        default:
            return;
    }
}

void RackView::mouseDrag (const MouseEvent& e)
{
    if (drag.part == Part::none) return;
    const bool fine = e.mods.isShiftDown();
    const float dx = e.position.x - lastX;
    lastX = e.position.x;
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

    const auto* row = findRow (L, drag.card, drag.idx);
    if (row == nullptr) return;
    const float w = jmax (1.0f, row->bar.getWidth());
    const auto& cd = proc.cards[(size_t) drag.card];

    if (drag.part == Part::param)
    {
        dragValue = jlimit (0.0, 1.0, dragValue + (double) (dx / w) * (fine ? 0.15 : 1.0));
        proc.setParamValue (cd.fx, drag.idx, dragValue);
        dragChanged = true;
    }
    else if (drag.part == Part::startDot || drag.part == Part::endDot)
    {
        const int s = proc.slotFor (cd.fx, drag.idx);
        if (s < 0 || proc.links[(size_t) s].find (sel) < 0) return;
        double v;
        if (fine)
        {
            const double cur = drag.part == Part::endDot ? proc.getEnd (s, sel) : proc.links[(size_t) s].start;
            v = cur + (double) (dx / w) * 0.15;
        }
        else
            v = (double) ((e.position.x - row->bar.getX()) / w);
        v = jlimit (0.0, 1.0, v);
        if (drag.part == Part::endDot) proc.setEnd (s, sel, v, false);
        else proc.setRange (s, sel, v, proc.getEnd (s, sel), false);     // this macro's end stays put
        dragChanged = true;
    }
    repaint();
}

void RackView::mouseUp (const MouseEvent&)
{
    if (dragChanged && (drag.part == Part::param || drag.part == Part::startDot || drag.part == Part::endDot))
        proc.undo (drag.part == Part::param ? "change value" : "adjust range");
    drag = {};
    repaint();
}

void RackView::mouseDoubleClick (const MouseEvent& e)
{
    if (learnMacro >= 0) return;
    const auto h = hitTest (makeLayout(), e.position);
    if (h.part == Part::title && h.card >= 0)
        proc.reaper.showFX (proc.currentTrack(), proc.cards[(size_t) h.card].fx);
    else if (h.part == Part::startDot || h.part == Part::endDot)
    {
        const int s = proc.slotFor (proc.cards[(size_t) h.card].fx, h.idx);
        if (s >= 0) typeRange (s, proc.selectedMacro);
    }
    else if (h.part == Part::param)
        typeValue (h.card, h.idx);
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
    menu.addSubMenu ("Assign to", assignM);
    if (selHere)
    {
        const auto& sl = proc.links[(size_t) s];
        const float cur = sl.as[(size_t) sl.find (sel)].curve;
        menu.addSeparator();
        menu.addSectionHeader ("Range on " + proc.macroNames[(size_t) sel]);
        menu.addItem (1, "Invert (swap start and end)");
        menu.addItem (2, "Type exact range...");
        const float curves[] = { 0.0f, 0.5f, 1.0f, -0.5f, -1.0f };
        const char* names[] = { "Linear", "Moves more at the start", "Moves a lot more at the start", "Moves more at the end", "Moves a lot more at the end" };
        for (int i = 0; i < 5; ++i) curveM.addItem (200 + i, names[i], true, std::abs (cur - curves[i]) < 0.01f);
        menu.addSubMenu ("Curve", curveM);
        menu.addItem (3, "Remove from " + proc.macroNames[(size_t) sel]);
    }
    menu.addSeparator();
    menu.addItem (6, "Type exact value...");
    menu.addItem (4, "Open plug-in window");
    menu.addItem (5, "Remove from card");

    SafePointer<RackView> safe (this);
    menu.showMenuAsync (PopupMenu::Options().withMousePosition(), [safe, card, param, s, sel] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& p = safe->proc;
        const int fx = p.cards[(size_t) card].fx;
        if (r >= 100 && r < 100 + pmr::numGlobal)
        {
            const int m = r - 100;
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
        else if (r == 6) safe->typeValue (card, param);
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
        else if (r == 4) p.removeCard (card);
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

void RackView::typeValue (int card, int param)
{
    const auto& cd = proc.cards[(size_t) card];
    if (cd.fx < 0) return;
    const int s = proc.slotFor (cd.fx, param);
    const double cur = s >= 0 ? proc.links[(size_t) s].start : proc.paramValue (cd.fx, param);
    const String pname = cd.paramNames[cd.params.indexOf (param)];
    auto* w = new AlertWindow ("Value: " + pname,
                               String (s >= 0 ? "Resting value (every range moves with it). " : "")
                                   + "From 0 to 100 (% of the parameter's range).\nNow: " + proc.formatValue (cd.fx, param, cur),
                               MessageBoxIconType::NoIcon);
    w->addTextEditor ("v", String (cur * 100.0, 1), "Value %");
    w->addButton ("OK", 1, KeyPress (KeyPress::returnKey));
    w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    SafePointer<RackView> safe (this);
    w->enterModalState (true, ModalCallbackFunction::create ([safe, w, card, param] (int r)
    {
        if (safe != nullptr && r == 1)
        {
            auto& p = safe->proc;
            p.setParamValue (p.cards[(size_t) card].fx, param, jlimit (0.0, 1.0, w->getTextEditorContents ("v").getDoubleValue() / 100.0));
            p.undo ("change value");
            safe->repaint();
        }
    }), true);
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
    const int savedW = jlimit (900, 2600, proc.editorWidth), savedH = jlimit (560, 1800, proc.editorHeight);
    setResizable (true, true);
    setResizeLimits (900, 560, 2600, 1800);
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
        cells[m]->setLearning (false);
        rack.repaint();
        return;
    }
    if (! proc.reaper.isAvailable())
    {
        toast ("Assigning needs REAPER.", true);
        cells[m]->setLearning (false);
        return;
    }
    if (learnMacro >= 0) cells[learnMacro]->setLearning (false);
    learnMacro = m;
    rack.learnMacro = m;
    cells[m]->setLearning (true);
    select (m);
    lastTouchValid = proc.reaper.getLastTouched (lastTouch);
    toast ("Click sliders on the cards, or move knobs in any plug-in window on this track. Click DONE when finished.");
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

    // the global macros sit right under the cards: re-layout when the cards grow or shrink
    if (std::abs (rack.contentHeight() - lastRackContent) > 0.5f)
        resized();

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
    const String sel = proc.macroNames[(size_t) proc.selectedMacro].toUpperCase();
    g.drawText ("Selected: " + sel + "   |   drag the dots to set ranges   |   Shift = fine   |   right-click = more",
                rackHeader.withTrimmedLeft (touchButton.getRight() - rackHeader.getX() + (int) (14 * sc)), Justification::centredRight, true);

    // globals header
    g.setColour (Pal::text);
    g.setFont (uiFont (12.5f * sc, true));
    g.drawText ("GLOBAL MACROS", globalsHeader, Justification::centredLeft);
    g.setColour (Pal::dim);
    g.setFont (uiFont (11.0f * sc));
    g.drawText ("click one to see its ranges on the cards", globalsHeader.withTrimmedLeft ((int) (120 * sc)), Justification::centredLeft);
}

void PlugMacroRackEditor::resized()
{
    proc.editorWidth = getWidth();
    proc.editorHeight = getHeight();
    sc = jmin (getWidth() / 1100.0f, getHeight() / 640.0f);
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

    // cards first, then the global macros and the modulator right under them.
    // The cards get the room they need; if that's more than there is, they scroll.
    const int below = (int) ((6 + 22 + 110 + 8 + 120) * sc);
    const int avail = jmax ((int) (80 * sc), b.getHeight() - below);
    rack.uiScale = sc;
    rack.setBounds (b.withHeight (avail));                 // width first: the content height depends on it
    lastRackContent = rack.contentHeight();
    const int rackH = jmin (avail, (int) std::ceil (lastRackContent));
    rackArea = b.removeFromTop (rackH);
    rack.setBounds (rackArea);

    b.removeFromTop ((int) (6 * sc));
    globalsHeader = b.removeFromTop ((int) (22 * sc));
    globalsArea = b.removeFromTop ((int) (110 * sc));
    b.removeFromTop ((int) (8 * sc));
    stripArea = b.removeFromTop ((int) (120 * sc));
    strip.uiScale = sc;
    strip.setBounds (stripArea);

    const int cw = globalsArea.getWidth() / pmr::numGlobal;
    for (int i = 0; i < cells.size(); ++i)
    {
        cells[i]->uiScale = sc;
        cells[i]->setBounds (globalsArea.getX() + i * cw, globalsArea.getY(), cw, globalsArea.getHeight());
        cells[i]->name.setFont (uiFont (15.0f * sc, true));
    }
    repaint();
}
