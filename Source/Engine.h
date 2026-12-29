// Javor - physically modelled bowed strings. Engine has no JUCE dependency.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace javor {
constexpr float kPi = 3.14159265358979f;
enum Instrument { Violin, Viola, Cello, Bass, NumInstruments };
enum Articulation { Arco, Tasto, Ponticello, Tremolo, Martele, Staccato, Spiccato,
                    Pizzicato, SnapPizz, ColLegno, Harmonic, FortePiano, Glissando, NumArticulations };
inline bool isPlucked(int a) { return a >= Pizzicato && a <= ColLegno; }
inline bool isShort(int a) { return a >= Martele && a <= ColLegno; }
constexpr float kLow[NumInstruments] = { 55, 48, 36, 28 }; // lowest open string
constexpr int kFirstKeyswitch = 12; // MIDI notes 12..24 select articulations

struct Params {
    int instrument = Violin, articulation = Arco;
    float dynamics = 0.7f, swell = 0.5f, human = 0.5f, pressure = 0.5f, position = 0.5f, attack = 0.25f, release = 0.3f;
    float vibRate = 5.6f, vibDepth = 0.5f, vibDelay = 0.18f, glide = 0.15f, glissTime = 1.0f;
    float bright = 0.5f, noise = 0.3f, body = 0.8f, reverb = 0.25f, gainDb = 0.0f;
    bool legato = true, mpe = false;
    bool divisi = false; // spread chords over violin, viola, cello and bass
    float bendRange = 2.0f;
};

struct Spec {
    float damp, decay, pizzDecay, beta, attackMul, gain, hill;
    std::array<std::array<float, 3>, 6> modes; // Hz, Q, gain
};

inline const Spec& spec(int i) {
    static const Spec s[NumInstruments] = {
        { 9000, 0.55f, 0.50f, 0.115f, 1.0f, 1.0f, 2500, {{{275,14,1.0f},{405,22,.45f},{445,28,1.0f},{545,26,1.1f},{800,18,.6f},{1100,16,.6f}}} },
        { 7200, 0.65f, 0.55f, 0.115f, 1.2f, 1.0f, 1900, {{{222,13,1.0f},{320,20,.45f},{355,26,1.0f},{440,24,1.0f},{650,18,.6f},{900,16,.55f}}} },
        { 5200, 0.90f, 0.62f, 0.110f, 1.6f, 1.0f, 1400, {{{102,12,.9f},{140,18,.5f},{176,24,1.0f},{203,24,.9f},{300,16,.7f},{520,14,.6f}}} },
        { 3600, 1.30f, 0.72f, 0.105f, 2.2f, 1.0f,  850, {{{60,3.5f,.75f},{95,3.5f,.7f},{130,3.5f,.75f},{185,3.5f,.8f},{260,4,.8f},{390,5,.6f}}} } };
    return s[i];
}

struct Rng {
    uint32_t s = 0x9E3779B9u;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return float(int32_t(s)) * 4.6566129e-10f; }
};

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float tick(float x) { float y = b0*x + z1; z1 = b1*x - a1*y + z2; z2 = b2*x - a2*y; return y; }
    void reset() { z1 = z2 = 0; }
    void set(int type, float f, float q, float sr) { // 0 lowpass, 1 highpass, 2 bandpass
        float w = 2*kPi*std::min(f, sr*0.47f)/sr, c = std::cos(w), al = std::sin(w)/(2*q), n = 1/(1+al);
        if (type == 0)      { b1 = (1-c)*n;  b0 = b2 = b1*0.5f; }
        else if (type == 1) { b1 = -(1+c)*n; b0 = b2 = -b1*0.5f; }
        else                { b0 = al*n; b1 = 0; b2 = -b0; }
        a1 = -2*c*n; a2 = (1-al)*n;
    }
};

struct Delay {
    std::vector<float> b; int mask = 0, w = 0;
    void prepare(int n) { int s = 1; while (s < n) s <<= 1; b.assign(size_t(s), 0.f); mask = s-1; w = 0; }
    void clear() { std::fill(b.begin(), b.end(), 0.f); }
    float at(int d) const { return b[size_t((w-d) & mask)]; }
    // d = 1 is the most recently written sample
    float read(float d) const {
        int i = int(d); float f = d - float(i);
        if (i < 2) return at(i) + f*(at(i+1)-at(i));
        float ym = at(i-1), y0 = at(i), y1 = at(i+1), y2 = at(i+2);
        float fm = f-1, f2 = f-2, fp = f+1;
        return -f*fm*f2*ym/6 + fp*fm*f2*y0/2 - fp*f*f2*y1/2 + fp*f*fm*y2/6;
    }
    void write(float x) { b[size_t(w)] = x; w = (w+1) & mask; }
};

