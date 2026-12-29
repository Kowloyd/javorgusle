#include "PluginProcessor.h"
#include "PluginEditor.h"

JavorProcessor::JavorProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "Javor", layout()) {
    loadPreset(0);
    engine.seed = uint32_t(juce::Random::getSystemRandom().nextInt()); }

juce::AudioProcessorValueTreeState::ParameterLayout JavorProcessor::layout() {
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto add = [&](const char* id, const char* name, float lo, float hi, float def) {
        l.add(std::make_unique<AudioParameterFloat>(ParameterID { id, 1 }, name, NormalisableRange<float>(lo, hi), def,
            AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(v, 2); }))); };
    l.add(std::make_unique<AudioParameterChoice>(ParameterID { "instrument", 1 }, "Instrument", StringArray { "Violin", "Viola", "Cello", "Double Bass" }, 0));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID { "articulation", 1 }, "Articulation",
        StringArray { "Arco", "Sul tasto", "Sul ponticello", "Tremolo", "Martele", "Staccato", "Spiccato", "Pizzicato", "Snap pizz", "Col legno", "Harmonics", "Fortepiano", "Glissando" }, 0));
    add("dynamics", "Dynamic range", 0, 1, 0.7f); add("swell", "Swell", 0, 1, 0.5f); add("human", "Humanise", 0, 1, 0.5f);   add("pressure", "Bow pressure", 0, 1, 0.5f);
    add("position", "Bow position", 0, 1, 0.5f); add("attack", "Attack", 0, 1, 0.25f);
    add("release", "Release", 0, 1, 0.3f);     add("glide", "Glide", 0, 1, 0.15f);
    add("vibRate", "Vibrato rate", 3, 8, 5.6f); add("vibDepth", "Vibrato depth", 0, 1, 0.5f);
    add("vibDelay", "Vibrato delay", 0, 1.5f, 0.18f); add("bright", "Brightness", 0, 1, 0.5f);
    add("noise", "Bow noise", 0, 1, 0.3f);     add("body", "Body", 0, 1, 0.8f);
    l.add(std::make_unique<AudioParameterFloat>(ParameterID { "glissTime", 1 }, "Glissando time", NormalisableRange<float>(0.1f, 6.0f, 0.0f, 0.5f), 1.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return String(v, 2) + " s"; })));
    add("reverb", "Reverb", 0, 1, 0.25f);      add("gain", "Output (dB)", -24, 12, 0);
    l.add(std::make_unique<AudioParameterBool>(ParameterID { "legato", 1 }, "Legato", true));
    l.add(std::make_unique<AudioParameterBool>(ParameterID { "divisi", 1 }, "Divisi", false));
    l.add(std::make_unique<AudioParameterBool>(ParameterID { "mpe", 1 }, "MPE", false));
    l.add(std::make_unique<AudioParameterInt>(ParameterID { "bend", 1 }, "Bend range", 1, 24, 2));
    return l;
}

void JavorProcessor::prepareToPlay(double sr, int) { engine.prepare(sr); lastArticulation = -1; }

