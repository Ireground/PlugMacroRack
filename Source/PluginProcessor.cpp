#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

//==============================================================================
AudioProcessorValueTreeState::ParameterLayout PlugMacroRackProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;

    // The link outputs MUST stay first and in this order forever: REAPER stores
    // links by parameter index, so moving them would break saved projects.
    // Their names must NOT start with "Link 1": that is how MacroRack finds itself.
    for (int s = 0; s < pmr::numSlots; ++s)
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { pmr::linkId (s), 1 },
                                                           "PMR Link " + String (s + 1) + " (internal)",
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.0f));

    auto pctFn = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; });
    for (int m = 0; m < pmr::numMacros; ++m)
    {
        const String name = pmr::isGlobal (m) ? "Global " + String (m + 1)
                                              : "Card " + String (pmr::cardOf (m) + 1) + " Macro " + String::charToString ((juce_wchar) ('A' + (m - pmr::numGlobal) % pmr::macrosPerCard));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { pmr::macroId (m), 1 }, name,
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.0f, pctFn));
    }

    auto pct = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + "%"; });
    auto ms  = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
               { return v < 10.0f ? String (v, 1) + " ms" : (v < 1000.0f ? String (roundToInt (v)) + " ms" : String (v / 1000.0f, 2) + " s"); });

    StringArray shapes { "Sine", "Triangle", "Saw up", "Saw down", "Square", "Random", "Smooth random" };
    StringArray divs, trigs;
    for (auto* d : mods::divisionNames) divs.add (d);
    for (auto* t : mods::envTriggerNames) trigs.add (t);

    for (int m = 0; m < pmr::numMacros; ++m)
    {
        const String pre = pmr::isGlobal (m) ? "G" + String (m + 1) + " "
                                             : "C" + String (pmr::cardOf (m) + 1) + String::charToString ((juce_wchar) ('A' + (m - pmr::numGlobal) % pmr::macrosPerCard)) + " ";
        auto add = [&] (std::unique_ptr<RangedAudioParameter> p) { layout.add (std::move (p)); };
        auto skewed = [] (float lo, float hi, float centre) { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r; };

        add (std::make_unique<AudioParameterChoice> (ParameterID { pmr::pid (m, "type"), 1 }, pre + "Modulator",
                                                     StringArray { "Off", "LFO", "ADSR", "Follower" }, 0));
        add (std::make_unique<AudioParameterFloat> (ParameterID { pmr::pid (m, "depth"), 1 }, pre + "Depth",
                                                    NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 50.0f, pct));
        add (std::make_unique<AudioParameterChoice> (ParameterID { pmr::pid (m, "lfoShape"), 1 }, pre + "LFO Shape", shapes, 0));
        add (std::make_unique<AudioParameterBool>   (ParameterID { pmr::pid (m, "lfoSync"), 1 }, pre + "LFO Sync", true));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { pmr::pid (m, "lfoRate"), 1 }, pre + "LFO Rate", skewed (0.02f, 20.0f, 1.0f), 1.0f,
                                                     AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, v < 1.0f ? 2 : 1) + " Hz"; })));
        add (std::make_unique<AudioParameterChoice> (ParameterID { pmr::pid (m, "lfoDiv"), 1 }, pre + "LFO Division", divs, mods::defaultDivision));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { pmr::pid (m, "lfoPhase"), 1 }, pre + "LFO Phase", NormalisableRange<float> (0.0f, 360.0f, 1.0f), 0.0f,
                                                     AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + String::fromUTF8 ("\xc2\xb0"); })));
        add (std::make_unique<AudioParameterChoice> (ParameterID { pmr::pid (m, "lfoRetrig"), 1 }, pre + "LFO Retrigger",
                                                     StringArray { "Free running", "On play", "On MIDI note" }, 1));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { pmr::pid (m, "lfoSmooth"), 1 }, pre + "LFO Smooth", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, pct));
        add (std::make_unique<AudioParameterChoice> (ParameterID { pmr::pid (m, "envTrig"), 1 }, pre + "ADSR Trigger", trigs, 0));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { pmr::pid (m, "envA"), 1 }, pre + "ADSR Attack",  skewed (0.1f, 5000.0f, 100.0f), 5.0f, ms));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { pmr::pid (m, "envD"), 1 }, pre + "ADSR Decay",   skewed (1.0f, 5000.0f, 300.0f), 250.0f, ms));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { pmr::pid (m, "envS"), 1 }, pre + "ADSR Sustain", NormalisableRange<float> (0.0f, 100.0f, 0.1f), 60.0f, pct));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { pmr::pid (m, "envR"), 1 }, pre + "ADSR Release", skewed (1.0f, 10000.0f, 400.0f), 300.0f, ms));
        add (std::make_unique<AudioParameterChoice> (ParameterID { pmr::pid (m, "folSrc"), 1 }, pre + "Follower Source",
                                                     StringArray { "This track", "Sidechain 3/4" }, 0));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { pmr::pid (m, "folAtk"), 1 }, pre + "Follower Attack",  skewed (0.1f, 500.0f, 20.0f), 10.0f, ms));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { pmr::pid (m, "folRel"), 1 }, pre + "Follower Release", skewed (5.0f, 3000.0f, 250.0f), 200.0f, ms));
        add (std::make_unique<AudioParameterFloat>  (ParameterID { pmr::pid (m, "folGain"), 1 }, pre + "Follower Gain", NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
                                                     AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " dB"; })));
    }
    return layout;
}

