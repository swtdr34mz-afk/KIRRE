/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (KIRRE) */
#include "PluginProcessor.h"
#include "SwtdPresets.h"
#include "PluginEditor.h"
#include "SwtdWelcome.h"
#include <cmath>
#include <mutex>
#include "SwtdFolder.h"
#include "../common/SwtdReachXml.h"
#include "../dsp/EnvReach.h"

/* the ENV AMOUNT knobs: a project or a preset from before their longer reach is converted when it is read */
static bool isEnvAmount(const juce::String &id) { return id == "f1_env" || id == "f2_env"; }

/* ------------------------------------------------------------------------------- parameters --- */
juce::String krValueText(int i, float v)
{
    char t[48];
    kr_value_text(i, v, t, (int)sizeof t);
    return juce::String(t);
}

/* (settings of the instrument, not of the sound: a new program keeps them) */
static bool instrumentParam(int i) { return i >= P_INSTRUMENT; }

juce::AudioProcessorValueTreeState::ParameterLayout KrProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    std::vector<float> def((size_t)KR_NPARAM);
    kr_preset_values(0, def.data());          /* (the defaults: INIT - a reset knob goes to INIT's value, effects off) */
    for (int i = 0; i < KR_NPARAM; i++) {
        const kr_param_t *d = kr_param_info(i);
        juce::ParameterID id{ d->id, 1 };
        float dv = instrumentParam(i) ? d->def : def[(size_t)i];
        if (d->kind == PK_CHOICE || d->kind == PK_SWITCH) {
            juce::StringArray ch;
            for (int k = 0; k < d->count; k++) ch.add(d->choice[k]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d->name, ch, (int)std::lround(dv)));
        } else {
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                id, d->name, juce::NormalisableRange<float>(0.0f, 1.0f), dv,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return krValueText(i, v); })));
        }
    }
    /* VCM (not part of a sound: the instrument's own voice cards, for every sound; 0 = off) */
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ "vcm", 1 }, "VCM", juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 0.0f,
                                                           juce::AudioParameterFloatAttributes().withLabel("%")));
    return layout;
}

KrProcessor::KrProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "KIRRE", createLayout())
{
    for (int i = 0; i < KR_NPARAM; i++) {
        params.push_back(apvts.getParameter(paramId(i)));
        raw.push_back(apvts.getRawParameterValue(paramId(i)));
        sent[i] = -1.0f;
    }
    for (auto &l : lfoShown) l.store(0);
    for (auto &k : keyDown) k.store(false);
    { static std::once_flag once; std::call_once(once, [] { kr_tables_init(); }); }
    engine = kr_new(44100.0f);
    uiScale.store(lastScale());
    uiPalette.store(lastPalette());
    keepLegacyBank();
    loadUserPresets();
    loadPatch(1);   /* (a new instance opens with the first patch after INIT) */
}

static juce::File settingsFile()
{
    return swtd::folder::of("KIRRE").getChildFile("settings.xml");
}
float KrProcessor::lastScale()
{
    if (auto xml = juce::XmlDocument::parse(settingsFile())) if (xml->getDoubleAttribute("uiScale", 0.0) > 0.0) return (float)juce::jlimit(0.25, 1.2, xml->getDoubleAttribute("uiScale"));
    return 0.0f;   /* (0: never set - the editor then takes 70 % of the screen at most) */
}
int KrProcessor::lastPalette()
{
    if (auto xml = juce::XmlDocument::parse(settingsFile())) return juce::jlimit(0, 1, xml->getIntAttribute("uiPalette", 0));
    return 0;
}
void KrProcessor::rememberUi(float s, int palette)
{
    juce::XmlElement xml("KIRRESETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile())) xml = *old;
    if (s > 0.0f) xml.setAttribute("uiScale", (double)juce::jlimit(0.25f, 1.2f, s));
    xml.setAttribute("uiPalette", palette);
    settingsFile().getParentDirectory().createDirectory();
    xml.writeTo(settingsFile());
}

KrProcessor::~KrProcessor() { kr_free(engine); }

bool KrProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void KrProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const juce::ScopedLock sl(stateLock);
    scratch.assign((size_t)juce::jmax(samplesPerBlock, 4096), 0.0f);
    kr_set_rate(engine, (float)sampleRate);
    for (int i = 0; i < KR_NPARAM; i++) sent[i] = -1.0f;
    sendParams(true);
    std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
}

