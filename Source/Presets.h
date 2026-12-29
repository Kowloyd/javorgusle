// Factory presets. Anything not listed goes back to its default; MPE and bend range are left alone.
#pragma once
#include "Engine.h"
#include <cstring>
#include <vector>

namespace javor {
struct PresetValue { const char* id; float value; };
struct Preset { const char* name; std::vector<PresetValue> values; }; // UTF-8 names

inline const std::vector<Preset>& presets() {
    static const std::vector<Preset> list = {
        { "Solo violina",            { {"reverb",.28f},{"swell",.6f},{"vibDepth",.55f},{"gain",-1} } },
        { "Intimna violina",         { {"articulation",Tasto},{"attack",.4f},{"bright",.38f},{"noise",.45f},{"vibDepth",.35f},{"vibRate",5.0f},{"reverb",.18f} } },
        { "Topla viola",             { {"instrument",Viola},{"bright",.40f},{"position",.40f},{"body",.95f},{"swell",.6f},{"vibRate",5.2f},{"attack",.32f},{"reverb",.28f} } },
        { "Pjevno \xC4\x8D" "elo",   { {"instrument",Cello},{"swell",.7f},{"vibDepth",.6f},{"vibRate",5.2f},{"glide",.25f},{"body",.9f},{"release",.4f},{"reverb",.32f},{"gain",-1} } },
        { "Duboki kontrabas",        { {"instrument",Bass},{"bright",.45f},{"body",1},{"vibDepth",.25f},{"attack",.3f},{"reverb",.15f},{"gain",-1.5f} } },
        { "Guslarski zvuk",          { {"instrument",Viola},{"pressure",.8f},{"position",.72f},{"bright",.62f},{"noise",.75f},{"vibDepth",.12f},{"swell",.2f},{"glide",.35f},{"dynamics",.4f},{"body",.6f},{"attack",.15f},{"reverb",.08f},{"gain",-2} } },
        { "Topli kvartet",           { {"divisi",1},{"bright",.42f},{"attack",.35f},{"swell",.65f},{"release",.4f},{"human",.65f},{"reverb",.38f},{"gain",-3.5f} } },
        { "Filmski tremolo",         { {"divisi",1},{"articulation",Tremolo},{"dynamics",.85f},{"bright",.55f},{"release",.45f},{"human",.7f},{"reverb",.5f},{"gain",1.5f} } },
        { "Kvartet pizzicato",       { {"divisi",1},{"articulation",Pizzicato},{"human",.6f},{"release",.3f},{"reverb",.35f},{"gain",3} } },
        { "Ritmi\xC4\x8Dni spiccato",{ {"divisi",1},{"articulation",Spiccato},{"dynamics",.6f},{"bright",.55f},{"reverb",.25f},{"gain",-2} } },
        { "Dramati\xC4\x8Dni fp",    { {"divisi",1},{"articulation",FortePiano},{"dynamics",.8f},{"pressure",.65f},{"bright",.55f},{"reverb",.42f} } },
        { "Glissando kvartet",       { {"divisi",1},{"articulation",Glissando},{"glissTime",2.5f},{"reverb",.42f},{"gain",-1.5f} } },
        { "Ledeni fla\xC5\xBEoleti", { {"divisi",1},{"articulation",Harmonic},{"attack",.45f},{"release",.6f},{"noise",.45f},{"reverb",.6f},{"gain",-3} } },
        { "Napeti ponticello",       { {"divisi",1},{"articulation",Ponticello},{"pressure",.4f},{"noise",.6f},{"vibDepth",.1f},{"swell",.8f},{"reverb",.4f},{"gain",-6} } },
        { "Jazz bas",                { {"instrument",Bass},{"articulation",Pizzicato},{"release",.38f},{"bright",.55f},{"body",1},{"reverb",.08f},{"gain",4} } },
    };
    return list;
}

// Limits for the Random button: wide enough to surprise, narrow enough to stay playable
struct RandomRange { const char* id; float lo, hi; };
inline const std::vector<RandomRange>& randomRanges() {
    static const std::vector<RandomRange> list = {
        {"dynamics",.40f,.95f},{"swell",0,1},{"human",.2f,.9f},{"pressure",.15f,.9f},{"position",.1f,.9f},{"attack",.05f,.6f},{"release",.15f,.65f},
        {"glide",.05f,.5f},{"glissTime",.3f,4},{"vibRate",4.3f,6.8f},{"vibDepth",0,.8f},{"vibDelay",0,.6f},{"bright",.25f,.75f},{"noise",.1f,.7f},{"body",.6f,1},{"reverb",.05f,.55f} };
    return list;
}
inline float randomGain(int articulation, bool divisi) { // keeps random sounds at a similar loudness
    return (isPlucked(articulation) ? 3.f : 0.f)-(divisi && !isPlucked(articulation) ? 4.f : 0.f);
}

// Same ids for code that runs without the plugin (demo and tests)
inline void applyPreset(Engine& e, const Preset& preset) {
    Params n; n.mpe = e.p.mpe; n.bendRange = e.p.bendRange; int instrument = 0; bool divisi = false;
    for (auto& v : preset.values) {
        auto is = [&](const char* s) { return std::strcmp(v.id, s) == 0; };
        if (is("instrument")) instrument = int(v.value); else if (is("articulation")) n.articulation = int(v.value);
        else if (is("divisi")) divisi = v.value > 0.5f; else if (is("legato")) n.legato = v.value > 0.5f;
        else if (is("gain")) n.gainDb = v.value;
        else {
            struct F { const char* id; float* f; };
            const F f[] = { {"dynamics",&n.dynamics},{"swell",&n.swell},{"human",&n.human},{"pressure",&n.pressure},{"position",&n.position},{"attack",&n.attack},{"release",&n.release},
                {"glide",&n.glide},{"glissTime",&n.glissTime},{"vibRate",&n.vibRate},{"vibDepth",&n.vibDepth},{"vibDelay",&n.vibDelay},{"bright",&n.bright},{"noise",&n.noise},{"body",&n.body},{"reverb",&n.reverb} };
            bool found = false; for (auto& x : f) if (is(x.id)) { *x.f = v.value; found = true; }
            if (!found) std::abort(); // misspelt id
        }
    }
    e.allOff(true); n.instrument = instrument; n.divisi = divisi; e.p = n;
}
} // namespace javor