// One string: two travelling-wave delay lines meeting at the bow.
struct Voice {
    Delay neck, bridge; Rng rng; Biquad lp1, lp2;
    bool active = false, held = false, sustained = false, bowed = true, warm = false;
    int note = 60, channel = 0, art = Arco, inst = Violin;
    float velocity = 0.8f, sr = 48000, osr = 96000;
    float pitch = 60, target = 60, force = 0, speed = 0, dyn = 0, dir = 1;
    float dN = 100, dB = 10, dNt = 100, dBt = 10, pole = 0.5f, loss = 0.99f, lpz = 0;
    float high = 0, vibPhase = 0, drift = 0, level = 0, noiseZ = 0, tremPhase = 0, tremRate = 11, dc = 0, dcx = 0;
    float snapZ = 0, shelfZ = 0, pluckPos = 2, thump = 0, thumpZ = 0, thumpY = 0, onset = 1; // finger noise and short-stroke onset
    float glissFrom = 60, glissPos = 0, glissLen = 0, still = 1;  // steady slide, seconds
    float groupFrom = 60; int groupNote = -1; bool groupReleased = false; // chord slide bookkeeping
    float betaNow = 0.1f, freq = 220, pushPhase = 0, ampZ = 0, vibNow = 0, wobble = 0, amp = 0, toneZ = 0, toneK = 1, dip = 0;
    int noteAge = 0, age = 0, plLen = 0, plPos = 0, snap = 0; float plAmp = 0;
    uint64_t stamp = 0;

    void prepare(float r, uint32_t seed) {
        sr = r; osr = 2*r; rng.s = seed; neck.prepare(int(osr/14)+16); bridge.prepare(int(osr/40)+16);
        lp1.set(0, std::min(19000.f, r*0.43f), 0.54f, osr); lp2.set(0, std::min(19000.f, r*0.43f), 1.31f, osr);
        kill();
    }
    void kill() { active = held = sustained = warm = false; force = speed = dyn = lpz = level = shelfZ = snapZ = dc = dcx = toneZ = wobble = vibNow = dip = amp = 0;
                  neck.clear(); bridge.clear(); lp1.reset(); lp2.reset(); }

    void start(int n, int ch, float vel, const Params& p, uint64_t st, int instrument) {
        if (!active) kill();
        note = n; channel = ch; velocity = vel; art = p.articulation; inst = instrument; stamp = st;
        pitch = target = float(n); held = active = true; sustained = false; age = noteAge = 0; warm = false;
        vibPhase = tremPhase = pushPhase = 0; dir = 1; force = speed = 0; dyn = 0;
        bowed = !isPlucked(art); plPos = plLen = snap = 0; thump = 0; onset = 1; glissLen = 0; still = 1; groupNote = -1;
        if (!bowed) {
            float f = 440*std::pow(2.f, (float(n)-69)/12), per = osr/f;
            float width = art == Pizzicato ? 0.22f - 0.08f*vel - 0.06f*p.bright : art == SnapPizz ? 0.05f : 0.035f;
            plLen = std::max(6, int(per*width)); plAmp = art == ColLegno ? 0.5f : art == SnapPizz ? 1.0f : 0.9f;
            plLen = std::max(6, int(float(plLen)*(1+0.18f*rng.next()))); pluckPos = 2.1f+0.35f*rng.next(); thump = 1; if (art == Pizzicato) onset = 0;
            if (art != Pizzicato) snap = int(sr*(art == SnapPizz ? 0.012f : 0.006f));
        }
    }

    // Start the string with one faint travelling corner (Helmholtz motion), so the
    // bow locks onto the fundamental instead of a harmonic.
    void seed() {
        const float T = dB+dN, A = (isShort(art) ? 0.62f : 0.05f)*0.2f*T/dB;
        auto saw = [&](float x) { x /= T; x -= std::floor(x); return A*(x-0.5f); };
        for (int d = 1; d < int(dB)+4; ++d) bridge.b[size_t((bridge.w-d) & bridge.mask)] = saw(-float(d));
        for (int d = 1; d < int(dN)+4; ++d) neck.b[size_t((neck.w-d) & neck.mask)] = -saw(-dB-float(d));
    }

    void slideTo(int n, float from, float seconds) {
        target = float(n); note = n; glissFrom = from; glissPos = 0; glissLen = std::abs(target-from) < 0.01f ? 0.f : std::max(0.03f, seconds);
    }