void KrProcessor::sendParams(bool all)
{
    for (int i = 0; i < KR_NPARAM; i++) {
        float v = raw[(size_t)i]->load();
        if (all || v != sent[i]) { kr_param(engine, i, v); sent[i] = v; }
    }
}

void KrProcessor::setValue(int i, float v)
{
    auto *p = params[(size_t)i];
    p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(0.0f, kr_param_max(i), v)));
}

void KrProcessor::uiNote(int note, float vel)
{
    const juce::SpinLock::ScopedLockType sl(uiLock);
    if (uiEvents.size() < 128) uiEvents.push_back({ 0, note, vel });
}
void KrProcessor::uiWheel(float v)
{
    const juce::SpinLock::ScopedLockType sl(uiLock);
    if (uiEvents.size() < 128) uiEvents.push_back({ 1, 0, v });
}
void KrProcessor::uiBend(float v)
{
    const juce::SpinLock::ScopedLockType sl(uiLock);
    if (uiEvents.size() < 128) uiEvents.push_back({ 2, 0, v });
}

/* ------------------------------------------------------------------------------------ MIDI --- */
void KrProcessor::handleMidi(const juce::MidiMessage &m)
{
    /* a learned CC comes first (the fixed CCs below skip it); an MPE note's own CCs stay the note's */
    if (midiLearn.handle(m, *this, false))
        return;
    /* MPE on: channel 1 speaks for all (the master), 2..16 each for its own note - its bend, pressure, slide (CC 74) */
    const int chn = m.getChannel();
    const int ch = chn;
    /* MPE switches itself on: the controller's MPE message (RPN 6 on channel 1), or notes held on two member
       channels (2..16) at once */
    if (ch >= 1 && ch <= 16) {
        if (m.isController()) {
            const int c = m.getControllerNumber(), v = m.getControllerValue();
            if (c == 101) mpeRpn[ch][0] = v;
            else if (c == 100) mpeRpn[ch][1] = v;
            else if (c == 6 && ch == 1 && mpeRpn[1][0] == 0 && mpeRpn[1][1] == 6) mpeAuto = v > 0;
        } else if (ch >= 2 && m.isNoteOn()) {
            for (int c = 2; c <= 16; c++) if (c != ch && mpeHeld[c] > 0) mpeAuto = true;
            mpeHeld[ch]++;
        } else if (ch >= 2 && m.isNoteOff() && mpeHeld[ch] > 0) mpeHeld[ch]--;
    }
    const bool member = (value(P_MPE) > 0.5f || mpeAuto) && chn >= 2;
    if (m.isNoteOn()) { kr_note_on_ch(engine, chn, m.getNoteNumber(), m.getFloatVelocity()); keyDown[m.getNoteNumber() & 127].store(true); midiActivity.store(1); }
    else if (m.isNoteOff()) { kr_note_off_any(engine, chn, m.getNoteNumber(), value(P_MPE) > 0.5f || mpeAuto); keyDown[m.getNoteNumber() & 127].store(false); }
    else if (m.isPitchWheel()) {
        float b = (float)(m.getPitchWheelValue() - 8192) / 8192.0f;
        if (member) { static const float RANGE[3] = { 12.0f, 24.0f, 48.0f }; kr_ch_bend(engine, chn, b * RANGE[juce::jlimit(0, 2, (value(P_MPE) > 0.5f ? (int)std::lround(value(P_MPE_RANGE)) : 2))]); }
        else { kr_bend(engine, b); bendShown.store(b); }
    }
    else if (m.isChannelPressure()) {
        float p = (float)m.getChannelPressureValue() / 127.0f;
        if (member) kr_ch_pressure(engine, chn, p); else { kr_pressure(engine, p); pressShown.store(p); }
    }
    else if (m.isController()) {
        int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (cc == 74 && member) kr_ch_slide(engine, chn, mpeSlide.map((float)v / 127.0f));
        else if (cc == 1) { kr_modwheel(engine, (float)v / 127.0f); wheelShown.store((float)v / 127.0f); }
        else if (cc == 64) kr_sustain(engine, v >= 64);
        else if (cc == 74) kr_brightness(engine, (float)v / 127.0f);   /* (moves the cutoffs around their knobs: never holds them) */
        else if (cc == 121) kr_sustain(engine, 0);   /* (all controllers back: the pedal is up) */
        else if (cc == 120 || cc == 123) { kr_all_off(engine); for (auto &k : keyDown) k.store(false); }
    } else if (m.isAllNotesOff()) kr_all_off(engine);
}

void KrProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const juce::ScopedTryLock sl(stateLock);
    int n = buffer.getNumSamples();
    if (!sl.isLocked()) { buffer.clear(); return; }
    sendParams(false);
    if (panicRequest.exchange(0)) { kr_all_off(engine); for (auto &k : keyDown) k.store(false); }
    if (auto *vcmp = apvts.getRawParameterValue("vcm")) kr_vcm(engine, vcmp->load() / 100.0f);   /* (VCM) */
    /* the host's tempo and place (the arpeggio, the synced LFO and delay) */
    double bpm = 0, ppq = 0; bool playing = false;
    if (auto *ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) ppq = *q;
            playing = pos->getIsPlaying();
        }
    hostBpm = bpm;
    kr_transport(engine, bpm, ppq, playing ? 1 : 0);
    {
        const juce::SpinLock::ScopedTryLockType ul(uiLock);
        if (ul.isLocked()) {
            for (auto &e : uiEvents) {
                if (e.type == 0) {
                    if (e.v > 0) { kr_note_on(engine, e.a, e.v); keyDown[e.a & 127].store(true); }
                    else { kr_note_off(engine, e.a); keyDown[e.a & 127].store(false); }
                } else if (e.type == 1) { kr_modwheel(engine, e.v); wheelShown.store(e.v); }
                else { kr_bend(engine, e.v); bendShown.store(e.v); }
            }
            uiEvents.clear();
        }
    }
    float *l = buffer.getWritePointer(0);
    float *r = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    if (!r) { if (scratch.size() < (size_t)n) scratch.resize((size_t)n); r = scratch.data(); }
    int pos = 0;
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > pos) { kr_render(engine, l + pos, r + pos, at - pos); pos = at; }
        handleMidi(meta.getMessage());
    }
    if (pos < n) kr_render(engine, l + pos, r + pos, n - pos);
    if (buffer.getNumChannels() == 1) for (int i = 0; i < n; i++) l[i] = 0.5f * (l[i] + r[i]);
    for (int c = 2; c < buffer.getNumChannels(); c++) buffer.clear(c, 0, n);
    meter.store(kr_level(engine));
    voices.store(kr_active(engine));
    overload.store(kr_overload(engine));
    arpStep.store(kr_arp_step(engine));
    for (int k = 0; k < 3; k++) lfoShown[k].store(kr_lfo_now(engine, k));
}

/* -------------------------------------------------------------------------------- programs --- */
void KrProcessor::programValues(int index, std::vector<float> &v)
{
    v.resize((size_t)KR_NPARAM);
    if (index < KR_NPRESETS) kr_preset_values(index, v.data());
    else if (index - KR_NPRESETS < (int)userPresets.size()) v = userPresets[(size_t)(index - KR_NPRESETS)].v;
    else kr_preset_values(0, v.data());
}

void KrProcessor::setCurrentProgram(int index)
{
    /* from the host: the program it already shows is no change (it echoes its own value back, after a state too) */
    if (index < 0 || index >= KR_NPRESETS || index == getCurrentProgram()) return;
    loadPatch(index);
}

