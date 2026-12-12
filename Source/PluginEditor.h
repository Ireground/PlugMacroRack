#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

namespace Pal
{
    const juce::Colour bgTop { 0xff22303f }, bgBottom { 0xff111a23 }, panel { 0xff0e161f }, panelEdge { 0xff2a3a4b },
        card { 0xff16212c }, cardHover { 0xff1b2835 },
        text { 0xffe9eef3 }, dim { 0xff8394a6 }, faint { 0xff3b4d60 }, blue { 0xff5ab4e8 }, gold { 0xfff2c14e },
        live { 0xff7fe0a8 }, red { 0xffe8645a },
        knobTop { 0xff3c4c5e }, knobBottom { 0xff17212b }, badge { 0xff0d151d };

    // one colour per macro: globals 1-4, then plug-in macros A / B
    inline juce::Colour macro (int m)
    {
        static const juce::Colour g[] = { juce::Colour (0xff5ab4e8), juce::Colour (0xffb48cf2), juce::Colour (0xfff08a5d), juce::Colour (0xff9ad16b) };
        if (pmr::isGlobal (m)) return g[m];
        return ((m - pmr::numGlobal) % pmr::macrosPerCard) == 0 ? juce::Colour (0xff4fd1c5) : juce::Colour (0xffe879b0);
    }
}

juce::Font uiFont (float h, bool bold = false);

//==============================================================================
class RackLook : public juce::LookAndFeel_V4
{
public:
    RackLook();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool down) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
    float uiScale = 1.0f;

    PlugMacroRackProcessor* proc = nullptr;
};

//==============================================================================
class SmallKnob : public juce::Component, private juce::Slider::Listener
{
public:
    explicit SmallKnob (const juce::String& title);
    ~SmallKnob() override;
    void attach (juce::AudioProcessorValueTreeState&, const juce::String& paramId);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }

    juce::Slider slider;
    float uiScale = 1.0f;
private:
    void sliderValueChanged (juce::Slider*) override { repaint(); }
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    juce::String title;
};

//==============================================================================
class GlobalCell : public juce::Component
{
public:
    GlobalCell (PlugMacroRackProcessor&, int index);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

    std::function<void (int)> onSelect, onAssign;
    void setSelected (bool s) { if (s != selected) { selected = s; repaint(); } }
    void setLearning (bool l);
    void refresh();
    float uiScale = 1.0f;

    juce::Slider knob;
    juce::Label name;
    juce::TextButton assign { "ASSIGN" };

private:
    PlugMacroRackProcessor& proc;
    const int index;
    bool selected = false, learning = false;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
class ScopeView : public juce::Component
{
public:
    void push (float v) { hist[(size_t) pos] = v; pos = (pos + 1) % (int) hist.size(); }
    void clear() { hist.fill (0.0f); }
    void paint (juce::Graphics&) override;
    float uiScale = 1.0f;
    juce::Colour colour = Pal::live;
private:
    std::array<float, 150> hist {};
    int pos = 0;
};

//==============================================================================
class ModStrip : public juce::Component
{
public:
    explicit ModStrip (PlugMacroRackProcessor&);
    void setMacro (int m);
    void refresh();
    void paint (juce::Graphics&) override;
    void resized() override;
    float uiScale = 1.0f;
    ScopeView scope;

private:
    void setType (int t);
    void layoutControls();

    PlugMacroRackProcessor& proc;
    int macro = 0, shownType = -1;
    bool shownSync = true;

