#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Modulators.h"
#include "ReaperBridge.h"

//==============================================================================
//  PlugMacroRack
//
//  Plug-in cards: each card shows chosen parameters of one plug-in in this
//  track's FX chain as sliders. 4 global macros control any card parameter.
//
//  How the links work: every assigned target parameter is linked (REAPER
//  parameter link) to one of our internal "link" outputs. We compute the final
//  value ourselves, so one parameter can sit on several macros at once and the
//  amounts add up (Bitwig style).
//
//      value = start + sum over its macros of ( span * curve(macro) )
//
//  "start" is the resting value (shared by all of the parameter's macros).
//  Each macro moves it by its own span (end - start), which can be negative.
//==============================================================================
namespace pmr
{
    constexpr int numGlobal = 4;
    constexpr int numMacros = numGlobal;   // only global macros (card macros were removed in 1.1)
    constexpr int maxCards = 12;
    constexpr int numSlots = 64;           // link outputs: one per assigned target parameter
    constexpr int maxAssign = numGlobal;   // a parameter can be on all 4 macros at once
    constexpr int maxParamsPerCard = 32;
    constexpr int visibleRows = 10;        // slider rows shown per card, more scroll inside the card

    inline bool isGlobal (int m)             { return m >= 0 && m < numGlobal; }
    inline juce::String linkId (int s)       { return "link" + juce::String (s + 1); }
    inline juce::String macroId (int m)      { return "g" + juce::String (m + 1); }
    inline juce::String pid (int m, const char* n) { return "m" + juce::String (m + 1) + "_" + n; }
    inline juce::String defaultName (int m)  { return "Global " + juce::String (m + 1); }
}

//==============================================================================
class PlugMacroRackProcessor : public juce::AudioProcessor
{
public:
    PlugMacroRackProcessor();
    ~PlugMacroRackProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "PlugMacroRack"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::VST3ClientExtensions* getVST3ClientExtensions() override { return &vst3Ext; }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // ---- live values for the GUI ------------------------------------------
    std::array<std::atomic<float>, pmr::numMacros> macroOut {};    // final value (knob + modulator)
    float getKnob (int m) const  { return apvts.getRawParameterValue (pmr::macroId (m))->load(); }
    int   getType (int m) const  { return (int) apvts.getRawParameterValue (pmr::pid (m, "type"))->load(); }
    float getDepth (int m) const { return apvts.getRawParameterValue (pmr::pid (m, "depth"))->load() * 0.01f; }
    void  setKnob (int m, float v, bool gestureStart, bool gestureEnd);

    // ---- cards (message thread) --------------------------------------------
    struct Card
    {
        bool used = false;
        juce::String guid, name;
        juce::Array<int> params;              // parameter indices shown on the card
        juce::StringArray paramNames;         // cache, same order
        bool collapsed = false;
        int scrollRow = 0;                    // GUI only
        int fx = -1;                          // live index in the chain, -1 = plug-in missing
    };
    std::array<Card, pmr::maxCards> cards;

    // ---- links (message thread) --------------------------------------------
    struct Assign { int macro = -1; double span = 0.0; float curve = 0.0f; };
    struct Link
    {
        bool valid = false;
        juce::String fxGuid;
        int fx = -1, param = -1;
        double start = 0.0;
        std::array<Assign, pmr::maxAssign> as;
        int count() const { int c = 0; for (auto& a : as) if (a.macro >= 0) ++c; return c; }
        int find (int macro) const { for (int i = 0; i < pmr::maxAssign; ++i) if (as[(size_t) i].macro == macro) return i; return -1; }
    };
    std::array<Link, pmr::numSlots> links;

    enum class Status { notReaper, noTrack, notFound, ok, multiple };
    Status status = Status::notReaper;
    int ourFx = -1;

    ReaperBridge reaper;
    void* currentTrack() const { return reaper.getTrack(); }

    void refresh (bool full);                          // sync with REAPER (cards + links)
    void updateAudio();                                // push link data to the audio thread