//==============================================================================
PlugMacroRackProcessor::PlugMacroRackProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", AudioChannelSet::stereo(), true)
                          .withOutput ("Output", AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "PlugMacroRack", createLayout())
{
    for (int s = 0; s < pmr::numSlots; ++s)
    {
        linkParams[(size_t) s] = apvts.getParameter (pmr::linkId (s));
        aActive[(size_t) s] = false;
        aStart[(size_t) s] = 0.0f;
        for (int k = 0; k < pmr::maxAssign; ++k)
        {
            aMacro[(size_t) s][(size_t) k] = -1;
            aSpan[(size_t) s][(size_t) k] = 0.0f;
            aCurve[(size_t) s][(size_t) k] = 0.0f;
        }
        lastSent[(size_t) s] = -1.0f;
        resend[(size_t) s] = true;
    }
    for (auto& row : aGAmt) for (auto& a : row) a = 0.0f;

    for (int m = 0; m < pmr::numMacros; ++m)
    {
        auto& q = mp[(size_t) m];
        auto get = [&] (const char* n) { return apvts.getRawParameterValue (pmr::pid (m, n)); };
        q.knob = apvts.getRawParameterValue (pmr::macroId (m));
        q.type = get ("type");          q.depth = get ("depth");
        q.lfoShape = get ("lfoShape");  q.lfoSync = get ("lfoSync");    q.lfoRate = get ("lfoRate");
        q.lfoDiv = get ("lfoDiv");      q.lfoPhase = get ("lfoPhase");  q.lfoRetrig = get ("lfoRetrig");
        q.lfoSmooth = get ("lfoSmooth");
        q.envTrig = get ("envTrig");    q.envA = get ("envA");  q.envD = get ("envD");
        q.envS = get ("envS");          q.envR = get ("envR");
        q.folSrc = get ("folSrc");      q.folAtk = get ("folAtk");  q.folRel = get ("folRel");  q.folGain = get ("folGain");

        macroNames[(size_t) m] = pmr::defaultName (m);
        macroOut[(size_t) m] = 0.0f;
        lastType[(size_t) m] = -1;
        lfo[(size_t) m].rng.seed ((unsigned) (1234 + m * 7919));
    }
}

bool PlugMacroRackProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    if (out != AudioChannelSet::stereo() && out != AudioChannelSet::mono()) return false;
    if (in != out) return false;
    if (layouts.inputBuses.size() > 1)
    {
        const auto sc = layouts.inputBuses[1];
        if (! sc.isDisabled() && sc != AudioChannelSet::stereo() && sc != AudioChannelSet::mono()) return false;
    }
    return true;
}

void PlugMacroRackProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate > 0 ? sampleRate : 48000.0;
    for (int m = 0; m < pmr::numMacros; ++m)
    {
        lfo[(size_t) m].reset();
        adsr[(size_t) m].reset();
        fol[(size_t) m].reset();
    }
    heldNotes = 0;
    for (auto& r : resend) r = true;
}