    // called every 16 samples
    void control(const Params& p, float bend, float slide, float modWheel) {
        const Spec& s = spec(inst); const float dt = 16/sr, t = float(noteAge)/sr;
        float gt = 0.008f + 0.16f*p.glide*p.glide*4;
        if (glissLen > 0) { // even speed in semitones, with only the very ends rounded off
            glissPos += dt; const float u = std::min(1.f, glissPos/glissLen);
            pitch = glissFrom+(target-glissFrom)*(u-0.08f*std::sin(2*kPi*u)/(2*kPi)*2);
            if (u >= 1) { pitch = target; glissLen = 0; }
        } else pitch += (target-pitch)*(1-std::exp(-dt/gt*2.5f));
        still += ((glissLen > 0 ? 0.12f : 1.f)-still)*std::min(1.f, dt*7); // no vibrato while sliding
        drift += (rng.next()*0.9f*p.human-drift)*0.004f;
        wobble += (rng.next()*7.0f*p.human-wobble)*0.004f;
        float vd = bowed ? std::min(1.f, p.vibDepth+modWheel)*(art == Harmonic ? 0.3f : 1.f) : p.vibDepth*0.5f;
        float ramp = std::clamp((t-p.vibDelay)/0.4f, noteAge < age ? 0.35f : 0.f, 1.f); // slurred notes keep some vibrato
        vibPhase += dt*p.vibRate*(0.92f+0.14f*dyn+drift); if (vibPhase > 1) vibPhase -= 1;
        vibNow = std::sin(2*kPi*vibPhase)*ramp*still*vd*(0.55f+0.6f*dyn); // louder playing = wider vibrato
        float vib = (vibNow-0.15f*std::abs(vibNow))*(inst == Bass ? 0.30f : inst == Cello ? 0.40f : 0.46f);
        float f = 440*std::pow(2.f, (pitch+bend+vib+drift*0.5f+(bowed ? 0.f : 0.22f*velocity*std::exp(-t*22))-69)/12); // plucks start a hair sharp
        if (bowed) { // the bow pulls very high notes slightly sharp; measured correction in cents
            static const float sharp[NumInstruments] = { 0.75f, 0.75f, 0.3f, 0.1f };
            f *= std::pow(2.f, -std::max(0.f, pitch-kLow[inst]-29)*sharp[inst]/1200);
        }
        f = freq = std::clamp(f, 20.f, sr*0.12f);

        float beta = s.beta*std::pow(2.f, (0.5f-p.position)*1.6f - slide*1.2f), bright = p.bright;
        if (art == Tasto) { beta *= 1.75f; bright -= 0.25f; }
        if (art == Ponticello) { beta *= 0.45f; bright += 0.35f; }
        // high positions: short string, so the bow sits relatively further from the bridge
        high = std::clamp((pitch-kLow[inst]-9)/24, 0.f, 1.f);
        if (art == Pizzicato) beta *= pluckPos;
        beta = std::clamp(beta*(1+0.75f*high), 0.035f+0.135f*high, 0.24f-0.08f*high);
        if (bowed && isShort(art)) bright += 0.4f*(s.attackMul-0.8f);
        if (art == Harmonic) bright -= 0.9f; // touching the node leaves only a few partials
        betaNow = beta; bright -= 0.22f*high;
        float fc = s.damp*std::pow(2.f, (bright-0.5f)*2.2f + (dyn-0.7f)*1.5f);
        fc = std::clamp(std::max(fc, f*(art == Harmonic ? 1.5f : bowed ? 2.2f : art == Pizzicato ? 1.7f+4.0f*std::exp(-t*18) : 2.6f+7.0f*std::exp(-t*6))), 800.f, sr*0.45f);
        // quiet bowing radiates mostly the low partials; forte opens the sound up
        float tone = 1000*std::sqrt(s.hill/2500)*std::pow(2.f, dyn*4.1f+(bright-0.5f)*1.5f+vibNow*0.5f);
        if (art == Pizzicato) tone = s.hill*std::pow(2.f, (bright-0.5f)*1.5f)*(0.32f+(0.35f+0.75f*velocity)*std::exp(-t*26));
        toneK = 1-std::exp(-2*kPi*std::clamp(std::max(tone, f*1.6f), 200.f, sr*0.45f)/sr);
        pole = std::exp(-2*kPi*fc/osr);
        float w = 2*kPi*f/osr, cw = std::cos(w);
        float mag = (1-pole)/std::sqrt(1-2*pole*cw+pole*pole);
        float pd = std::atan2(pole*std::sin(w), 1-pole*cw)/w;
        float t60;
        if (bowed) t60 = held || sustained ? s.decay*1.4f : s.decay*(0.25f+2.2f*p.release);
        else {
            t60 = s.pizzDecay*std::pow(2.f, -(pitch-60)/26)*(0.35f+2.17f*p.release); // Release sets how long plucks ring
            if (art == SnapPizz) t60 *= 0.9f;
            if (art == ColLegno) t60 *= 0.3f;
            if (art == Pizzicato) t60 *= 0.55f+0.55f*(1-std::exp(-t*7)); // quick bloom, then a softer murmur
            if (!held && !sustained) t60 = std::min(t60*0.35f, 0.07f+0.3f*p.release); // finger damps the string
        }
        loss = std::min(0.9995f, std::pow(10.f, -3/(f*std::max(0.03f, t60)))/mag);
        float N = osr/f - pd;
        dBt = std::max(1.f, N*beta); dNt = std::max(1.f, N-dBt);
        if (!warm) { dB = dBt; dN = dNt; warm = true; if (bowed && level < (isShort(art) ? 1.f : 1e-4f)) { seed(); if (isShort(art)) { onset = 0; speed = 1; force = 0.5f; thump = 0.35f*spec(inst).attackMul; } } }
    }