    juce::OwnedArray<juce::TextButton> typeButtons;
    juce::ComboBox shape, division, retrig, envTrig, folSrc;
    juce::TextButton sync { "SYNC" };
    SmallKnob rate { "RATE" }, phase { "PHASE" }, smooth { "SMOOTH" }, depth { "DEPTH" },
              attack { "ATTACK" }, decay { "DECAY" }, sustain { "SUSTAIN" }, release { "RELEASE" },
              fAttack { "ATTACK" }, fRelease { "RELEASE" }, fGain { "GAIN" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> aShape, aDiv, aRetrig, aEnvTrig, aFolSrc;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aSync;

    struct Caption { juce::Rectangle<int> r; juce::String text; };
    juce::Array<Caption> captions;
    juce::Rectangle<int> typeArea, controlsArea, scopeArea;
};

//==============================================================================
//  Parameter picker (search box + list), shown in a call-out bubble
//==============================================================================
class ParamPicker : public juce::Component, private juce::ListBoxModel
{
public:
    ParamPicker (PlugMacroRackProcessor&, int card, float scale);
    void resized() override;
    void paint (juce::Graphics&) override;
    std::function<void()> onChange;

private:
    int getNumRows() override { return filtered.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void filter();

    PlugMacroRackProcessor& proc;
    const int card;
    const float sc;
    juce::StringArray allNames;
    juce::Array<int> filtered;
    juce::TextEditor search;
    juce::ListBox list;
    juce::String info;
};

//==============================================================================
//  The plug-in cards
//==============================================================================
class RackView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit RackView (PlugMacroRackProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override {}
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    float uiScale = 1.0f;
    int learnMacro = -1;                          // set by the editor

    std::function<void (int)> onSelectMacro;
    std::function<void (int)> onToggleLearn;      // ASSIGN button of a plug-in macro
    std::function<void()> onAddPlugin;
    std::function<void (const juce::String&, bool)> onToast;

    void openPicker (int card);
    void scrollToCard (int card);

private:
    enum class Part { none, title, collapse, add, param, startDot, endDot, addCell, macro, macroEnd, macroName, macroAssign, ghost, thumb, track };
    struct Hit { Part part = Part::none; int card = -1, idx = -1; };

    struct KnobL { int listIdx = -1, param = -1; juce::Point<float> c; float r = 0; juce::Rectangle<float> cell; };
    struct MacroL { int m = -1; juce::Point<float> c; float r = 0; juce::Rectangle<float> nameR, assignR; };
    struct CardL
    {
        int card = -1;
        juce::Rectangle<float> r, title, collapseBtn, addBtn, params, macros;
        std::vector<KnobL> knobs;
        juce::Rectangle<float> addCell;
        std::array<MacroL, pmr::macrosPerCard> macro;
        int rows = 0;
    };
    struct Layout
    {
        std::vector<CardL> cards;
        juce::Rectangle<float> ghost, track, thumb;
        float contentH = 0;
    };

    Layout makeLayout() const;
    Hit hitTest (const Layout&, juce::Point<float>) const;
    juce::Array<int> orderedCards() const;
    juce::Point<float> ringPoint (juce::Point<float> c, float r, double v) const;
    void drawCard (juce::Graphics&, const CardL&);
    void drawParam (juce::Graphics&, const CardL&, const KnobL&);
    void drawMacro (juce::Graphics&, const CardL&, const MacroL&);
    void paramMenu (int card, int param);
    void macroMenu (int card, int m);
    void cardMenu (int card);
    void typeRange (int slot, int macro);
    void typeAmount (int g, int pm);
    void rename (int m, juce::Rectangle<float> where);
    void clickParam (int card, int param);
    void clickMacro (int m);
    void clampScroll (const Layout&);
    int  cardMaxRow (int card) const;

    PlugMacroRackProcessor& proc;
    float scroll = 0.0f;
    Hit hover, drag;
    bool dragChanged = false, dragStarted = false;
    float lastY = 0.0f, thumbGrabY = 0.0f, thumbGrabScroll = 0.0f;
    double dragValue = 0.0;
    juce::TextEditor nameEditor;
    int renaming = -1;
    juce::Component::SafePointer<juce::CallOutBox> picker;
};

//==============================================================================
class PlugMacroRackEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PlugMacroRackEditor (PlugMacroRackProcessor&);
    ~PlugMacroRackEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    void timerCallback() override;
    void select (int m);
    void toggleLearn (int m);
    void addPluginMenu();
    void toast (const juce::String& msg, bool warn = false);
    void savePreset();
    void loadPreset();
    void handleTouched (const ReaperBridge::Touched&);

    PlugMacroRackProcessor& proc;
    RackLook look;
    juce::TooltipWindow tooltips { this, 600 };

    juce::OwnedArray<GlobalCell> cells;
    RackView rack;
    ModStrip strip;
    juce::TextButton addButton { "ADD PLUGIN FROM CHAIN  +" }, touchButton { "TOUCH TO ADD" },
                     loadButton { "LOAD" }, saveButton { "SAVE AS" };
    std::unique_ptr<juce::FileChooser> chooser;

    juce::Rectangle<int> headerArea, rackHeader, rackArea, globalsHeader, globalsArea, stripArea;
    float sc = 1.0f;

    int learnMacro = -1;
    ReaperBridge::Touched lastTouch;
    bool lastTouchValid = false;
    juce::String toastText;
    bool toastWarn = false;
    double toastUntil = 0.0;
    int tick = 0, lastFxCount = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlugMacroRackEditor)
};
