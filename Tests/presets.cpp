// Plays every factory preset with a short original phrase
#include "player.h"
#include "../Source/Presets.h"
int main(int, char** a) {
    std::vector<float> out; const int root[4] = { 69, 62, 50, 33 }, mel[5] = { 0,3,7,5,0 };
    const int ch[4][4] = { {74,65,57,38},{77,70,58,34},{79,67,58,43},{74,66,57,38} };
    for (auto& ps : presets()) {
        Engine e; e.seed = 404u+uint32_t(out.size()); e.prepare(SR); applyPreset(e, ps); const int art = e.p.articulation; std::vector<N> n; float t = .1f;
        if (e.p.divisi) {
            if (isShort(art)) for (int k = 0; k < 12; ++k) { for (int i = 0; i < 4; ++i) n.push_back({t,.2f,ch[k/4][i],k%4 ? 82 : 110,art}); t += .27f; }
            else for (int k = 0; k < 3; ++k) { const float d = art == Glissando && k ? 2.8f : 1.5f; const int c = k == 2 ? 3 : k; for (int i = 0; i < 4; ++i) n.push_back({t,d+(art == Glissando && k < 2 ? .15f : -.06f),ch[c][i],96,art}); t += d; }
        } else if (isPlucked(art)) { const int w[8] = { 0,4,7,9,10,9,7,4 }; for (int k = 0; k < 8; ++k) { n.push_back({t,.36f,root[Bass]+w[k],k%2 ? 86 : 104,art}); t += .4f; } }
        else for (int k = 0; k < 5; ++k) { const float d = k == 4 ? 1.8f : k%2 ? .5f : 1.0f; n.push_back({t,d+(k < 4 ? .05f : 0.f),root[e.p.instrument]+mel[k],92,art}); t += d; }
        auto o = play(e, n, {}, t+1.2f); float pk = 0; double sq = 0; for (float x : o) { pk = std::max(pk, std::abs(x)); sq += double(x)*x; }
        printf("%6.2f  %-22s pk %.2f  rms %.1f\n", double(out.size())/2/SR, ps.name, pk, 10*std::log10(sq/double(o.size()))); out.insert(out.end(), o.begin(), o.end());
    }
    FILE* f = fopen(a[1],"wb"); fwrite(out.data(),4,out.size(),f); fclose(f);
}