//==============================================================================
void PlugMacroRackProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n <= 0) return;

    // ---- transport --------------------------------------------------------
    mods::Transport t;
    t.sampleRate = sr;
    t.numSamples = n;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) t.bpm = jlimit (20.0, 999.0, *bpm);
            t.playing = pos->getIsPlaying();
            if (auto ppq = pos->getPpqPosition()) { t.ppq = *ppq; t.hasPpq = true; }
        }
    t.playStarted = t.playing && ! wasPlaying;
    wasPlaying = t.playing;

    // ---- MIDI (passed through untouched) ----------------------------------
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (msg.isNoteOn()) { ++heldNotes; t.noteOn = true; }
        else if (msg.isNoteOff()) heldNotes = jmax (0, heldNotes - 1);
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) heldNotes = 0;
    }
    t.notesHeld = heldNotes > 0;

    // ---- follower inputs --------------------------------------------------
    auto mainIn = getBusBuffer (buffer, true, 0);
    const bool hasSc = getBusCount (true) > 1 && getBus (true, 1)->isEnabled()
                       && getBus (true, 1)->getNumberOfChannels() > 0;
    auto scIn = getBusBuffer (buffer, true, hasSc ? 1 : 0);

    // ---- macros -----------------------------------------------------------
    std::array<float, pmr::numMacros> out {};
    for (int m = 0; m < pmr::numMacros; ++m)
    {
        const auto& q = mp[(size_t) m];
        const int type = (int) q.type->load();
        auto& L = lfo[(size_t) m];
        auto& E = adsr[(size_t) m];
        auto& F = fol[(size_t) m];

        if (type != lastType[(size_t) m])
        {
            L.reset(); E.reset(); F.reset();
            lastType[(size_t) m] = type;
        }

        double mod = 0.0;
        if (type == mods::lfo)
        {
            L.shape = (int) q.lfoShape->load();
            L.sync = q.lfoSync->load() > 0.5f;
            L.rateHz = q.lfoRate->load();
            L.division = (int) q.lfoDiv->load();
            L.phaseOffset = q.lfoPhase->load() / 360.0;
            L.retrig = (int) q.lfoRetrig->load();
            L.smooth = q.lfoSmooth->load() * 0.01;
            mod = L.process (t);
        }
        else if (type == mods::adsr)
        {
            E.trigger = (int) q.envTrig->load();
            E.attackMs = q.envA->load();
            E.decayMs = q.envD->load();
            E.sustain = q.envS->load() * 0.01;
            E.releaseMs = q.envR->load();
            mod = E.process (t);
        }
        else if (type == mods::follower)
        {
            F.sidechain = q.folSrc->load() > 0.5f;
            F.attackMs = q.folAtk->load();
            F.releaseMs = q.folRel->load();
            F.gainDb = q.folGain->load();
            F.prepare (sr);

            const auto& src = (F.sidechain && hasSc) ? scIn : mainIn;
            const int chans = src.getNumChannels();
            if (chans > 0)
            {
                const float* l = src.getReadPointer (0);
                const float* r = src.getReadPointer (jmin (1, chans - 1));
                for (int i = 0; i < n; ++i)
                    F.tick (jmax (std::abs (l[i]), std::abs (r[i])));
            }
            mod = F.value();
        }

        const float knob = q.knob->load();
        const float depth = q.depth->load() * 0.01f;
        out[(size_t) m] = type == mods::off ? knob : jlimit (0.0f, 1.0f, knob + depth * (float) mod);
    }

    // ---- global macros push plug-in macros (added on top) -----------------
    for (int j = 0; j < pmr::numPluginMacros; ++j)
    {
        float v = out[(size_t) (pmr::numGlobal + j)];
        for (int g = 0; g < pmr::numGlobal; ++g)
        {
            const float a = aGAmt[(size_t) g][(size_t) j].load();
            if (a != 0.0f) v += a * out[(size_t) g];
        }
        out[(size_t) (pmr::numGlobal + j)] = jlimit (0.0f, 1.0f, v);
    }
    for (int m = 0; m < pmr::numMacros; ++m)
        macroOut[(size_t) m] = out[(size_t) m];

    // ---- link outputs -----------------------------------------------------
    for (int s = 0; s < pmr::numSlots; ++s)
    {
        if (! aActive[(size_t) s].load()) continue;
        double v = aStart[(size_t) s].load();
        for (int k = 0; k < pmr::maxAssign; ++k)
        {
            const int m = aMacro[(size_t) s][(size_t) k].load();
            if (m < 0 || m >= pmr::numMacros) continue;
            v += aSpan[(size_t) s][(size_t) k].load() * mods::applyCurve (out[(size_t) m], aCurve[(size_t) s][(size_t) k].load());
        }
        const float f = (float) jlimit (0.0, 1.0, v);
        if (resend[(size_t) s].exchange (false) || std::abs (f - lastSent[(size_t) s]) > 1.0e-5f)
        {
            lastSent[(size_t) s] = f;
            linkParams[(size_t) s]->setValueNotifyingHost (f);
        }
    }
    // audio passes straight through (in place)
}

//==============================================================================
void PlugMacroRackProcessor::updateAudio()
{
    for (int s = 0; s < pmr::numSlots; ++s)
    {
        const auto& li = links[(size_t) s];
        aStart[(size_t) s] = (float) li.start;
        for (int k = 0; k < pmr::maxAssign; ++k)
        {
            const auto& a = li.as[(size_t) k];
            aMacro[(size_t) s][(size_t) k] = li.valid ? a.macro : -1;
            aSpan[(size_t) s][(size_t) k] = (float) a.span;
            aCurve[(size_t) s][(size_t) k] = a.curve;
        }
        aActive[(size_t) s] = li.valid;
        resend[(size_t) s] = true;
    }
    for (int g = 0; g < pmr::numGlobal; ++g)
        for (int j = 0; j < pmr::numPluginMacros; ++j)
            aGAmt[(size_t) g][(size_t) j] = gLinked[(size_t) g][(size_t) j] ? gAmount[(size_t) g][(size_t) j] : 0.0f;
}

void PlugMacroRackProcessor::setKnob (int m, float v, bool gestureStart, bool gestureEnd)
{
    if (auto* p = apvts.getParameter (pmr::macroId (m)))
    {
        if (gestureStart) p->beginChangeGesture();
        p->setValueNotifyingHost (jlimit (0.0f, 1.0f, v));
        if (gestureEnd) p->endChangeGesture();
    }
}

//==============================================================================
//  Cards
//==============================================================================
int PlugMacroRackProcessor::cardForFx (int fx) const
{
    if (fx < 0) return -1;
    for (int c = 0; c < pmr::maxCards; ++c)
        if (cards[(size_t) c].used && cards[(size_t) c].fx == fx) return c;
    return -1;
}

void PlugMacroRackProcessor::refreshCardNames (int c)
{
    auto& cd = cards[(size_t) c];
    cd.paramNames.clear();
    for (auto p : cd.params)
        cd.paramNames.add (cd.fx >= 0 ? reaper.getParamName (currentTrack(), cd.fx, p) : "Param " + String (p + 1));
}