juce::String KrProcessor::patchName(int index) const
{
    if (index >= 0 && index < KR_NPRESETS) return KR_PRESETS[index].name;
    if (index >= KR_NPRESETS && index < numPatches()) return userPresets[(size_t)(index - KR_NPRESETS)].name;
    return {};
}

void KrProcessor::loadPatch(int index)
{
    if (index < 0 || index >= numPatches()) return;
    program = index;
    if (index < KR_NPRESETS) hostProgram = index;
    comparing = false;
    std::vector<float> v;
    programValues(index, v);
    for (int i = 0; i < KR_NPARAM; i++) {
        if (instrumentParam(i)) continue;
        auto *p = params[(size_t)i];
        p->setValueNotifyingHost(p->convertTo0to1(v[(size_t)i]));
    }
    snapshotStored();
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

void KrProcessor::snapshotStored()
{
    stored.resize((size_t)KR_NPARAM);
    for (int i = 0; i < KR_NPARAM; i++) stored[(size_t)i] = value(i);
}

bool KrProcessor::edited() const
{
    if (stored.size() != (size_t)KR_NPARAM) return false;
    for (int i = 0; i < P_INSTRUMENT; i++) if (std::abs(value(i) - stored[(size_t)i]) > 1e-4f) return true;
    return false;
}

void KrProcessor::toggleCompare()
{
    if (!comparing) {
        edits.resize((size_t)KR_NPARAM);
        for (int i = 0; i < KR_NPARAM; i++) edits[(size_t)i] = value(i);
        for (int i = 0; i < P_INSTRUMENT; i++) setValue(i, stored[(size_t)i]);
        comparing = true;
    } else {
        for (int i = 0; i < P_INSTRUMENT; i++) setValue(i, edits[(size_t)i]);
        comparing = false;
    }
}

const juce::String KrProcessor::getProgramName(int index)
{
    if (index >= 0 && index < KR_NPRESETS) return KR_PRESETS[index].name;
    return {};
}

juce::File KrProcessor::presetFolder()
{
    return swtd::folder::of("KIRRE").getChildFile("Patches");
}

/* the factory is now the INIT PATCH and three SIGNATURE sounds; a player who had the plugin before keeps the old bank,
 * written once as their own into the Legacy folder (new players start without it). Their own are never touched. */
void KrProcessor::keepLegacyBank()
{
    bool usedBefore = settingsFile().existsAsFile() || presetFolder().getParentDirectory().isDirectory();
    if (!welcome::firstRun("KIRRE", usedBefore))
        return;
    auto folder = presetFolder().getChildFile("Legacy");
    if (!folder.createDirectory())
        return;
    std::vector<float> v((size_t)KR_NPARAM);
    for (int k = 0; k < KR_NLEGACY; k++) {
        kr_legacy_values(k, v.data());
        juce::XmlElement xml("KIRREPATCH");
        xml.setAttribute("name", juce::String(KR_LEGACY[k].name));
        xml.setAttribute("version", 1);
        swtd::reach::mark(xml);
        for (int i = 0; i < P_INSTRUMENT; i++) xml.setAttribute(kr_param_info(i)->id, (double)v[(size_t)i]);
        auto f = folder.getChildFile(juce::String(k + 1).paddedLeft('0', 3) + " " + juce::File::createLegalFileName(KR_LEGACY[k].name) + ".kirre");
        if (!f.existsAsFile())
            xml.writeTo(f);
    }
}

void KrProcessor::loadUserPresets()
{
    userPresets.clear();
    userCategories.clear();
    /* every subfolder is a category (Bass, Pads ...); loose files first, the old bank (Legacy) last */
    auto files = swtd::presets::files(presetFolder(), "*.kirre");
    std::vector<float> def((size_t)KR_NPARAM);
    kr_preset_values(0, def.data());
    for (auto &f : files)
        if (auto xml = swtd::reach::upgraded(juce::XmlDocument::parse(f), ENV_REACH, isEnvAmount)) {
            if (!xml->hasTagName("KIRREPATCH")) continue;
            UserPreset u;
            u.name = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
            u.v.resize((size_t)KR_NPARAM);
            /* (by the parameters' ids: a later version's new parameters take INIT's values) */
            for (int i = 0; i < KR_NPARAM; i++)
                u.v[(size_t)i] = juce::jlimit(0.0f, kr_param_max(i), (float)xml->getDoubleAttribute(kr_param_info(i)->id, def[(size_t)i]));
            userPresets.push_back(std::move(u));
            userCategories.push_back(swtd::presets::categoryOf(f, presetFolder()));
        }
}

int KrProcessor::savePreset(const juce::String &name)
{
    auto clean = name.trim().substring(0, 16);
    if (clean.isEmpty()) return -1;
    juce::XmlElement xml("KIRREPATCH");
    xml.setAttribute("name", clean);
    xml.setAttribute("version", 1);
    swtd::reach::mark(xml);
    for (int i = 0; i < P_INSTRUMENT; i++) xml.setAttribute(kr_param_info(i)->id, (double)value(i));
    auto folder = presetFolder();
    folder.createDirectory();
    if (!xml.writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".kirre"))) return -1;
    loadUserPresets();
    for (size_t i = 0; i < userPresets.size(); i++)
        if (userPresets[i].name == clean) {
            program = KR_NPRESETS + (int)i;
            comparing = false;
            snapshotStored();
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

/* ----------------------------------------------------------------------------------- state --- */
void KrProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto state = apvts.copyState();
    mpeSlide.save(state);
    midiLearn.save(state, *this);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    xml->setAttribute("program", program);
    xml->setAttribute("hostProgram", hostProgram);
    xml->setAttribute("patchName", patchName(program));
    if (uiScale.load() > 0.0f) xml->setAttribute("uiScale", (double)uiScale.load());
    xml->setAttribute("uiPalette", uiPalette.load());
    swtd::reach::mark(*xml);
    copyXmlToBinary(*xml, dest);
}

