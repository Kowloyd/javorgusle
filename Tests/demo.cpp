// Original demo: one-note hairpins, automatic swell phrases, then a shaped quartet. Raw stereo float32.
#include "../Source/Engine.h"
#include <cstdio>
#include <functional>
using namespace javor;
constexpr float SR = 48000;
struct N { float t, len; int note, vel, art; }; // seconds
using Curve = std::function<float(float)>;
static std::vector<float> play(int inst, const std::vector<N>& ev, float secs, float rev, uint32_t seed, const Curve& cc1) {
    Engine e; e.p.instrument = inst; e.p.reverb = rev; e.seed = seed; e.prepare(SR);
    std::vector<float> o; float L[32], R[32]; const int total = int(secs*SR);
    for (int t = 0; t < total; t += 32) {
        auto hit = [&](float x) { int s = int(x*SR); return s >= t && s < t+32; };
        if (cc1) { uint8_t m[3] = { 0xB0, 1, uint8_t(std::clamp(cc1(float(t)/SR), 0.f, 1.f)*127) }; e.midi(m,3); }
        for (auto& x : ev) if (hit(x.t)) { e.p.articulation = x.art; uint8_t m[3] = { 0x90, uint8_t(x.note), uint8_t(x.vel) }; e.midi(m,3); }
        for (auto& x : ev) if (hit(x.t+x.len)) { uint8_t m[3] = { 0x80, uint8_t(x.note), 0 }; e.midi(m,3); }
        e.render(L,R,32); for (int i = 0; i < 32; ++i) { o.push_back(L[i]); o.push_back(R[i]); }
    }
    return o;
}
int main(int, char** a) {
    std::vector<float> out; auto add = [&](const std::vector<float>& o) { out.insert(out.end(), o.begin(), o.end()); };
    const int root[4] = { 69, 62, 50, 38 };
    for (int i = 0; i < 4; ++i) // pp < ff > pp on a single note
        add(play(i, {{0.1f,6.0f,root[i],80,0}}, 7.4f, 0.25f, 11u+uint32_t(i)*977u, [](float t) { float u = std::clamp((t-0.1f)/6.0f,0.f,1.f); return u < .55f ? .16f+.84f*std::pow(u/.55f,1.2f) : .08f+.92f*std::pow((1-u)/.45f,1.1f); }));

    struct B { float b, len; int note; bool slur; };
    const std::vector<B> part[4] = {
        { {0,3,69,0},{3,1,74,0},{4,1.5f,77,1},{5.5f,.5f,76,1},{6,2,74,0},{8,1.5f,79,1},{9.5f,.5f,77,1},{10,1,74,1},{11,1,70,0},{12,1,73,1},{13,1,76,1},{14,2,69,0},
          {16,3,81,0},{19,1,79,0},{20,1.5f,77,1},{21.5f,.5f,79,1},{22,1,81,1},{23,1,84,0},{24,1.5f,82,1},{25.5f,.5f,79,1},{26,1,76,1},{27,1,73,0},{28,5,74,0} },
        { {0,2,57,0},{2,2,62,0},{4,3,62,1},{7,1,60,0},{8,2,58,0},{10,2,55,0},{12,2,57,0},{14,2,55,0},{16,2,62,0},{18,1,64,1},{19,1,65,0},{20,2,65,1},{22,1,64,1},{23,1,62,0},{24,2,62,0},{26,1,57,1},{27,1,55,0},{28,5,54,0} },
        { {2,1,53,1},{3,1,57,0},{4,1.5f,58,1},{5.5f,.5f,57,1},{6,2,53,0},{8,1,55,1},{9,1,58,1},{10,2,62,0},{12,1.5f,61,1},{13.5f,.5f,57,1},{14,2,52,0},{16,1,50,1},{17,1,53,1},{18,2,57,0},{20,1.5f,57,1},{21.5f,.5f,58,1},{22,2,60,0},{24,1,58,1},{25,1,55,1},{26,1,52,1},{27,1,49,0},{28,5,50,0} },
        { {0,4,38,0},{4,4,34,0},{8,2,31,0},{10,2,34,0},{12,4,33,0},{16,2,38,1},{18,2,36,0},{20,4,29,0},{24,2,31,0},{26,2,33,0},{28,5,38,0} } };
    // tempo map: 66 bpm that breathes with the phrase and broadens at the end
    std::vector<float> at(3401); for (size_t i = 1; i < at.size(); ++i) { float b = float(i)*0.01f, bpm = 66+5*std::sin(kPi*std::fmod(b,16.f)/16); if (b > 25) bpm -= 7*(b-25); if (b > 28) bpm = 47; at[i] = at[i-1]+0.6f/bpm; }
    auto sec = [&](float b) { return at[size_t(std::clamp(b*100,0.f,3400.f))]; };
    const float pt[][2] = { {0,.30f},{4,.45f},{8.5f,.68f},{12,.50f},{15.5f,.30f},{17,.48f},{22,.86f},{24.3f,.97f},{26,.72f},{28,.46f},{30,.40f},{33,.04f} };
    auto phrase = [&](float b) { for (int i = 1; i < 12; ++i) if (b < pt[i][0]) { float u = (b-pt[i-1][0])/(pt[i][0]-pt[i-1][0]); return pt[i-1][1]+u*(pt[i][1]-pt[i-1][1]); } return 0.04f; };
    const float bal[4] = { .06f,-.10f,-.02f,-.10f }, level[4] = { .95f,.8f,.95f,.75f }, pan[4] = { .28f,.44f,.60f,.72f };
    const float secs = sec(33)+3.5f; std::vector<float> dry(size_t(int(secs*SR)+64)*2), send(dry.size()/2); Rng rg; rg.s = 991;
    for (int i = 0; i < 4; ++i) {
        std::vector<N> ev; for (auto& x : part[i]) { float t = 0.15f+sec(x.b)+0.014f*rg.next()+0.004f*float(i), end = 0.15f+sec(x.b+x.len); ev.push_back({t, end-t+(x.slur ? 0.05f : -0.045f), x.note, 85, 0}); }
        auto o = play(i, ev, secs, 0, 5000u+uint32_t(i)*31337u, [&](float t) { // phrase dynamics plus a small hairpin on every long note
            float b = 0; while (b < 33.9f && sec(b) < t-0.15f) b += 0.02f; float v = phrase(b)+bal[i];
            for (auto& x : part[i]) if (b >= x.b && b < x.b+x.len) { if (x.len >= 1.5f && x.b < 28) v += 0.13f*std::sin(kPi*(b-x.b)/x.len)-0.05f; break; }
            return v; });
        for (size_t k = 0; k+1 < o.size() && k+1 < dry.size(); k += 2) { float g = level[i], l = o[k]*g*std::cos(pan[i]*kPi/2)*1.3f, r = o[k+1]*g*std::sin(pan[i]*kPi/2)*1.3f; dry[k] += l; dry[k+1] += r; send[k/2] += (l+r)*0.5f; }
    }
    Reverb room; room.prepare(SR); for (size_t k = 0; k < send.size(); ++k) { float l, r; room.tick(send[k], l, r); dry[2*k] = 0.46f*dry[2*k]+0.36f*l; dry[2*k+1] = 0.46f*dry[2*k+1]+0.36f*r; }
    add(dry); FILE* f = fopen(a[1],"wb"); fwrite(out.data(),4,out.size(),f); fclose(f);
}