int PlugMacroRackProcessor::addCard (int fx, String& message)
{
    auto* track = currentTrack();
    if (track == nullptr || fx < 0 || fx == ourFx) return -1;
    const int existing = cardForFx (fx);
    if (existing >= 0) return existing;

    for (int c = 0; c < pmr::maxCards; ++c)
    {
        auto& cd = cards[(size_t) c];
        if (cd.used) continue;
        cd = Card();
        cd.used = true;
        cd.fx = fx;
        cd.guid = reaper.getFXGuid (track, fx);
        cd.name = reaper.getFXName (track, fx);
        resetCardMacros (c);
        message = "Added " + cd.name;
        return c;
    }
    message = "All " + String (pmr::maxCards) + " plug-in cards are in use. Remove one first.";
    return -1;
}

void PlugMacroRackProcessor::resetCardMacros (int c)
{
    for (int k = 0; k < pmr::macrosPerCard; ++k)
    {
        const int m = pmr::pluginMacro (c, k);
        setKnob (m, 0.0f, true, true);
        if (auto* p = apvts.getParameter (pmr::pid (m, "type")))
            p->setValueNotifyingHost (0.0f);
        macroNames[(size_t) m] = pmr::defaultName (m);
        for (int g = 0; g < pmr::numGlobal; ++g)
        {
            gLinked[(size_t) g][(size_t) (m - pmr::numGlobal)] = false;
            gAmount[(size_t) g][(size_t) (m - pmr::numGlobal)] = 0.0f;
        }
    }
}

void PlugMacroRackProcessor::removeCard (int c)
{
    auto& cd = cards[(size_t) c];
    if (! cd.used) return;
    for (int s = 0; s < pmr::numSlots; ++s)
        if (links[(size_t) s].valid && links[(size_t) s].fxGuid == cd.guid)
            removeLink (s);
    const String name = cd.name;
    resetCardMacros (c);
    if (selectedMacro >= pmr::numGlobal && pmr::cardOf (selectedMacro) == c) selectedMacro = 0;
    cd = Card();
    updateAudio();
    undo ("remove card " + name);
}

bool PlugMacroRackProcessor::addParam (int c, int p, String& message)
{
    auto& cd = cards[(size_t) c];
    if (! cd.used) return false;
    if (cd.params.contains (p)) return true;
    if (cd.params.size() >= pmr::maxParamsPerCard)
    {
        message = cd.name + " already shows " + String (pmr::maxParamsPerCard) + " parameters.";
        return false;
    }
    cd.params.add (p);
    cd.paramNames.add (cd.fx >= 0 ? reaper.getParamName (currentTrack(), cd.fx, p) : "Param " + String (p + 1));
    message = cd.name + "  >  " + cd.paramNames[cd.paramNames.size() - 1];
    return true;
}

void PlugMacroRackProcessor::removeParam (int c, int p)
{
    auto& cd = cards[(size_t) c];
    const int i = cd.params.indexOf (p);
    if (i < 0) return;
    const int s = slotFor (cd.fx, p);
    if (s >= 0) removeLink (s);
    cd.params.remove (i);
    cd.paramNames.remove (i);
    const int cells = cd.params.size() + (cd.params.size() < pmr::visibleParams ? 1 : 0);
    const int maxRow = jmax (0, (cells + 2) / 3 - 2);
    cd.scrollRow = jlimit (0, maxRow, cd.scrollRow);
}

//==============================================================================
//  Links
//==============================================================================
int PlugMacroRackProcessor::findFreeSlot() const
{
    for (int i = 0; i < pmr::numSlots; ++i)
        if (! links[(size_t) i].valid) return i;
    return -1;
}

int PlugMacroRackProcessor::slotFor (int fx, int param) const
{
    if (fx < 0) return -1;
    for (int i = 0; i < pmr::numSlots; ++i)
        if (links[(size_t) i].valid && links[(size_t) i].fx == fx && links[(size_t) i].param == param) return i;
    return -1;
}

void PlugMacroRackProcessor::writeLinkConfig (int s)
{
    auto& li = links[(size_t) s];
    auto* track = currentTrack();
    const String k = "param." + String (li.param) + ".";

    // send the right value before the link switches on, so nothing jumps
    linkParams[(size_t) s]->setValueNotifyingHost ((float) li.start);

    reaper.setConfig (track, li.fx, k + "mod.active", "1");
    reaper.setConfig (track, li.fx, k + "plink.effect", String (ourFx));
    reaper.setConfig (track, li.fx, k + "plink.param", String (s));
    reaper.setConfig (track, li.fx, k + "plink.active", "1");
    reaper.setConfig (track, li.fx, k + "plink.offset", "0");
    reaper.setConfig (track, li.fx, k + "plink.scale", "1");
    reaper.setConfig (track, li.fx, k + "mod.baseline", "0");
}