void KrProcessor::setStateInformation(const void *data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(swtd::reach::upgraded(getXmlFromBinary(data, size), ENV_REACH, isEnvAmount));
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;
    program = juce::jlimit(0, numPatches() - 1, xml->getIntAttribute("program", 1));
    hostProgram = juce::jlimit(0, KR_NPRESETS - 1, xml->getIntAttribute("hostProgram", program < KR_NPRESETS ? program : 1));
    if (program < KR_NPRESETS) hostProgram = program;
    /* a user patch: found by its name (the folder may have changed since) */
    auto savedName = xml->getStringAttribute("patchName");
    if (savedName.isNotEmpty() && xml->getIntAttribute("program", 1) >= KR_NPRESETS) {
        program = juce::jlimit(0, numPatches() - 1, xml->getIntAttribute("program", 1));
        if (patchName(program) != savedName)
            for (int i = KR_NPRESETS; i < numPatches(); i++)
                if (patchName(i) == savedName) { program = i; break; }
    }
    uiScale.store(xml->getDoubleAttribute("uiScale", 0.0) > 0.0 ? (float)juce::jlimit(0.25, 1.2, xml->getDoubleAttribute("uiScale")) : lastScale());
    uiPalette.store(juce::jlimit(0, 1, xml->getIntAttribute("uiPalette", lastPalette())));
    auto mlState = juce::ValueTree::fromXml(*xml);
    mpeSlide.load(mlState);
    midiLearn.load(mlState, *this);
    apvts.replaceState(mlState);
    comparing = false;
    std::vector<float> v;
    programValues(program, v);
    stored = v;
}

namespace { struct UiKeep {
    juce::SharedResourcePointer<kr_ui::UiResources> r0;
};

} // namespace

juce::AudioProcessorEditor *KrProcessor::createEditor() {
    /* the drawn panel (knobs, keys, textures) kept while the plugin is loaded, not only while a window is open:
       closing and opening the editor draws nothing again (freed with this instance, on the message thread) */
    if (!uiKeep) uiKeep = std::make_shared<UiKeep>(); return new KrEditor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new KrProcessor(); }