void JavorProcessor::processBlock(juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    const int total = audio.getNumSamples();
    keyboard.processNextMidiBuffer(midi, 0, total, true);
    if (audio.getNumChannels() < 2) { audio.clear(); return; }

    engine.setDivisi(value("divisi") > 0.5f);
    engine.setInstrument(int(value("instrument")));
    auto& p = engine.p;
    const int art = int(value("articulation"));
    if (art != lastArticulation) { p.articulation = art; lastArticulation = art; }
    p.dynamics = value("dynamics"); p.swell = value("swell"); p.human = value("human"); p.pressure = value("pressure"); p.position = value("position");
    p.attack = value("attack");     p.release = value("release");   p.glide = value("glide"); p.glissTime = value("glissTime");
    p.vibRate = value("vibRate");   p.vibDepth = value("vibDepth"); p.vibDelay = value("vibDelay");
    p.bright = value("bright");     p.noise = value("noise");       p.body = value("body");
    p.reverb = value("reverb");     p.gainDb = value("gain");       p.bendRange = value("bend");
    p.legato = value("legato") > 0.5f; p.mpe = value("mpe") > 0.5f;

    auto* l = audio.getWritePointer(0); auto* r = audio.getWritePointer(1);
    int pos = 0; const int before = p.articulation;
    for (const auto m : midi) {
        const int at = juce::jlimit(pos, total, m.samplePosition);
        engine.render(l + pos, r + pos, at - pos); pos = at;
        if (m.numBytes <= 3) engine.midi(m.data, m.numBytes);
    }
    engine.render(l + pos, r + pos, total - pos);
    midi.clear();
    if (p.articulation != before) { pendingArticulation = p.articulation; triggerAsyncUpdate(); } // keyswitch
}

void JavorProcessor::handleAsyncUpdate() {
    const int a = pendingArticulation.exchange(-1);
    if (a >= 0) if (auto* q = state.getParameter("articulation")) q->setValueNotifyingHost(q->convertTo0to1(float(a)));
}

void JavorProcessor::loadPreset(int index) {
    if (! juce::isPositiveAndBelow(index, presetCount())) return;
    currentPreset = index;
    beforeRandom.clear();
    const auto& preset = javor::presets()[size_t(index)];
    for (auto* base : getParameters()) {
        auto* q = dynamic_cast<juce::RangedAudioParameter*>(base);
        if (q == nullptr || q->paramID == "mpe" || q->paramID == "bend") continue;
        float v = q->getDefaultValue();
        for (auto& x : preset.values) if (q->paramID == x.id) v = q->convertTo0to1(x.value);
        if (v != q->getValue()) q->setValueNotifyingHost(v);
    }
}

void JavorProcessor::setParam(const juce::String& id, float value) {
    if (auto* q = state.getParameter(id)) q->setValueNotifyingHost(q->convertTo0to1(value));
}

void JavorProcessor::randomise(bool keepInstrument) {
    beforeRandom.clear();
    for (auto* q : getParameters()) beforeRandom.push_back(q->getValue());
    auto& rng = juce::Random::getSystemRandom();
    if (! keepInstrument) {
        const int art = rng.nextInt(javor::NumArticulations); const bool divisi = rng.nextBool();
        setParam("instrument", float(rng.nextInt(javor::NumInstruments))); setParam("articulation", float(art));
        setParam("divisi", divisi ? 1.f : 0.f); setParam("legato", rng.nextInt(4) > 0 || art == javor::Glissando ? 1.f : 0.f);
        setParam("gain", javor::randomGain(art, divisi));
    }
    for (auto& x : javor::randomRanges()) setParam(x.id, x.lo+rng.nextFloat()*(x.hi-x.lo));
}

bool JavorProcessor::undoRandom() {
    const auto& all = getParameters(); if (int(beforeRandom.size()) != all.size()) return false;
    for (int i = 0; i < all.size(); ++i) if (all[i]->getValue() != beforeRandom[size_t(i)]) all[i]->setValueNotifyingHost(beforeRandom[size_t(i)]);
    beforeRandom.clear(); return true;
}

void JavorProcessor::getStateInformation(juce::MemoryBlock& d) {
    if (auto xml = state.copyState().createXml()) { xml->setAttribute("preset", currentPreset.load()); copyXmlToBinary(*xml, d); }
}
void JavorProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size)) if (xml->hasTagName(state.state.getType())) {
        currentPreset = juce::jlimit(0, presetCount()-1, xml->getIntAttribute("preset", 0));
        xml->removeAttribute("preset");
        state.replaceState(juce::ValueTree::fromXml(*xml));
    }
}
juce::AudioProcessorEditor* JavorProcessor::createEditor() { return new JavorEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new JavorProcessor(); }