bool PlugMacroRackProcessor::assign (int macro, int fx, int param, String& message)
{
    auto* track = currentTrack();
    if (track == nullptr || fx < 0 || fx == ourFx || ourFx < 0 || macro < 0 || macro >= pmr::numMacros)
        return false;

    if (pmr::isPluginMacro (macro))
    {
        const auto& own = cards[(size_t) pmr::cardOf (macro)];
        if (! own.used || own.fx != fx)
        {
            message = macroNames[(size_t) macro] + " of " + own.name + " only controls " + own.name + ". Use a global macro for other plug-ins.";
            return false;
        }
    }

    int c = cardForFx (fx);
    if (c < 0) c = addCard (fx, message);
    if (c < 0) return false;
    if (! cardHasParam (c, param) && ! addParam (c, param, message)) return false;

    int s = slotFor (fx, param);
    if (s < 0)
    {
        s = findFreeSlot();
        if (s < 0) { message = "All " + String (pmr::numSlots) + " links are in use. Remove one first."; return false; }
        auto& li = links[(size_t) s];
        li = Link();
        li.valid = true;
        li.fx = fx;
        li.param = param;
        li.fxGuid = reaper.getFXGuid (track, fx);
        li.start = jlimit (0.0, 1.0, reaper.getParamNormalized (track, fx, param));
        writeLinkConfig (s);
    }

    auto& li = links[(size_t) s];
    const String label = cards[(size_t) c].name + "  >  " + reaper.getParamName (track, fx, param);
    if (li.find (macro) >= 0)
    {
        message = label + " is already on " + macroNames[(size_t) macro];
        return true;
    }
    for (auto& a : li.as)
        if (a.macro < 0)
        {
            a.macro = macro;
            a.span = li.start < 0.9 ? 1.0 - li.start : -li.start;    // MacroRack default: up to max (or down to 0)
            a.curve = 0.0f;
            break;
        }

    updateAudio();
    undo ("assign " + label + " to " + macroNames[(size_t) macro]);
    message = label;
    return true;
}

void PlugMacroRackProcessor::unassign (int s, int macro)
{
    auto& li = links[(size_t) s];
    const int k = li.find (macro);
    if (k < 0) return;
    li.as[(size_t) k] = Assign();
    if (li.count() == 0) { removeLink (s); return; }
    updateAudio();
    undo ("remove from " + macroNames[(size_t) macro]);
}

void PlugMacroRackProcessor::removeLink (int s)
{
    auto& li = links[(size_t) s];
    if (li.valid && li.fx >= 0)
    {
        auto* track = currentTrack();
        const String k = "param." + String (li.param) + ".";
        if (reaper.getConfig (track, li.fx, k + "plink.active") == "1"
            && reaper.getConfig (track, li.fx, k + "plink.effect").getIntValue() == ourFx)
        {
            reaper.setConfig (track, li.fx, k + "plink.active", "0");
            if (reaper.getConfig (track, li.fx, k + "lfo.active") != "1" && reaper.getConfig (track, li.fx, k + "acs.active") != "1")
                reaper.setConfig (track, li.fx, k + "mod.active", "0");
        }
        reaper.setParamNormalized (track, li.fx, li.param, li.start);
        undo ("remove link");
    }
    li = Link();
    updateAudio();
}

void PlugMacroRackProcessor::setStart (int s, double start, bool doUndo)
{
    auto& li = links[(size_t) s];
    if (! li.valid) return;
    li.start = jlimit (0.0, 1.0, start);
    aStart[(size_t) s] = (float) li.start;
    if (doUndo) undo ("change value");
}

void PlugMacroRackProcessor::setEnd (int s, int macro, double end, bool doUndo)
{
    auto& li = links[(size_t) s];
    const int k = li.find (macro);
    if (k < 0) return;
    li.as[(size_t) k].span = jlimit (0.0, 1.0, end) - li.start;
    aSpan[(size_t) s][(size_t) k] = (float) li.as[(size_t) k].span;
    if (doUndo) undo ("adjust range");
}

void PlugMacroRackProcessor::setRange (int s, int macro, double start, double end, bool doUndo)
{
    auto& li = links[(size_t) s];
    if (! li.valid) return;
    li.start = jlimit (0.0, 1.0, start);
    const int k = li.find (macro);
    if (k >= 0) li.as[(size_t) k].span = jlimit (0.0, 1.0, end) - li.start;
    updateAudio();
    if (doUndo) undo ("adjust range");
}

void PlugMacroRackProcessor::invert (int s, int macro)
{
    auto& li = links[(size_t) s];
    const int k = li.find (macro);
    if (k < 0) return;
    const double end = jlimit (0.0, 1.0, li.start + li.as[(size_t) k].span);
    li.as[(size_t) k].span = li.start - end;
    li.start = end;
    updateAudio();
    undo ("invert range");
}

void PlugMacroRackProcessor::setCurve (int s, int macro, float c)
{
    auto& li = links[(size_t) s];
    const int k = li.find (macro);
    if (k < 0) return;
    li.as[(size_t) k].curve = jlimit (-1.0f, 1.0f, c);
    aCurve[(size_t) s][(size_t) k] = li.as[(size_t) k].curve;
}

double PlugMacroRackProcessor::getEnd (int s, int macro) const
{
    const auto& li = links[(size_t) s];
    const int k = li.find (macro);
    return k < 0 ? li.start : jlimit (0.0, 1.0, li.start + li.as[(size_t) k].span);
}