    // desired bow force / speed at the current moment
    void bow(const Params& p, float& F, float& V, float& tau) {
        const float t = float(age)/sr, m = spec(inst).attackMul; bool on = held || sustained;
        F = on ? 1.f : 0.f; V = 1; tau = on ? 0.004f*m + 0.18f*p.attack*p.attack*4*m*(1.25f-dyn) : 0.012f+0.10f*p.release;
        float len = 0;
        if (art == Staccato) { len = 0.10f+0.03f*m; tau = 0.004f*m; }
        if (art == Spiccato) { len = 0.030f+0.050f*m; tau = 0.005f*m; }
        if (art == Martele)  { len = 0.22f+0.05f*m; tau = 0.003f*m; V = 0.65f+0.6f*std::exp(-t*14); }
        if (len > 0 && t > len) { F = 0; tau = art == Staccato ? 0.008f : 0.015f; }
        if (art == Tremolo) {
            tremPhase += tremRate/sr;
            if (tremPhase >= 1) { tremPhase -= 1; dir = -dir; tremRate = (inst >= Cello ? 9.0f : 11.5f)*(1+0.12f*rng.next()); }
            V = 0.25f+0.95f*std::sin(kPi*tremPhase); if (on) tau = std::min(tau, 0.01f);
        }
    }

    float tick(const Params& p, float press, float expr, float wheel, bool mpe) {
        float F, V, tau = 0.01f; F = V = 0;
        if (bowed) {
            bow(p, F, V, tau);
            float k = 1-std::exp(-1/(tau*sr));
            force += (F-force)*k; speed += (V*dir-speed)*std::max(k, 0.004f);
        }
        // dyn is a musical position, 0 = ppp .. 1 = fff, turned into decibels below
        bool sustains = !isShort(art); float x = velocity;
        if (isShort(art) && bowed) x = std::pow(velocity, 0.6f);     // short strokes always need some bite
        if (sustains && wheel >= 0) x = wheel;                       // CC1 draws the hairpins
        else if (sustains && mpe) x += (press-x)*0.85f;              // per-note pressure
        else x += (1-x)*press;
        if (sustains && wheel < 0 && press <= 0) {                   // automatic swell on held notes
            float t = float(noteAge)/sr, up = std::min(1.f, t/0.9f), dn = std::clamp((t-1.1f)/2.4f, 0.f, 1.f);
            up = up*up*(3-2*up); dn = dn*dn*(3-2*dn); x += p.swell*(0.50f*up-0.24f-0.52f*dn)*(1-0.5f*std::abs(2*x-1));
        }
        if (art == FortePiano) { // loud attack, sudden drop; CC1 then shapes the quiet part
            float t = float(age)/sr, quiet = wheel >= 0 ? wheel : 0.24f, loud = 0.72f+0.28f*velocity;
            x = quiet+std::max(0.f, loud-quiet)*(t < 0.13f ? 1.f : std::exp(-(t-0.13f)*16));
        }
        x = std::clamp(x, 0.f, 1.f); dyn += (x-dyn)*std::min(1.f, 55/sr); if (age < 8) dyn = x;
        dip *= 1-28/sr;
        if ((age & 15) == 0) amp = std::pow(10.f, ((dyn-1)*(6+42*p.dynamics)+wobble*(bowed ? 1.f : 0.f)+vibNow*2.4f)/20)
                                   *std::min(1.f, dyn/0.05f)*expr*expr*(1-dip);
        ampZ += (amp-ampZ)*std::min(1.f, 400/sr); if (age < 8) ampZ = amp;
        // slope of the friction curve: heavier bow = wider sticking region
        float fr = std::clamp(p.pressure+(dyn-0.7f)*0.3f, 0.f, 1.f);
        if (art == Ponticello) fr *= 0.6f+0.4f*high;
        fr = std::max(fr, 0.12f+0.68f*high); // minimum bow force rises with pitch
        if (art == Harmonic) fr = std::max(fr, 0.7f);
        // far from the bridge too much force halves the pitch, so ease off there
        fr = std::clamp(fr-5*std::max(0.f, betaNow-0.14f), 0.f, 1.f);
        const float slope = 1.5f-0.6f*fr, contact = std::min(1.f, force);
        const float sN = (dNt-dN)/16, sB = (dBt-dB)/16;
        // a faint once-per-period push keeps the stick-slip cycle on the fundamental
        pushPhase += freq/sr; if (pushPhase >= 1) pushPhase -= 1;
        const float vb = 0.2f*speed*(1+0.35f*std::sin(2*kPi*pushPhase));
        float out = 0;
        for (int o = 0; o < 2; ++o) {
            dN += sN*0.5f; dB += sB*0.5f;
            float fromBridge = -0.995f*bridge.read(dB);
            lpz = (1-pole)*neck.read(dN) + pole*lpz + 1e-20f;
            float fromNut = -loss*lpz, inj = 0;
            if (bowed) {
                noiseZ += (rng.next()-noiseZ)*0.35f;
                float dv = vb - (fromBridge+fromNut);
                dv += noiseZ*p.noise*(0.16f-0.09f*dyn)*(art == Harmonic ? 1.2f : 1.f)*std::abs(speed)*(art == Ponticello ? 2.f : 1.f);
                float x = std::abs(dv)*slope+0.75f; x *= x;
                inj = dv*std::clamp(1/(x*x), 0.01f, 0.98f)*contact;
            } else if (plPos < plLen) {
                float ph = float(++plPos)/float(plLen);
                inj = plAmp*0.5f*(1-std::cos(2*kPi*ph))*(art == ColLegno ? 1+0.6f*rng.next() : 1.f);
            }
            float in = fromNut+inj;
            bridge.write(in); neck.write(fromBridge+inj);
            out = lp2.tick(lp1.tick(in));
        }
        if (snap > 0) { --snap; snapZ += (rng.next()-snapZ)*std::min(0.7f, spec(inst).hill*9/sr); out += snapZ*(art == SnapPizz ? 0.9f : 0.25f)*float(snap)/(sr*0.012f); }
        if (thump > 1e-4f) { // soft flesh-on-string noise that excites the body
            const float k = std::min(0.5f, spec(inst).hill*(art == Pizzicato ? 1.5f : 3.2f)/sr); thumpZ += (rng.next()-thumpZ)*k; thumpY += (thumpZ-thumpY)*k;
            out += thumpY*thump*(art == Pizzicato ? 6.f : 0.7f); thump *= 1-(inst >= Cello ? 75.f : 120.f)/sr;
        }
        onset += (1-onset)*std::min(1.f, 260/(sr*spec(inst).attackMul)); out *= onset;
        dc = out-dcx+0.9995f*dc; dcx = out; toneZ += (dc-toneZ)*toneK; out = toneZ;
        if (bowed && isShort(art)) { // low strings speak through their upper partials: lift everything above 260 Hz
            shelfZ += (out-shelfZ)*std::min(1.f, 2*kPi*260/sr); out += 1.4f*(spec(inst).attackMul-1)*(out-shelfZ);
        }
        out *= ampZ*(bowed ? (isShort(art) ? 0.75f/(1+0.32f*(spec(inst).attackMul-1)) : 1.f) : (art == ColLegno ? 3.0f : art == SnapPizz ? 1.3f : 1.f)*(inst == Bass ? 1.3f : inst == Cello ? 1.3f : 1.6f)*std::pow(2.f, std::clamp((float(note)-kLow[inst]-10)/16, 0.f, 1.4f)));
        ++age; ++noteAge; level += (std::abs(out)-level)*0.0008f;
        if (age > int(sr*0.15f) && level < 2e-5f && (!held || isShort(art))) { kill(); }
        return out;
    }
};

