// Original demo of every playing technique, then divisi: one plugin instance playing four-part chords.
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
int main(int, char** a) {
    std::vector<float> out; auto add = [&](const char* name, const std::vector<float>& o) { printf("%6.2f  %s\n", double(out.size())/2/SR, name); out.insert(out.end(), o.begin(), o.end()); };
    const char* who[4] = { "violin", "viola", "cello", "bass" }; const int root[4] = { 69, 62, 50, 38 };
    for (int tech = 0; tech < 5; ++tech) for (int i = 0; i < 4; ++i) {
        const int r = root[i]; std::vector<N> n; std::vector<C> c; float secs = 3.6f; const char* name = "";
        if (tech == 0) { name = "tremolo"; n = {{.05f,2.9f,r,90,Tremolo}}; c = {{0,.25f},{1.9f,1},{3,.35f}}; }
        if (tech == 1) { name = "pizzicato"; secs = 3.2f; const int s[8] = {0,3,7,12,10,7,3,0}; for (int k = 0; k < 8; ++k) n.push_back({.05f+.27f*float(k),.25f,r+s[k],70+7*k,Pizzicato}); }
        if (tech == 2) { name = "spiccato"; secs = 3.0f; const int s[12] = {0,0,3,3,7,7,8,7,5,3,2,0}; for (int k = 0; k < 12; ++k) n.push_back({.05f+.17f*float(k),.12f,r+s[k],k%2 ? 72 : 108,Spiccato}); }
        if (tech == 3) { name = "harmonics"; const int s[3] = {12,19,24}; for (int k = 0; k < 3; ++k) n.push_back({.05f+.95f*float(k),k == 2 ? 1.2f : .9f,r+s[k],80,Harmonic}); }
        if (tech == 4) { name = "fortepiano, then crescendo"; secs = 4.4f; n = {{.05f,3.6f,r,120,FortePiano}}; c = {{0,.2f},{1.7f,.2f},{3.5f,.95f},{3.8f,.6f}}; }
        Engine e; e.p.instrument = i; e.p.reverb = .3f; e.p.gainDb = n[0].art == Pizzicato ? (i < 2 ? 5.f : 1.f) : isShort(n[0].art) ? 2.f : tech == 3 ? (i < 2 ? 8.f : 3.f) : -1.f; e.seed = 31u*uint32_t(i+1)*uint32_t(tech+7); e.prepare(SR);
        char label[64]; snprintf(label, sizeof label, "%s, %s", name, who[i]); add(label, play(e, n, c, secs));
    }
    // --- divisi ---
    const int ch[8][4] = { {74,65,57,38},{74,65,58,34},{74,67,58,31},{73,64,57,33},{77,69,62,38},{81,69,60,41},{79,70,62,31},{74,66,57,38} };
    std::vector<N> n; std::vector<C> c; float t = .1f;
    auto chord = [&](int k, float len, float step, int vel, int art) { for (int i = 0; i < 4; ++i) n.push_back({t,len,ch[k][i],vel,art}); t += step; };
    for (int k = 0; k < 4; ++k) chord(k, 1.95f, 2.0f, 90, Arco);
    for (int r = 0; r < 8; ++r) chord(4+r/4, .2f, .25f, r%4 ? 80 : 112, Spiccato);
    for (int r = 0; r < 4; ++r) chord(r%2 ? 6 : 4, .4f, .5f, 100, Pizzicato);
    const float tr = t; chord(6, 2.4f, 2.45f, 100, Tremolo); const float fp = t; chord(3, 2.9f, 2.95f, 120, FortePiano); const float en = t; chord(7, 3.6f, 5.6f, 85, Arco);
    c = {{0,.25f},{4,.62f},{6,.8f},{8,.4f},{tr-.01f,.35f},{tr+2.3f,.95f},{fp-.01f,.95f},{fp,.2f},{fp+1.2f,.2f},{fp+2.8f,.9f},{en,.62f},{en+1.2f,.5f},{en+3.6f,.05f},{en+4,.05f}};
    Engine e; e.p.divisi = true; e.p.reverb = .38f; e.p.gainDb = 1; e.seed = 90210; e.prepare(SR); add("divisi, one instance, four instruments", play(e, n, c, t));
    printf("%6.2f  end\n", double(out.size())/2/SR); FILE* f = fopen(a[1],"wb"); fwrite(out.data(),4,out.size(),f); fclose(f);
}
