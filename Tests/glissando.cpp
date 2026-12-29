// Original glissando demo: each instrument alone, then whole chords sliding in divisi.
#include "player.h"
int main(int, char** a) {
    std::vector<float> out; auto add = [&](const char* name, const std::vector<float>& o) { printf("%6.2f  %s\n", double(out.size())/2/SR, name); out.insert(out.end(), o.begin(), o.end()); };
    const char* who[4] = { "violin", "viola", "cello", "bass" }; const int root[4] = { 62, 55, 43, 31 };
    for (int i = 0; i < 4; ++i) { // an octave and a half up over two seconds, then down again
        Engine e; e.p.instrument = i; e.p.glissTime = 2; e.p.reverb = .3f; e.p.gainDb = i > 1 ? 1.f : 0.f; e.seed = 71u*uint32_t(i+3); e.prepare(SR); const int r = root[i];
        add(who[i], play(e, {{.05f,1.0f,r,90,Glissando},{.9f,3.2f,r+19,90,Glissando},{4.0f,2.7f,r+7,90,Glissando}}, {{0,.4f},{.9f,.45f},{2.9f,.95f},{3.9f,.7f},{6.0f,.45f},{6.7f,.1f}}, 7.6f));
    }
    Engine e; e.p.divisi = true; e.p.glissTime = 1.8f; e.p.reverb = .38f; e.p.gainDb = -2.5f; e.seed = 4711; e.prepare(SR);
    const int ch[5][4] = { {74,65,57,38},{82,70,53,34},{79,67,58,31},{69,61,52,45},{78,66,50,26+12} }; std::vector<N> n;
    for (int k = 0; k < 5; ++k) for (int i = 0; i < 4; ++i) n.push_back({ .1f+3.2f*float(k), k == 4 ? 4.6f : 3.35f, ch[k][i], 90, Glissando });
    add("divisi, chords", play(e, n, {{0,.3f},{3.2f,.5f},{5.1f,.85f},{6.4f,.6f},{8.4f,.95f},{9.7f,.7f},{12.9f,.4f},{14.7f,.65f},{17.4f,.05f},{18,.05f}}, 20));
    printf("%6.2f  end\n", double(out.size())/2/SR); FILE* f = fopen(a[1],"wb"); fwrite(out.data(),4,out.size(),f); fclose(f);
}