struct Body {
    static constexpr int N = 34; Biquad m[N], hp, hill, warmIn, warmOut; bool warm = false; float trim = 1, drive = 1; float gl[N], gr[N];
    void prepare(int inst, float sr) {
        const Spec& s = spec(inst); Rng r; r.s = 7741u+uint32_t(inst)*977u;
        for (int i = 0; i < N; ++i) {
            float f, q, g;
            if (i < 6) { f = s.modes[size_t(i)][0]; q = s.modes[size_t(i)][1]; g = s.modes[size_t(i)][2]; }
            else {
                float u = (float(i-6)+0.4f*r.next())/float(N-6);
                f = s.modes[5][0]*1.15f*std::pow(7.0f, u); q = 14+8*r.next();
                float o = std::log2(f/s.hill); g = 0.30f+0.65f*std::exp(-o*o*1.6f); if (r.next() > 0) g = -g;
            }
            m[i].set(2, f, q, sr); m[i].reset(); float pan = 0.3f*r.next(); gl[i] = g*(1-pan); gr[i] = g*(1+pan);
        }
        hp.set(1, s.modes[0][0]*0.62f, 0.7f, sr); hp.reset(); hill.set(2, s.hill, 0.9f, sr); hill.reset();
        // the big bass box: a broad low-mid layer whose soft saturation fills in the 80-350 Hz harmonics
        warm = inst == Bass; trim = warm ? 0.48f : 1.f;
        warmIn.set(2, 105, 0.5f, sr); warmIn.reset(); warmOut.set(2, 190, 0.55f, sr); warmOut.reset();
    }
    void tick(float x, float amt, float& l, float& r) {
        float h = hp.tick(x), d = 0.35f*h + (warm ? 0.95f : 0.45f)*hill.tick(h); l = r = d*amt+(1-amt)*0.7f*x;
        for (int i = 0; i < N; ++i) { float y = m[i].tick(x)*amt; l += y*gl[i]; r += y*gr[i]; }
        if (warm) { const float w = warmIn.tick(x), y = warmOut.tick(w+drive*(0.6f*std::tanh(2.2f*w)+0.15f*w*w/(1+w*w))+(1-drive)*0.8f*w)*amt*0.4f; l += y; r += y; }
        l *= trim; r *= trim;
    }
};

