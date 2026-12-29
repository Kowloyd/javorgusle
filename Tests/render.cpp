// Offline checks: render <mode> <out.f32> ... writes raw stereo float32
#include "../Source/Engine.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace javor;
int main(int c, char** a) { // out sr inst art note vel holdSec totalSec press pos bright vib reverb
    auto f = [&](int i, float d) { return c > i ? float(atof(a[i])) : d; };
    float sr = f(2,48000); Engine e; e.p.instrument = int(f(3,0)); e.p.articulation = int(f(4,0));
    e.p.pressure = f(9,.5f); e.p.position = f(10,.5f); e.p.bright = f(11,.5f); e.p.vibDepth = f(12,0); e.p.reverb = f(13,0); e.p.body = f(14,.8f); e.p.attack = f(15,.25f);
    if (c > 16) { uint8_t cc[3] = { 0xB0, 1, uint8_t(f(16,0)) }; e.prepare(sr); e.midi(cc,3); } else e.prepare(sr);
    uint8_t on[3] = { 0x90, uint8_t(f(5,60)), uint8_t(f(6,100)) }, off[3] = { 0x80, on[1], 0 };
    int h = int(f(7,1.5f)*sr), n = int(f(8,2)*sr); std::vector<float> L(size_t(n)+0), R(size_t(n)+0), o;
    e.midi(on,3); e.render(L.data(),R.data(),h); e.midi(off,3); e.render(L.data()+h,R.data()+h,n-h);
    for (int i = 0; i < n; ++i) { o.push_back(L[size_t(i)]); o.push_back(R[size_t(i)]); }
    FILE* fp = fopen(a[1],"wb"); fwrite(o.data(),4,o.size(),fp); fclose(fp); fprintf(stderr,"%d\n",e.activeVoices());
}
