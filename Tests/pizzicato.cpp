// Original pizzicato demo: bass, cello, viola, violin. Short notes, then two held ones.
#include "player.h"
int main(int, char** a) {
    std::vector<float> out; const int root[4] = { 69, 62, 45, 33 }, step[10] = { 0,3,7,5,10,7,3,2,7,0 };
    for (int i = 3; i >= 0; --i) {
        std::vector<N> n; float t = .1f;
        for (int k = 0; k < 10; ++k) { const bool hold = k >= 8; n.push_back({t, hold ? 1.0f : .3f, root[i]+step[k], k%4 ? 88 : 108, Pizzicato}); t += hold ? 1.1f : .36f; }
        Engine e; e.p.instrument = i; e.p.gainDb = i < 2 ? 4.f : 0.f; e.seed = 77u*uint32_t(i+5); e.prepare(SR);
        printf("%6.2f  %d\n", double(out.size())/2/SR, i); auto o = play(e, n, {}, t+.7f); out.insert(out.end(), o.begin(), o.end());
    }
    FILE* f = fopen(a[1],"wb"); fwrite(out.data(),4,out.size(),f); fclose(f);
}