struct Reverb { // 8-line feedback delay network
    Delay d[8], pre, ap[4]; float z[8] {}, len[8] {}, g[8] {}; int pd = 1, al[4] {};
    void prepare(float sr) {
        const float ms[8] = { 31.3f,37.9f,43.1f,49.7f,57.1f,63.7f,71.9f,79.3f };
        for (int i = 0; i < 8; ++i) { len[i] = std::floor(ms[i]*0.001f*sr); d[i].prepare(int(len[i])+8); z[i] = 0; g[i] = std::pow(10.f, -3*ms[i]*0.001f/1.9f); }
        const float am[4] = { 4.77f,3.59f,12.73f,9.31f }; for (int i = 0; i < 4; ++i) { al[i] = int(am[i]*0.001f*sr); ap[i].prepare(al[i]+8); }
        pd = int(0.022f*sr); pre.prepare(pd+8);
    }
    void tick(float x, float& l, float& r) {
        pre.write(x); x = pre.at(pd);
        for (int i = 0; i < 4; ++i) { float y = ap[i].at(al[i]), w = x+0.62f*y; ap[i].write(w); x = y-0.62f*w; }
        float v[8], sum = 0;
        for (int i = 0; i < 8; ++i) { z[i] += (d[i].at(int(len[i]))-z[i])*0.42f; v[i] = z[i]*g[i]; sum += v[i]; }
        sum *= 0.25f; l = r = 0;
        for (int i = 0; i < 8; ++i) { d[i].write(x*0.35f+v[i]-sum+1e-20f); (i & 1 ? r : l) += v[i]*(i & 2 ? -1.f : 1.f); }
    }
};

class Engine {
public:
    static constexpr int kVoices = 12;
    Params p;
    uint32_t seed = 12345; // give every player its own seed so ensembles are not in lockstep
    void prepare(double sampleRate) {
        sr = float(sampleRate);
        for (int i = 0; i < kVoices; ++i) v[size_t(i)].prepare(sr, (seed | 1u)+uint32_t(i)*7919u);
        for (int i = 0; i < NumInstruments; ++i) body[i].prepare(i, sr);
        reverb.prepare(sr); resetControllers(); phase = 0; gain = -1;
    }
    void setInstrument(int i) {
        i = std::clamp(i, 0, NumInstruments-1); if (i == p.instrument) return;
        allOff(true); p.instrument = i; body[i].prepare(i, sr);
    }
    void setDivisi(bool on) { if (on != p.divisi) { allOff(true); p.divisi = on; } }
    void midi(const uint8_t* m, int size) {
        if (size < 2) return;
        int st = m[0] & 0xF0, ch = m[0] & 15, a = m[1] & 127, b = size > 2 ? m[2] & 127 : 0;
        if (st == 0x90 && b > 0) noteOn(ch, a, float(b)/127);
        else if (st == 0x80 || st == 0x90) noteOff(ch, a);
        else if (st == 0xE0) bend[ch] = float(((b << 7)|a)-8192)/8192;
        else if (st == 0xD0) press[ch] = float(a)/127;
        else if (st == 0xB0) {
            float x = float(b)/127;
            if (a == 1) wheel[ch] = x; else if (a == 21) mod[ch] = x; else if (a == 11) expr[ch] = x; else if (a == 74) slide[ch] = (x-0.5f)*2;
            else if (a == 64) { sus[ch] = b >= 64; if (b < 64) releaseSustain(ch); }
            else if (a == 120) allOff(true); else if (a == 123) allOff(false); else if (a == 121) resetControllers();
        }
    }
    void render(float* L, float* R, int n) {
        static const float pan[NumInstruments] = { -0.42f, -0.14f, 0.16f, 0.38f };
        const float g = std::pow(10.f, p.gainDb/20)*1.35f*(p.divisi ? 0.62f : 1.f); if (gain < 0) gain = g;
        for (int i = 0; i < n; ++i) {
            ++now; bool ctl = (phase++ & 15) == 0; float bus[NumInstruments] {}; bool plucked = false, bowing = false;
            for (auto& q : v) if (q.active) {
                int c = q.channel; bool member = p.mpe && c > 0;
                if (ctl || !q.warm) q.control(p, bend[c]*(p.mpe ? (member ? 48.f : 2.f) : p.bendRange) + (member ? bend[0]*2 : 0.f),
                                 slide[c], std::max(mod[c], member ? mod[0] : 0.f));
                (q.bowed ? bowing : plucked) = true;
                tail[q.inst] = int(sr); // keep that body ringing for a second after its last note
                bus[q.inst] += q.tick(p, press[c], expr[c]*(member ? expr[0] : 1.f), member && wheel[c] < 0 ? wheel[0] : wheel[c], member);
            }
            float l = 0, r = 0, a, b;
            for (int k = 0; k < NumInstruments; ++k) if (tail[k] > 0) {
                --tail[k]; body[k].tick(bus[k], p.body, a, b);
                float w = p.divisi ? pan[k] : 0.f; l += a*(1-w); r += b*(1+w);
            }
            gain += (g-gain)*0.002f; l *= gain; r *= gain;
            // plucks stay dry: a full reverb tail would sound like a string that never stops
            if (bowing || plucked) roomTarget = bowing ? 1.f : 0.22f;
            if (bowing || plucked) body[Bass].drive += ((bowing ? 1.f : 0.f)-body[Bass].drive)*std::min(1.f, 400/sr);
            room += (roomTarget-room)*std::min(1.f, 250/sr);
            reverb.tick((l+r)*0.5f*room, a, b); l += a*p.reverb*1.3f; r += b*p.reverb*1.3f;
            L[i] = soft(l); R[i] = soft(r);
        }
    }
    int instrumentFor(int note) const { for (auto& q : v) if (q.active && q.held && q.note == note) return q.inst; return -1; }
    float pitchFor(int instrument) const { for (auto& q : v) if (q.active && q.held && q.inst == instrument) return q.pitch; return -1; }
    int activeVoices() const { int n = 0; for (auto& q : v) n += q.active; return n; }
    void allOff(bool cut) { held.clear(); groupSize = 0; for (auto& q : v) { q.held = q.sustained = false; if (cut) q.kill(); } }
private:
    struct Key { int ch, note; };
    struct Stack { Key k[32]; int n = 0; void clear() { n = 0; }
        void remove(int ch, int note) { int j = 0; for (int i = 0; i < n; ++i) if (k[i].ch != ch || k[i].note != note) k[j++] = k[i]; n = j; }
        void push(int ch, int note) { remove(ch, note); if (n == 32) { for (int i = 1; i < 32; ++i) k[i-1] = k[i]; --n; } k[n++] = { ch, note }; } } held;
    Key group[kVoices] {}; int groupSize = 0; uint64_t groupStart = 0, now = 0; // chord slide in progress
    std::array<Voice, kVoices> v; Body body[NumInstruments]; Reverb reverb;
    float bend[16] {}, press[16] {}, slide[16] {}, mod[16] {}, expr[16] {}, wheel[16] {}; bool sus[16] {};
    float room = 1, roomTarget = 1; int tail[NumInstruments] {}; float sr = 48000, gain = -1; uint64_t clock = 0; uint32_t phase = 0;

