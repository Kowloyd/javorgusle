#include "../Source/PluginProcessor.h"
#include <cstdio>
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
static int fails = 0;
static void check(bool ok, const char* n) { std::printf("%s  %s\n", ok ? "PASS" : "FAIL", n); fails += ! ok; }
static std::vector<float> values(JavorProcessor& p) { std::vector<float> v; for (auto* q : p.getParameters()) v.push_back(q->getValue()); return v; }
static bool same(const std::vector<float>& a, const std::vector<float>& b) { for (size_t i = 0; i < a.size(); ++i) if (std::abs(a[i]-b[i]) > 1e-4f) return false; return a.size() == b.size(); }
int main() {
    juce::ScopedJuceInitialiser_GUI gui; std::unique_ptr<juce::AudioProcessor> owner(createPluginFilter()); auto& p = dynamic_cast<JavorProcessor&>(*owner);
    auto raw = [&](const char* id) { return p.state.getRawParameterValue(id)->load(); };
    p.setPlayConfigDetails(0, 2, 48000, 512); p.prepareToPlay(48000, 512);
    juce::AudioBuffer<float> audio(2, 512); bool ok = true, sound = true, loud = false;
    auto playNote = [&] { float peak = 0; for (int b = 0; b < 40; ++b) { juce::MidiBuffer m; if (b == 0) for (int n : { 38, 57, 65, 74 }) m.addEvent(juce::MidiMessage::noteOn(1, n, 0.8f), 0);
            if (b == 30) m.addEvent(juce::MidiMessage::allNotesOff(1), 0); audio.clear(); p.processBlock(audio, m); peak = juce::jmax(peak, audio.getMagnitude(0, 512)); } return peak; };
    for (int i = 0; i < JavorProcessor::presetCount(); ++i) { p.loadPreset(i); ok &= p.presetIndex() == i; for (auto& x : javor::presets()[size_t(i)].values) ok &= std::abs(raw(x.id)-x.value) < 0.02f; const float k = playNote(); sound &= k > 0.01f; loud |= ! (k <= 1.0f); }
    check(ok, "every preset sets its values"); check(sound && ! loud, "every preset sounds and stays below 0 dBFS");
    p.loadPreset(3); const auto before = values(p); p.randomise(true); const auto kept = values(p);
    check(! same(before, kept), "Random changes the sound"); check(raw("instrument") == 2 && raw("articulation") == 0 && raw("divisi") == 0, "Keep instr. keeps instrument and technique");
    check(p.undoRandom() && same(before, values(p)) && ! p.undoRandom(), "Undo restores the sound exactly");
    p.state.getParameter("mpe")->setValueNotifyingHost(1); bool inside = true, arts[javor::NumArticulations] {}; sound = true; loud = false;
    for (int i = 0; i < 300; ++i) { p.randomise(false); arts[int(raw("articulation"))] = true; for (auto& x : javor::randomRanges()) inside &= raw(x.id) >= x.lo-0.01f && raw(x.id) <= x.hi+0.01f; const float k = playNote(); sound &= k > 0.003f; loud |= ! (k <= 1.0f); }
    bool all = true; for (bool x : arts) all &= x;
    check(inside && all, "300 random sounds stay in range and reach every technique"); check(sound && ! loud, "every random sound is audible and below 0 dBFS"); check(raw("mpe") == 1, "Random leaves MPE alone");
    juce::MemoryBlock saved; p.getStateInformation(saved); const auto now = values(p); const int preset = p.presetIndex(); p.loadPreset(7); p.setStateInformation(saved.getData(), int(saved.getSize()));
    check(same(now, values(p)) && p.presetIndex() == preset, "a saved project brings everything back");
    return fails != 0;
}
