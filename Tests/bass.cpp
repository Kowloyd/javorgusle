// Original double bass phrase: sustained bow, pizzicato, spiccato
#include "player.h"
int main(int, char** a) {
    std::vector<N> n; float t = .1f;
    const int bow[5] = { 38,41,36,33,28 }; for (int k = 0; k < 5; ++k) { const float d = k == 4 ? 2.4f : 1.2f; n.push_back({t,d-.05f,bow[k],88,Arco}); t += d; } t += .5f;
    const int walk[8] = { 38,41,45,43,41,36,33,38 }; for (int x : walk) { n.push_back({t,.36f,x,98,Pizzicato}); t += .4f; } t += .5f;
    const int run[8] = { 31,31,38,31,34,34,29,31 }; for (int k = 0; k < 8; ++k) { n.push_back({t,.14f,run[k],k%4 ? 88 : 112,Spiccato}); t += .22f; }
    Engine e; e.p.instrument = Bass; e.p.reverb = .2f; e.seed = 1234; e.prepare(SR);
    auto o = play(e, n, {}, t+1.6f); FILE* f = fopen(a[1],"wb"); fwrite(o.data(),4,o.size(),f); fclose(f);
}
