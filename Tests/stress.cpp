// Random MIDI and parameter fuzzing, MPE behaviour, hanging notes, CPU cost
#include "../Source/Engine.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace javor;
static int fails = 0;
static void check(bool ok, const char* n) { printf("%s  %s\n", ok ? "PASS" : "FAIL", n); fails += !ok; }
static void send(Engine& e, int s, int a, int b) { uint8_t m[3] = { uint8_t(s), uint8_t(a), uint8_t(b) }; e.midi(m, 3); }
int main() {
    float L[512], R[512]; bool finite = true; float peak = 0; srand(7);
    auto u = [] { return float(rand())/float(RAND_MAX); };
    for (double sr : { 44100., 48000., 96000., 192000. }) {
        Engine e; e.prepare(sr);
        for (int i = 0; i < 6000; ++i) {
            if (rand()%60 == 0) { e.setInstrument(rand()%4); e.setDivisi(rand()&1); }
            if (rand()%8 == 0) { auto& p = e.p; p.articulation = rand()%NumArticulations; p.dynamics = u(); p.pressure = u(); p.position = u(); p.attack = u(); p.release = u();
                p.bright = u(); p.glissTime = 3*u(); p.noise = u(); p.vibDepth = u(); p.vibRate = 3+5*u(); p.reverb = u(); p.body = u(); p.legato = rand()&1; p.mpe = rand()&1; }
            for (int k = rand()%4; k--;) { int ch = rand()%4, t = rand()%7;
                if (t < 3) send(e, 0x90|ch, rand()%128, rand()%128); else if (t < 5) send(e, 0x80|ch, rand()%128, 0);
                else if (t == 5) send(e, 0xE0|ch, rand()%128, rand()%128); else send(e, 0xB0|ch, (int[]){1,11,74,64,21}[rand()%5], rand()%128); }
            int n = 1+rand()%256; e.render(L, R, n);
            for (int j = 0; j < n; ++j) { finite &= std::isfinite(L[j]) && std::isfinite(R[j]); peak = std::max(peak, std::max(std::abs(L[j]), std::abs(R[j]))); }
        }
        for (int c = 0; c < 16; ++c) { send(e, 0xB0|c, 64, 0); send(e, 0xB0|c, 123, 0); }
        e.p.release = 0.3f; for (int i = 0; i < int(12*sr/512); ++i) e.render(L, R, 512);
        check(e.activeVoices() == 0, "all voices end after release");
    }
    check(finite, "output always finite"); check(peak <= 1.0f, "output never above 0 dBFS");
    { Engine e; e.prepare(48000); send(e,0x90,60,100); send(e,0x90,64,100); e.render(L,R,512); check(e.activeVoices() == 1, "legato uses one string");
      Engine f; f.p.legato = false; f.prepare(48000); send(f,0x90,60,100); send(f,0x90,64,100); f.render(L,R,512); check(f.activeVoices() == 2, "poly mode uses two strings");
      Engine g; g.p.mpe = true; g.prepare(48000); send(g,0x91,60,100); send(g,0x92,60,100); g.render(L,R,512); check(g.activeVoices() == 2, "MPE same note on two channels");
      Engine k; k.prepare(48000); send(k,0x90,kFirstKeyswitch+7,100); k.render(L,R,64); check(k.p.articulation == Pizzicato && k.activeVoices() == 0, "keyswitch selects articulation silently"); }
    { auto chord = [&](std::vector<int> notes, std::vector<int> want, int gap, const char* name) {
          Engine d; d.p.divisi = true; d.prepare(48000); for (int n : notes) { send(d,0x90,n,100); if (gap) d.render(L,R,gap); }
          d.render(L,R,512); bool ok = true; for (size_t i = 0; i < notes.size(); ++i) ok &= d.instrumentFor(notes[i]) == want[i]; check(ok, name); return d; };
      chord({76,67,60,48}, {Violin,Viola,Cello,Bass}, 0, "divisi: open chord, one instrument per voice");
      chord({38,53,62,74}, {Bass,Cello,Viola,Violin}, 300, "divisi: rolled chord from the bottom");
      chord({72,67,64,60}, {Violin,Viola,Cello,Bass}, 300, "divisi: close chord");
      chord({81}, {Violin}, 0, "divisi: single high note"); chord({31}, {Bass}, 0, "divisi: single low note");
      Engine d = chord({74,62,53,38}, {Violin,Viola,Cello,Bass}, 0, "divisi: before voice change");
      for (int i = 0; i < 20; ++i) d.render(L,R,512);
      send(d,0x80,62,0); send(d,0x90,64,100); d.render(L,R,512);
      check(d.instrumentFor(64) == Viola && d.instrumentFor(74) == Violin, "divisi: moving inner voice stays with the viola"); }
    { auto run = [&](Engine& g, float secs) { for (int i = 0; i < int(secs*48000/480); ++i) g.render(L,R,480); };
      Engine g; g.p.articulation = Glissando; g.p.glissTime = 2; g.p.vibDepth = 0; g.prepare(48000); send(g,0x90,60,100); run(g,0.5f); send(g,0x90,72,100);
      run(g,0.5f); const float a = g.pitchFor(Violin); run(g,0.5f); const float b = g.pitchFor(Violin); run(g,0.5f); const float c = g.pitchFor(Violin); run(g,0.6f);
      check(std::abs(a-63) < 0.4f && std::abs(b-66) < 0.2f && std::abs(c-69) < 0.4f && g.pitchFor(Violin) == 72, "glissando: even speed and exact time"); check(g.activeVoices() == 1, "glissando: one string");
      for (int gap : { 0, 480 }) { Engine d; d.p.divisi = true; d.p.articulation = Glissando; d.p.glissTime = 1; d.prepare(48000);
          const int x[4] = { 74,65,57,38 }, y[4] = { 81,72,53,43 }; for (int n : x) send(d,0x90,n,100); run(d,0.5f);
          for (int k : { 2, 0, 3, 1 }) { send(d,0x90,y[k],100); if (gap) d.render(L,R,gap); }
          for (int n : x) send(d,0x80,n,0);
          run(d,1.4f);
          check(d.pitchFor(Violin) == 81 && d.pitchFor(Viola) == 72 && d.pitchFor(Cello) == 53 && d.pitchFor(Bass) == 43 && d.activeVoices() == 4, gap ? "divisi glissando: rolled target chord" : "divisi glissando: every player reaches its note");
          for (int n : y) send(d,0x80,n,0);
          run(d,8); check(d.activeVoices() == 0, "divisi glissando: no hanging notes"); }
      Engine d; d.p.divisi = true; d.p.articulation = Glissando; d.prepare(48000); for (int n : { 74,62,53,38 }) send(d,0x90,n,100); run(d,0.5f); send(d,0x90,79,100); run(d,1.3f);
      check(d.pitchFor(Violin) == 79 && d.pitchFor(Viola) == 62 && d.pitchFor(Bass) == 38, "divisi glissando: single voice slides, others hold"); }
    for (int voices : { 1, 12 }) { Engine e; e.p.legato = false; e.prepare(48000); for (int i = 0; i < voices; ++i) send(e,0x90,55+i*2,100);
        auto t = std::chrono::steady_clock::now(); for (int i = 0; i < 48000*10/512; ++i) e.render(L,R,512);
        printf("CPU %2d voices: %.1f%% of one core\n", voices, 10*std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count()); }
    return fails != 0;
}