    // cards
    int  cardForFx (int fx) const;
    int  addCard (int fx, juce::String& message);      // returns card index or -1
    void removeCard (int card);
    bool addParam (int card, int param, juce::String& message);
    void removeParam (int card, int param);
    bool cardHasParam (int card, int param) const { return cards[(size_t) card].params.contains (param); }

    // links
    int  slotFor (int fx, int param) const;
    bool assign (int macro, int fx, int param, juce::String& message);    // adds card/param as needed
    void unassign (int slot, int macro);
    void removeLink (int slot);
    void setStart (int slot, double start, bool undo);                    // keeps every span
    void setEnd (int slot, int macro, double end, bool undo);
    void setRange (int slot, int macro, double start, double end, bool undo);
    void invert (int slot, int macro);
    void setCurve (int slot, int macro, float c);
    double getEnd (int slot, int macro) const;
    double targetValue (int slot) const;               // what the link output currently sends
    int  countTargets (int macro) const;

    // direct control of a parameter (unlinked) / its resting value (linked)
    double paramValue (int fx, int param) const { return reaper.getParamNormalized (currentTrack(), fx, param); }
    void   setParamValue (int fx, int param, double v);
    juce::String formatValue (int fx, int param, double v) const { return reaper.formatParamValue (currentTrack(), fx, param, v); }

    void undo (const juce::String& what) const { reaper.undoPoint ("PlugMacroRack: " + what); }

    // ---- other UI state ----------------------------------------------------
    std::array<juce::String, pmr::numMacros> macroNames;
    int editorWidth = 1100, editorHeight = 760;
    int selectedMacro = 0;
    bool touchToAdd = false;

    // presets: modulators, names, knob values (links/cards belong to the track)
    juce::ValueTree makePresetTree() const;
    void loadPresetTree (const juce::ValueTree&);

private:
    struct Ext : public juce::VST3ClientExtensions
    {
        explicit Ext (PlugMacroRackProcessor& o) : owner (o) {}
        void setIHostApplication (Steinberg::FUnknown* p) override { owner.reaper.connect (p); }
        PlugMacroRackProcessor& owner;
    } vst3Ext { *this };

    int  findOurFx (void* track);
    int  findFreeSlot() const;
    void writeLinkConfig (int slot);                   // REAPER plink: param = link output
    void refreshCardNames (int card);

    // audio side
    std::array<juce::RangedAudioParameter*, pmr::numSlots> linkParams {};
    std::array<std::atomic<bool>, pmr::numSlots> aActive {};
    std::array<std::atomic<float>, pmr::numSlots> aStart {};
    std::array<std::array<std::atomic<int>, pmr::maxAssign>, pmr::numSlots> aMacro {};
    std::array<std::array<std::atomic<float>, pmr::maxAssign>, pmr::numSlots> aSpan {}, aCurve {};
    std::array<float, pmr::numSlots> lastSent {};
    std::array<std::atomic<bool>, pmr::numSlots> resend {};

    struct MacroParams
    {
        std::atomic<float>* knob = nullptr, *type = nullptr, *depth = nullptr,
            *lfoShape = nullptr, *lfoSync = nullptr, *lfoRate = nullptr, *lfoDiv = nullptr, *lfoPhase = nullptr,
            *lfoRetrig = nullptr, *lfoSmooth = nullptr,
            *envTrig = nullptr, *envA = nullptr, *envD = nullptr, *envS = nullptr, *envR = nullptr,
            *folSrc = nullptr, *folAtk = nullptr, *folRel = nullptr, *folGain = nullptr;
    };
    std::array<MacroParams, pmr::numMacros> mp;

    std::array<mods::LFO, pmr::numMacros> lfo;
    std::array<mods::ADSR, pmr::numMacros> adsr;
    std::array<mods::Follower, pmr::numMacros> fol;
    std::array<int, pmr::numMacros> lastType {};

    double sr = 48000.0;
    bool wasPlaying = false;
    int heldNotes = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlugMacroRackProcessor)
};
