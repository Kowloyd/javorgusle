// Tiny MIDI player used by the demo renderers
#pragma once
#include "../Source/Engine.h"
#include <cstdio>
using namespace javor;
constexpr float SR = 48000;
struct N { float t, len; int note, vel, art; };
struct C { float t, v; }; // CC1 breakpoints, empty = velocity and automatic swell
static std::vector<float> play(Engine& e, const std::vector<N>& ev, const std::vector<C>& cc, float secs) {
    std::vector<float> o; float L[32], R[32];
    for (int t = 0; t < int(secs*SR); t += 32) {
        auto hit = [&](float x) { int s = int(x*SR); return s >= t && s < t+32; };
        const float now = float(t)/SR;
        for (size_t i = 1; i < cc.size(); ++i) if (now >= cc[i-1].t && now < cc[i].t) { float u = (now-cc[i-1].t)/(cc[i].t-cc[i-1].t); uint8_t m[3] = { 0xB0, 1, uint8_t(127*(cc[i-1].v+u*(cc[i].v-cc[i-1].v))) }; e.midi(m,3); }
        for (auto& x : ev) if (hit(x.t+x.len)) { uint8_t m[3] = { 0x80, uint8_t(x.note), 0 }; e.midi(m,3); }
        for (auto& x : ev) if (hit(x.t)) { e.p.articulation = x.art; uint8_t m[3] = { 0x90, uint8_t(x.note), uint8_t(x.vel) }; e.midi(m,3); }
        e.render(L,R,32); for (int i = 0; i < 32; ++i) { o.push_back(L[i]); o.push_back(R[i]); }
    }
    return o;
}