double PlugMacroRackProcessor::targetValue (int s) const
{
    const auto& li = links[(size_t) s];
    double v = li.start;
    for (auto& a : li.as)
        if (a.macro >= 0) v += a.span * mods::applyCurve (macroOut[(size_t) a.macro].load(), a.curve);
    return jlimit (0.0, 1.0, v);
}

int PlugMacroRackProcessor::countTargets (int macro) const
{
    int c = 0;
    for (auto& li : links)
        if (li.valid && li.find (macro) >= 0) ++c;
    if (pmr::isGlobal (macro))
        for (int j = 0; j < pmr::numPluginMacros; ++j)
            if (gLinked[(size_t) macro][(size_t) j]) ++c;
    return c;
}

void PlugMacroRackProcessor::toggleMacroLink (int g, int pm)
{
    if (! pmr::isGlobal (g) || ! pmr::isPluginMacro (pm)) return;
    const int j = pm - pmr::numGlobal;
    auto& on = gLinked[(size_t) g][(size_t) j];
    on = ! on;
    gAmount[(size_t) g][(size_t) j] = on ? 0.5f : 0.0f;
    updateAudio();
}

void PlugMacroRackProcessor::setMacroAmount (int g, int pm, float amount)
{
    if (! pmr::isGlobal (g) || ! pmr::isPluginMacro (pm)) return;
    const int j = pm - pmr::numGlobal;
    gAmount[(size_t) g][(size_t) j] = jlimit (-1.0f, 1.0f, amount);
    aGAmt[(size_t) g][(size_t) j] = gLinked[(size_t) g][(size_t) j] ? gAmount[(size_t) g][(size_t) j] : 0.0f;
}

void PlugMacroRackProcessor::setParamValue (int fx, int param, double v)
{
    const int s = slotFor (fx, param);
    if (s >= 0) setStart (s, v, false);
    else reaper.setParamNormalized (currentTrack(), fx, param, v);
}

//==============================================================================
//  REAPER sync
//==============================================================================
int PlugMacroRackProcessor::findOurFx (void* track)
{
    const int n = reaper.getFXCount (track);
    int found = -1, count = 0;
    for (int i = 0; i < n; ++i)
    {
        const auto ident = reaper.getConfig (track, i, "fx_ident");
        const auto name = reaper.getFXRawName (track, i);
        if ((ident.containsIgnoreCase ("PlugMacroRack") || name.containsIgnoreCase ("PlugMacroRack"))
            && reaper.getParamName (track, i, 0).startsWith ("PMR Link 1"))
        {
            if (found < 0) found = i;
            ++count;
        }
    }
    status = found < 0 ? Status::notFound : (count > 1 ? Status::multiple : Status::ok);
    return found;
}

void PlugMacroRackProcessor::refresh (bool full)
{
    if (! reaper.isAvailable()) { status = Status::notReaper; return; }
    auto* track = currentTrack();
    if (track == nullptr) { status = Status::noTrack; return; }

    const int prevOur = ourFx;
    ourFx = findOurFx (track);
    if (ourFx < 0) return;
    if (ourFx != prevOur) full = true;
    const int nfx = reaper.getFXCount (track);

    // ---- cards follow their plug-in by GUID -------------------------------
    for (int c = 0; c < pmr::maxCards; ++c)
    {
        auto& cd = cards[(size_t) c];
        if (! cd.used) continue;
        int fx = cd.fx;
        if (fx < 0 || fx >= nfx || reaper.getFXGuid (track, fx) != cd.guid)
            fx = reaper.findFXByGuid (track, cd.guid);
        const bool moved = fx != cd.fx;
        cd.fx = fx;
        if (fx >= 0)
        {
            cd.name = reaper.getFXName (track, fx);    // follows renames
            if (moved || full || cd.paramNames.size() != cd.params.size()) refreshCardNames (c);
        }
    }

    // ---- links ------------------------------------------------------------
    auto plinkOk = [&] (int fx, int p, int s)
    {
        const String k = "param." + String (p) + ".";
        return reaper.getConfig (track, fx, k + "plink.active") == "1"
            && reaper.getConfig (track, fx, k + "plink.effect").getIntValue() == ourFx
            && reaper.getConfig (track, fx, k + "plink.param").getIntValue() == s;
    };

    if (! full)
    {
        for (int s = 0; s < pmr::numSlots && ! full; ++s)
        {
            auto& li = links[(size_t) s];
            if (! li.valid) continue;
            int fx = li.fx;
            if (fx < 0 || fx >= nfx || reaper.getFXGuid (track, fx) != li.fxGuid)
                fx = reaper.findFXByGuid (track, li.fxGuid);
            if (fx < 0 || ! plinkOk (fx, li.param, s)) { full = true; break; }
            li.fx = fx;

            // the plug-in's own knob was moved: REAPER put the new resting value in the baseline
            const String k = "param." + String (li.param) + ".";
            const double base = reaper.getConfig (track, fx, k + "mod.baseline").getDoubleValue();
            if (std::abs (base) > 1.0e-6)
            {
                reaper.setConfig (track, fx, k + "mod.baseline", "0");
                setStart (s, base, false);
            }
        }
        if (! full) return;
    }

    // full scan: every parameter of every FX on the track
    struct Found { int fx = -1, p = -1; };
    std::array<Found, pmr::numSlots> found;
    for (int fx = 0; fx < nfx; ++fx)
    {
        if (fx == ourFx) continue;
        const int np = reaper.getNumParams (track, fx);
        for (int p = 0; p < np; ++p)
        {
            const String k = "param." + String (p) + ".";
            if (reaper.getConfig (track, fx, k + "plink.active") != "1") continue;
            if (reaper.getConfig (track, fx, k + "plink.effect").getIntValue() != ourFx) continue;
            const int s = reaper.getConfig (track, fx, k + "plink.param").getIntValue();
            if (s >= 0 && s < pmr::numSlots) found[(size_t) s] = { fx, p };
        }
    }

    for (int s = 0; s < pmr::numSlots; ++s)
    {
        auto& li = links[(size_t) s];
        const auto& f = found[(size_t) s];
        if (li.valid)
        {
            if (f.fx >= 0 && f.p == li.param && reaper.getFXGuid (track, f.fx) == li.fxGuid)
            {
                li.fx = f.fx;
                continue;
            }
            li = Link();     // removed in REAPER (or the plug-in was deleted)
        }
        if (f.fx >= 0)
        {
            // a link to us that we don't know: adopt it so it's visible (and removable)
            String msg;
            int c = cardForFx (f.fx);
            if (c < 0) c = addCard (f.fx, msg);
            if (c >= 0 && addParam (c, f.p, msg))
            {
                li.valid = true;
                li.fx = f.fx;
                li.param = f.p;
                li.fxGuid = reaper.getFXGuid (track, f.fx);
                li.start = jlimit (0.0, 1.0, reaper.getParamNormalized (track, f.fx, f.p));
                writeLinkConfig (s);
            }
            else
            {
                reaper.setConfig (track, f.fx, "param." + String (f.p) + ".plink.active", "0");
            }
        }
    }
    updateAudio();
}

