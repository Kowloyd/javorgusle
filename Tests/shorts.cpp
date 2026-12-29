// Original demo: staccato, martele, snap pizzicato, col legno on bass, cello, viola, violin
#include "player.h"
int main(int, char** a) {
    std::vector<float> out; const int root[4] = { 69, 62, 45, 33 }, step[8] = { 0,0,3,7,8,7,3,0 }, arts[4] = { Staccato, Martele, SnapPizz, ColLegno };
    const char* names[4] = { "staccato", "martele", "snap pizz", "col legno" };
    for (int t = 0; t < 4; ++t) for (int i = 3; i >= 0; --i) {
        const float step_t = t == 1 ? .42f : .28f; std::vector<N> n;
        for (int k = 0; k < 8; ++k) n.push_back({.1f+step_t*float(k), step_t*.8f, root[i]+step[k], k%4 ? 88 : 110, arts[t]});
        Engine e; e.p.instrument = i; e.seed = 131u*uint32_t(i+4*t+3); e.prepare(SR); auto o = play(e, n, {}, step_t*8+.8f);
        float pk = 0; double sq = 0; for (float x : o) { pk = std::max(pk, std::abs(x)); sq += double(x)*x; }
        printf("%6.2f  %-10s %d  pk %.2f  rms %.1f\n", double(out.size())/2/SR, names[t], i, pk, 10*std::log10(sq/double(o.size()))); out.insert(out.end(), o.begin(), o.end());
    }
    FILE* f = fopen(a[1],"wb"); fwrite(out.data(),4,out.size(),f); fclose(f);
}