    static float soft(float x) { float a = std::abs(x); if (a < 0.7f) return x; return std::copysign(0.7f+0.29f*std::tanh((a-0.7f)/0.29f), x); }
    void resetControllers() { for (int i = 0; i < 16; ++i) { bend[i] = press[i] = slide[i] = mod[i] = 0; expr[i] = 1; wheel[i] = -1; sus[i] = false; } }
    bool mono() const { return p.legato && !p.mpe && !p.divisi && !isShort(p.articulation) && p.articulation != Tremolo && p.articulation != FortePiano; }
    void noteOn(int ch, int note, float vel) {
        if (note >= kFirstKeyswitch && note < kFirstKeyswitch+NumArticulations) { p.articulation = note-kFirstKeyswitch; return; }
        held.push(ch, note);
        if (mono()) {
            for (auto& q : v) if (q.active && q.held && q.bowed && q.art == p.articulation) {
                if (p.articulation == Glissando) { q.slideTo(note, q.pitch, p.glissTime); q.channel = ch; q.velocity = 0.5f*(q.velocity+vel); return; }
                q.target = float(note); q.note = note; q.channel = ch; q.velocity = 0.4f*q.velocity+0.6f*vel; q.noteAge = 0; q.dip = 0.35f; return; }
            for (auto& q : v) q.held = q.sustained = false;
        }
        if (p.divisi && p.articulation == Glissando && chordSlide(ch, note)) return;
        Voice* best = nullptr;
        for (auto& q : v) if (q.active && q.note == note && q.channel == ch) best = &q;
        if (!best) for (auto& q : v) if (!q.active) { best = &q; break; }
        if (!best) for (auto& q : v) if (!best || (q.held < best->held) || (q.held == best->held && q.stamp < best->stamp)) best = &q;
        best->start(note, ch, vel, p, ++clock, p.instrument);
        if (p.divisi) assign();
    }
    // Divisi glissando: a new chord struck while the old one is held makes every player slide to its
    // own new note. Notes within 60 ms belong to the same chord, so targets are re-matched as they arrive.
    bool chordSlide(int ch, int note) {
        if (groupSize == 0 || float(now-groupStart) > 0.06f*sr) {
            groupSize = 0; groupStart = now; int members = 0;
            for (auto& q : v) {
                const bool in = q.active && q.held && q.art == Glissando && float(q.age) >= 0.035f*sr;
                q.groupNote = in ? q.note : -1; q.groupFrom = q.pitch; q.groupReleased = false; members += in;
            }
            if (members == 0) return false;
        }
        Voice* m[kVoices]; int nm = 0; for (auto& q : v) if (q.active && q.held && q.groupNote >= 0) m[nm++] = &q;
        if (groupSize >= nm) return false; // more notes than players: the extra one starts normally
        group[groupSize++] = { ch, note };
        for (int i = 1; i < nm; ++i) for (int j = i; j > 0 && m[j]->groupFrom > m[j-1]->groupFrom; --j) std::swap(m[j], m[j-1]);
        for (int i = groupSize-1; i > 0 && group[i].note > group[i-1].note; --i) std::swap(group[i], group[i-1]);
        // cheapest matching that keeps the voices in order (no crossing)
        float cost[kVoices+1][kVoices+1]; bool take[kVoices+1][kVoices+1] {};
        for (int i = 0; i <= nm; ++i) for (int j = 0; j <= groupSize; ++j) {
            if (j == 0) { cost[i][j] = 0; continue; }
            if (i < j) { cost[i][j] = 1e9f; continue; }
            const float with = cost[i-1][j-1]+std::abs(m[i-1]->groupFrom-float(group[j-1].note)), skip = cost[i-1][j];
            take[i][j] = with <= skip; cost[i][j] = std::min(with, skip);
        }
        for (int i = nm, j = groupSize; i > 0; --i) {
            Voice& q = *m[i-1];
            if (j > 0 && take[i][j]) { --j; if (q.note != group[j].note || q.glissLen <= 0) q.slideTo(group[j].note, q.pitch, p.glissTime); q.channel = group[j].ch; }
            else { if (q.note != q.groupNote) q.slideTo(q.groupNote, q.pitch, 0.05f); if (q.groupReleased) q.held = false; }
        }
        return true;
    }
    // Divisi: choose who plays what. Notes struck within 35 ms count as one chord and may still
    // change hands; anything already sounding keeps its player.
    void assign() {
        Voice* fresh[kVoices]; Voice* fixed[kVoices]; int nf = 0, nx = 0;
        for (auto& q : v) if (q.active && q.held) { if (float(q.age) < 0.035f*sr) fresh[nf++] = &q; else fixed[nx++] = &q; }
        for (int i = 1; i < nf; ++i) for (int j = i; j > 0 && fresh[j]->note > fresh[j-1]->note; --j) std::swap(fresh[j], fresh[j-1]);
        static const float centre[NumInstruments] = { 76, 65, 53, 40 }, top[NumInstruments] = { 100, 88, 79, 67 };
        for (int from = 0; from < nf; from += 4) {
            const int k = std::min(4, nf-from); int bestCode = 0; float bestCost = 1e9f;
            for (int code = 0; code < (1 << (2*k)); ++code) {
                float cost = 0; int used[NumInstruments] {};
                for (int i = 0; i < nx; ++i) ++used[fixed[i]->inst];
                for (int i = 0; i < k; ++i) {
                    const int in = (code >> (2*i)) & 3, note = fresh[from+i]->note; const float nt = float(note);
                    cost += std::abs(nt-centre[in]) + (nt < kLow[in] ? 400.f : 0.f) + (nt > top[in] ? 30.f : 0.f) + 250.f*float(used[in]++);
                    if (i > 0 && in < ((code >> (2*i-2)) & 3)) cost += 300; // keep score order
                    for (int j = 0; j < nx; ++j) if ((fixed[j]->note-note)*(in-fixed[j]->inst) < 0) cost += 60;
                }
                if (cost < bestCost) { bestCost = cost; bestCode = code; }
            }
            for (int i = 0; i < k; ++i) {
                Voice& q = *fresh[from+i]; const int in = (bestCode >> (2*i)) & 3;
                if (q.inst != in) { const int n = q.note, c = q.channel; const float ve = q.velocity; const uint64_t st = q.stamp; q.kill(); q.start(n, c, ve, p, st, in); }
            }
        }
    }
    void noteOff(int ch, int note) {
        held.remove(ch, note);
        for (auto& q : v) if (q.groupNote == note) q.groupReleased = true;
        for (int i = 0; i < groupSize; ++i) if (group[i].note == note) { groupSize = 0; break; }
        for (auto& q : v) if (q.active && q.held && q.note == note && q.channel == ch) {
            if (mono() && q.bowed && held.n > 0) { auto k = held.k[held.n-1]; if (q.art == Glissando) { q.slideTo(k.note, q.pitch, p.glissTime); q.channel = k.ch; return; }
                q.note = k.note; q.channel = k.ch; q.target = float(k.note); q.noteAge = 0; q.dip = 0.35f; return; }
            q.held = false; q.sustained = sus[ch] || (p.mpe && sus[0]);
        }
    }
    void releaseSustain(int ch) { for (auto& q : v) if (q.channel == ch || (p.mpe && ch == 0)) q.sustained = false; }
};
} // namespace javor