//==============================================================================
//  State
//==============================================================================
static const Identifier idCards ("Cards"), idCard ("Card"), idLinks ("Links"), idLink ("Link"), idA ("A"),
                        idGLinks ("GLinks"), idG ("G"), idNames ("Names");

void PlugMacroRackProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    for (auto id : { idCards, idLinks, idGLinks, idNames })
        state.removeChild (state.getChildWithName (id), nullptr);

    ValueTree cs (idCards);
    for (int c = 0; c < pmr::maxCards; ++c)
    {
        const auto& cd = cards[(size_t) c];
        if (! cd.used) continue;
        ValueTree t (idCard);
        t.setProperty ("i", c, nullptr);
        t.setProperty ("guid", cd.guid, nullptr);
        t.setProperty ("name", cd.name, nullptr);
        t.setProperty ("collapsed", cd.collapsed, nullptr);
        StringArray ps;
        for (auto p : cd.params) ps.add (String (p));
        t.setProperty ("params", ps.joinIntoString (","), nullptr);
        t.setProperty ("names", cd.paramNames.joinIntoString ("\n"), nullptr);
        cs.appendChild (t, nullptr);
    }
    state.appendChild (cs, nullptr);

    ValueTree ls (idLinks);
    for (int s = 0; s < pmr::numSlots; ++s)
    {
        const auto& li = links[(size_t) s];
        if (! li.valid) continue;
        ValueTree t (idLink);
        t.setProperty ("i", s, nullptr);
        t.setProperty ("guid", li.fxGuid, nullptr);
        t.setProperty ("param", li.param, nullptr);
        t.setProperty ("start", li.start, nullptr);
        for (auto& a : li.as)
        {
            if (a.macro < 0) continue;
            ValueTree at (idA);
            at.setProperty ("m", a.macro, nullptr);
            at.setProperty ("span", a.span, nullptr);
            at.setProperty ("curve", a.curve, nullptr);
            t.appendChild (at, nullptr);
        }
        ls.appendChild (t, nullptr);
    }
    state.appendChild (ls, nullptr);

    ValueTree gs (idGLinks);
    for (int g = 0; g < pmr::numGlobal; ++g)
        for (int j = 0; j < pmr::numPluginMacros; ++j)
            if (gLinked[(size_t) g][(size_t) j])
            {
                ValueTree t (idG);
                t.setProperty ("g", g, nullptr);
                t.setProperty ("pm", j, nullptr);
                t.setProperty ("amt", gAmount[(size_t) g][(size_t) j], nullptr);
                gs.appendChild (t, nullptr);
            }
    state.appendChild (gs, nullptr);

    ValueTree nm (idNames);
    for (int m = 0; m < pmr::numMacros; ++m)
        nm.setProperty ("n" + String (m), macroNames[(size_t) m], nullptr);
    state.appendChild (nm, nullptr);

    state.setProperty ("editorW", editorWidth, nullptr);
    state.setProperty ("editorH", editorHeight, nullptr);
    state.setProperty ("selected", selectedMacro, nullptr);
    state.setProperty ("touch", touchToAdd, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PlugMacroRackProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = ValueTree::fromXml (*xml);

    for (auto& cd : cards) cd = Card();
    auto cs = state.getChildWithName (idCards);
    for (int i = 0; i < cs.getNumChildren(); ++i)
    {
        auto t = cs.getChild (i);
        const int c = (int) t.getProperty ("i", -1);
        if (c < 0 || c >= pmr::maxCards) continue;
        auto& cd = cards[(size_t) c];
        cd.used = true;
        cd.guid = t.getProperty ("guid").toString();
        cd.name = t.getProperty ("name").toString();
        cd.collapsed = (bool) t.getProperty ("collapsed", false);
        for (auto& p : StringArray::fromTokens (t.getProperty ("params").toString(), ",", {}))
            if (p.isNotEmpty() && cd.params.size() < pmr::maxParamsPerCard) cd.params.add (p.getIntValue());
        cd.paramNames = StringArray::fromLines (t.getProperty ("names").toString());
        while (cd.paramNames.size() < cd.params.size()) cd.paramNames.add ("Param " + String (cd.params[cd.paramNames.size()] + 1));
        cd.paramNames.removeRange (cd.params.size(), cd.paramNames.size());
        cd.fx = -1;
    }

    for (auto& li : links) li = Link();
    auto ls = state.getChildWithName (idLinks);
    for (int i = 0; i < ls.getNumChildren(); ++i)
    {
        auto t = ls.getChild (i);
        const int s = (int) t.getProperty ("i", -1);
        if (s < 0 || s >= pmr::numSlots) continue;
        auto& li = links[(size_t) s];
        li.valid = true;
        li.fxGuid = t.getProperty ("guid").toString();
        li.param = (int) t.getProperty ("param", 0);
        li.start = jlimit (0.0, 1.0, (double) t.getProperty ("start", 0.0));
        li.fx = -1;
        int k = 0;
        for (int a = 0; a < t.getNumChildren() && k < pmr::maxAssign; ++a)
        {
            auto at = t.getChild (a);
            const int m = (int) at.getProperty ("m", -1);
            if (m < 0 || m >= pmr::numMacros || li.find (m) >= 0) continue;
            li.as[(size_t) k++] = { m, (double) at.getProperty ("span", 0.0), (float) at.getProperty ("curve", 0.0f) };
        }
    }

    for (auto& row : gLinked) row.fill (false);
    for (auto& row : gAmount) row.fill (0.0f);
    auto gs = state.getChildWithName (idGLinks);
    for (int i = 0; i < gs.getNumChildren(); ++i)
    {
        auto t = gs.getChild (i);
        const int g = (int) t.getProperty ("g", -1), j = (int) t.getProperty ("pm", -1);
        if (g < 0 || g >= pmr::numGlobal || j < 0 || j >= pmr::numPluginMacros) continue;
        gLinked[(size_t) g][(size_t) j] = true;
        gAmount[(size_t) g][(size_t) j] = jlimit (-1.0f, 1.0f, (float) t.getProperty ("amt", 0.5f));
    }

    auto nm = state.getChildWithName (idNames);
    for (int m = 0; m < pmr::numMacros; ++m)
        macroNames[(size_t) m] = nm.getProperty ("n" + String (m), pmr::defaultName (m)).toString();

    editorWidth = (int) state.getProperty ("editorW", editorWidth);
    editorHeight = (int) state.getProperty ("editorH", editorHeight);
    selectedMacro = jlimit (0, pmr::numMacros - 1, (int) state.getProperty ("selected", 0));
    touchToAdd = (bool) state.getProperty ("touch", false);

    for (auto id : { idCards, idLinks, idGLinks, idNames })
        state.removeChild (state.getChildWithName (id), nullptr);
    apvts.replaceState (state);
    updateAudio();
}

//==============================================================================
//  Presets (Save As / Load): modulators, knobs and names.
//==============================================================================
ValueTree PlugMacroRackProcessor::makePresetTree() const
{
    ValueTree p ("PlugMacroRackPreset");
    p.setProperty ("version", 1, nullptr);
    for (auto* param : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (param))
            if (! r->getParameterID().startsWith ("link"))
                p.setProperty (r->getParameterID(), r->getValue(), nullptr);
    for (int m = 0; m < pmr::numMacros; ++m)
        p.setProperty ("name" + String (m), macroNames[(size_t) m], nullptr);
    return p;
}

void PlugMacroRackProcessor::loadPresetTree (const ValueTree& p)
{
    if (! p.hasType ("PlugMacroRackPreset")) return;
    for (auto* param : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (param))
            if (! r->getParameterID().startsWith ("link") && p.hasProperty (r->getParameterID()))
            {
                r->beginChangeGesture();
                r->setValueNotifyingHost ((float) p.getProperty (r->getParameterID()));
                r->endChangeGesture();
            }
    for (int m = 0; m < pmr::numMacros; ++m)
        macroNames[(size_t) m] = p.getProperty ("name" + String (m), macroNames[(size_t) m]).toString();
}

AudioProcessorEditor* PlugMacroRackProcessor::createEditor() { return new PlugMacroRackEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PlugMacroRackProcessor(); }
