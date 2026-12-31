// Motor de audio. Latencia fija: no cambia al pasar de un formato a otro.
#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Model.h"

namespace fm
{
class Engine
{
public:
    static constexpr int chunk = 32;

    void prepare (double rate)
    {
        sr = rate; const int stages = sr < 50000 ? 2 : (sr < 100000 ? 1 : 0);
        os = std::make_unique<juce::dsp::Oversampling<float>> (2, (size_t) stages, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true); os->initProcessing (chunk);
        osLat = (int) std::lround (os->getLatencyInSamples()); base = (int) std::lround (0.012 * sr);
        int n = 1; while (n < (int) (3.2 * sr)) n <<= 1; for (auto& l : line) l.assign ((size_t) n, 0.0f); mask = n - 1;
        n = 1; while (n < (int) (0.5 * sr)) n <<= 1; for (auto& l : echo) l.assign ((size_t) n, 0.0f); echoMask = n - 1;
        n = 1; while (n < latency() + chunk + 8) n <<= 1; for (auto& l : dry) l.assign ((size_t) n, 0.0f); dryMask = n - 1;
        if (table.empty()) makeTable();
        eA = 1 - std::exp (-2 * pi * 5500 / sr); eB = 1 - std::exp (-2 * pi * 130 / sr); atk = 1 - std::exp (-1 / (0.004 * sr)); rel = 1 - std::exp (-1 / (0.09 * sr)); atkF = 1 - std::exp (-1 / (0.0008 * sr)); nrA = 1 - std::exp (-2 * pi * 2200 / sr); wA0 = 1 - std::exp (-2 * pi * 3500 / sr); wS = 1 - std::exp (-2 * pi * 1.6 / sr);
        // nivel real del ruido filtrado, para que la relacion señal a ruido sea la que se muestra
        for (int v = 0; v < 2; ++v) { Hiss h; h.set (v == 1, sr); juce::Random r (5); double e = 0; for (int i = 0; i < 40000; ++i) { const double x = h.tick (r.nextFloat() * 2 - 1); if (i > 4000) e += x * x; } hissNorm[v] = 1 / std::sqrt (e / 36000); }
        reset();
    }
    int latency() const { return osLat + base; }
    void reset()
    {
        for (auto* v : { &line[0], &line[1], &echo[0], &echo[1], &dry[0], &dry[1] }) std::fill (v->begin(), v->end(), 0.0f);
        wp = ewp = dwp = 0; os->reset(); clearStates(); first = true; speed = 1; extra = 0; xfade = 1; phase = Run; sw = 1; meanIn[0] = meanIn[1] = 0;
    }

    // in/out: dos canales, cualquier largo
    void process (float* const* io, int total, const Settings& target)
    {
        if (first) { cur = target; cfg = makeConfig (cur, sr); applyMachine(); inG = lin (target.inDb); outG = lin (target.outDb); emu = target.emu ? 1 : 0; mix = cfg.mix; if (! target.run) { phase = Stopped; speed = 0; } first = false; }
        for (int pos = 0; pos < total; pos += chunk) { float* c[2] = { io[0] + pos, io[1] + pos }; run (c, juce::jmin (chunk, total - pos), target); }
    }
    const Config& config() const { return cfg; }
    float inPeak[2] {}, meanIn[2] {};      // despues de INPUT; los lee el procesador

private:
    enum Phase { Run, Stopping, Stopped, Starting, Catch };
    struct State { double x1 = 0, x2 = 0; double tick (const Biquad& q, double in) { const double y = q.b0 * in + x1; x1 = q.b1 * in - q.a1 * y + x2; x2 = q.b2 * in - q.a2 * y; return y; } };
    struct Hiss { double lp = 0, hp = 0, a = 0, b = 0; bool flat = false; void set (bool f, double sr) { flat = f; a = 1 - std::exp (-2 * pi * 9000 / sr); b = 1 - std::exp (-2 * pi * 900 / sr); } double tick (double x) { if (flat) return x; lp += a * (x - lp); hp += b * (lp - hp); return lp - hp * 0.75; } };
    float rnd() { return rng.nextFloat() * 2 - 1; }
    double expo (double rate) { return -std::log (juce::jmax (1e-6, (double) rng.nextFloat())) / rate * sr; }

    void makeTable()
    {
        table.resize ((size_t) ((phases + 1) * taps)); const auto bessel = [] (double x) { double s = 1, t = 1; for (int i = 1; i < 25; ++i) { t *= (x / 2 / i) * (x / 2 / i); s += t; } return s; };
        for (int p = 0; p <= phases; ++p) { double sum = 0; for (int i = 0; i < taps; ++i) { const double d = i - (taps / 2 - 1) - (double) p / phases, u = d / (taps / 2); const double w = std::abs (u) < 1 ? bessel (7.0 * std::sqrt (1 - u * u)) / bessel (7.0) : 0; const double v = (std::abs (d) < 1e-9 ? 1 : std::sin (pi * d) / (pi * d)) * w; table[(size_t) (p * taps + i)] = (float) v; sum += v; } for (int i = 0; i < taps; ++i) table[(size_t) (p * taps + i)] /= (float) sum; }
    }
    // lee la linea con una demora fraccionaria (interpolacion sinc)
    float read (int ch, double delay) const
    {
        const double d = juce::jlimit ((double) taps, (double) mask - taps, delay); const int whole = (int) std::ceil (d); const double fr = whole - d;
        const auto& l = line[ch]; const int at = wp - whole; if (fr < 1e-9) return l[(size_t) (at & mask)];
        const double q = fr * phases; const int p = (int) q; const float m = (float) (q - p); const float* t0 = table.data() + p * taps; const float* t1 = t0 + taps; float y = 0;
        for (int i = 0; i < taps; ++i) y += l[(size_t) ((at + i - (taps / 2 - 1)) & mask)] * (t0[i] + m * (t1[i] - t0[i])); return y;
    }

    void clearStates()
    {
        for (auto& c : eqS) for (auto& s : c) s = {}; for (auto& s : preS) s = {}; for (auto& s : deS) s = {}; for (int c = 0; c < 2; ++c) { hiLp[c] = loLp[c] = eLp[c] = eHp[c] = rum1[c] = rum2[c] = click[c] = clickV[c] = hold[c] = 0; }
        sideLp = 0; drop = 0; for (int c = 0; c < 2; ++c) env[c] = hiEnv[c] = nrLp[c] = wLp[c] = 0; dropLen = 0; err = 0; skipLeft = 0; skipExtra = 0; nextClick = nextDrop = nextErr = nextSkip = 0;
    }
    void applyMachine()
    {
        clearStates(); for (auto& h : hiss) h.set (cur.fmt == CD, sr); for (auto& h : asp) h.set (false, sr); deQ = cfg.pre.inverse(); echoD = cfg.echoTime * sr; for (auto& l : echo) std::fill (l.begin(), l.end(), 0.0f);
        nextClick = expo (juce::jmax (0.02, cfg.clickRate)); nextDrop = expo (juce::jmax (0.02, cfg.dropRate)); nextErr = expo (juce::jmax (0.02, cfg.errRate)); nextSkip = expo (juce::jmax (0.02, cfg.skipRate));
    }
    // un evento al azar cada tanto; con frecuencia cero no ocurre nunca
    bool due (double& next, double rate) { if (rate < 1e-4) return false; if (--next > 0) return false; next = expo (rate); return true; }

    void run (float* const* io, int n, const Settings& target)
    {
        // cambio de equipo, cinta o velocidad: se baja el volumen unos milisegundos para no hacer ruido
        const bool change = ! cur.sameMachine (target); const double swStep = 1 / (0.012 * sr);
        if (change && sw <= 0) { cur = target; cfg = makeConfig (cur, sr); applyMachine(); }
        else if (! change)
        {
            bool moved = false; for (size_t i = 0; i < 8; ++i) { const float d = target.k[i] - cur.k[i]; if (d != 0) { cur.k[i] = std::abs (d) < 0.02f ? target.k[i] : cur.k[i] + d * 0.08f; moved = true; } }
            if (moved) { cfg = makeConfig (cur, sr); deQ = cfg.pre.inverse(); }
        }
        const double inT = lin (target.inDb), outT = lin (target.outDb), emuT = target.emu ? 1 : 0, sm = 1 - std::exp (-1 / (0.008 * sr)), rmsA = 1 - std::exp (-1 / (0.3 * sr));
        float buf[2][chunk], raw[2][chunk];
        for (int i = 0; i < n; ++i)
        {
            inG += sm * (inT - inG);
            for (int c = 0; c < 2; ++c)
            {
                const float x = std::isfinite (io[c][i]) ? io[c][i] : 0.0f; dry[c][(size_t) (dwp & dryMask)] = x; raw[c][i] = dry[c][(size_t) ((dwp - latency()) & dryMask)];
                double v = x * inG; inPeak[c] = juce::jmax (inPeak[c], (float) std::abs (v)); meanIn[c] += (float) (rmsA * (v * v - meanIn[c])); if (cfg.clip) v = juce::jlimit (-1.0, 1.0, v);
                buf[c][i] = (float) (cfg.usePre ? preS[c].tick (pre(), v) : v);
            }
            ++dwp;
        }
        {   // saturacion con sobremuestreo
            float* ch[2] = { buf[0], buf[1] }; juce::dsp::AudioBlock<float> block (ch, 2, (size_t) n); auto up = os->processSamplesUp (block);
            if (cfg.g > 1e-4) { const float g = (float) cfg.g, b = (float) (cfg.g * cfg.bias), t = std::tanh (b), k = 1 / (g * (1 - t * t)); for (size_t c = 0; c < 2; ++c) { auto* p = up.getChannelPointer (c); for (size_t i = 0; i < up.getNumSamples(); ++i) p[i] = (std::tanh (g * p[i] + b) - t) * k; } }
            os->processSamplesDown (block);
        }
        for (int i = 0; i < n; ++i)
        {
            double v[2];
            for (int c = 0; c < 2; ++c) { v[c] = buf[c][i]; if (cfg.usePre) v[c] = deS[c].tick (de(), v[c]); for (int s = 0; s < cfg.stages; ++s) v[c] = eqS[c][(size_t) s].tick (cfg.eq[c][(size_t) s], v[c]); }
            if (cur.fmt == CASETE || cur.fmt == REEL) tape (v);
            // imagen estereo
            if (cfg.bassMono) { double m = (v[0] + v[1]) * 0.5, s = (v[0] - v[1]) * 0.5; sideLp += (1 - cfg.pLo) * (s - sideLp); s -= 0.8 * sideLp; v[0] = m + s; v[1] = m - s; }
            if (cfg.mono) v[0] = v[1] = (v[0] + v[1]) * 0.5;
            else { double lk[2]; for (int c = 0; c < 2; ++c) { hiLp[c] += (1 - cfg.pHi) * (v[c] - hiLp[c]); loLp[c] += (1 - cfg.pLo) * (v[c] - loLp[c]); lk[c] = cfg.leak0 * v[c] + cfg.leakHi * (v[c] - hiLp[c]) + cfg.leakLo * loLp[c]; } v[0] += lk[1]; v[1] += lk[0]; }
            // eco entre cabezas
            if (cur.fmt == REEL)
            {
                echoD += 0.0002 * (cfg.echoTime * sr - echoD); const int di = (int) echoD; const float fr = (float) (echoD - di);
                for (int c = 0; c < 2; ++c)
                {
                    const float e = echo[c][(size_t) ((ewp - di) & echoMask)] * (1 - fr) + echo[c][(size_t) ((ewp - di - 1) & echoMask)] * fr; eLp[c] += eA * (e - eLp[c]); eHp[c] += eB * (eLp[c] - eHp[c]); const double w = eLp[c] - eHp[c];
                    echo[c][(size_t) (ewp & echoMask)] = (float) std::tanh (v[c] + w * cfg.echoFb); v[c] += w * cfg.echo;
                }
                ++ewp;
            }
            for (int c = 0; c < 2; ++c) line[c][(size_t) (wp & mask)] = (float) v[c];

            // wow, flutter, jitter y frenado: todo es la misma linea con demora variable
            wowPh += cfg.wowHz / sr; if (wowPh >= 1) wowPh -= 1; flPh += cfg.flutterHz / sr; if (flPh >= 1) flPh -= 1;
            slow += 2.0 / sr * (slowT - slow) * 6; if (--slowN <= 0) { slowT = rnd(); slowN = (int) (sr * 0.45); } fast += 40.0 / sr * (fastT - fast) * 6; if (--fastN <= 0) { fastT = rnd(); fastN = (int) (sr * 0.021); }
            const double wA = cfg.wow * 0.01 / (2 * pi * cfg.wowHz) * sr, fA = cfg.flutter * 0.01 / (2 * pi * cfg.flutterHz) * sr;
            double d = base + wA * (0.85 * std::sin (2 * pi * wowPh) + 0.35 * slow) + fA * (0.8 * std::sin (2 * pi * flPh) + 0.5 * fast);
            if (cfg.jitter > 0) d += cfg.jitter * sr * 1.7 * rnd();
            if (cur.fmt == CD) skips();
            transport (target.run); double out[2];
            for (int c = 0; c < 2; ++c)
            {
                const double sk = d + (c ? 0.5 : -0.5) * (cfg.skew + skNow) * sr; double y = phase == Stopped ? 0 : read (c, sk + extra + skipExtra); if (phase == Catch) y = y * (1 - xfade) + read (c, sk) * xfade; out[c] = y;
            }
            ++wp;
            if (cur.fmt == CD) digital (out);
            // cortes de cinta
            if (cfg.dropRate > 0) { if (dropLen <= 0 && due (nextDrop, cfg.dropRate)) { dropLen = dropTot = (int) (sr * (0.02 + 0.09 * rng.nextFloat())); dropG = 1 - lin (-cfg.dropDepth * (0.4 + 0.6 * rng.nextFloat())); } if (dropLen > 0) { drop = 0.5 - 0.5 * std::cos (2 * pi * dropLen / dropTot); --dropLen; for (auto& y : out) y *= 1 - drop * dropG; } }
            addNoise (out);
            // salida
            sw += change ? -swStep : swStep; sw = juce::jlimit (0.0, 1.0, sw); outG += sm * (outT - outG); mix += sm * (cfg.mix - mix); emu += sm * (emuT - emu); const double level = phase == Run || phase == Catch ? 1 : std::sqrt (juce::jmax (0.0, speed));
            for (int c = 0; c < 2; ++c)
            {
                const double wet = out[c] * level * sw, mixed = (wet * mix + raw[c][i] * inG * (1 - mix) * (phase == Run ? 1 : level)) * outG, y = raw[c][i] + (mixed - raw[c][i]) * (emu > 0.9999 ? 1 : (emu < 0.0001 ? 0 : emu)); io[c][i] = std::isfinite (y) ? (float) y : 0.0f;
            }
        }
    }

    // lo que hace reconocible a una cinta: comprime, ensucia lo que suena y nunca esta del todo quieta
    void tape (double* v)
    {
        if (--wLeft <= 0) { wLeft = (int) (sr * (0.10 + 0.25 * rng.nextFloat())); for (auto& t : wTo) t = rng.nextFloat(); skTo = rnd() * cfg.wander * 9e-6; }
        skNow += wS * (skTo - skNow);
        for (int c = 0; c < 2; ++c)
        {
            const double a = std::abs (v[c]); env[c] += (a > env[c] ? (cfg.fast ? atkF : atk) : rel) * (a - env[c]); double y = v[c] * std::pow (1 + env[c] * 8, -cfg.comp) * cfg.makeup;
            y += asp[c].tick (rnd()) * hissNorm[0] * env[c] * cfg.grain;                                                                    // ruido que sigue a la musica
            if (cfg.nr > 0) { nrLp[c] += nrA * (y - nrLp[c]); const double h = y - nrLp[c], ah = std::abs (h); hiEnv[c] += (ah > hiEnv[c] ? atk : rel) * (ah - hiEnv[c]); y = nrLp[c] + h * (1 - cfg.nr * 0.022 / (0.022 + hiEnv[c])); }
            wNow[c] += wS * (wTo[c] - wNow[c]); const double loss = juce::jmin (0.9, wNow[c] * cfg.wander * 0.22); wLp[c] += wA0 * (y - wLp[c]); v[c] = (y + (wLp[c] - y) * loss) * (1 - 0.35 * loss);   // contacto irregular con el cabezal
        }
    }

    void transport (bool on)
    {
        const double step = 1 / (cfg.stopTime * sr);
        switch (phase)
        {
            case Run:      if (! on) phase = Stopping; break;
            case Stopping: if (on) { phase = Starting; break; } speed -= step; extra += 1 - juce::jmax (0.0, speed); if (speed <= 0) { speed = 0; phase = Stopped; } break;
            case Stopped:  if (on) { phase = Starting; extra = 0; } break;
            case Starting: if (! on) { phase = Stopping; break; } speed += step * 2.2; extra += 1 - juce::jmin (1.0, speed); if (speed >= 1) { speed = 1; phase = Catch; xfade = 0; } break;
            case Catch:    xfade += 1 / (0.04 * sr); if (xfade >= 1) { xfade = 1; extra = 0; phase = Run; } break;
        }
    }
    void skips()
    {
        if (skipLeft > 0) { if (--loopLeft <= 0) { if (--skipLeft > 0) { skipExtra += loopLen; loopLeft = loopLen; } else skipExtra = 0; } }
        else if (due (nextSkip, cfg.skipRate)) { loopLen = (int) (sr * (0.07 + 0.12 * rng.nextFloat())); loopLeft = loopLen; skipLeft = 3 + rng.nextInt (4); skipExtra = loopLen; }
    }
    void digital (double* y)
    {
        if (err > 0) { --err; for (int c = 0; c < 2; ++c) y[c] = hold[c] *= 0.9995; }
        else { if (due (nextErr, cfg.errRate)) err = (int) (sr * (0.0003 + 0.004 * rng.nextFloat() * rng.nextFloat())); for (int c = 0; c < 2; ++c) hold[c] = y[c]; }
        if (cfg.lsb > 0) for (int c = 0; c < 2; ++c) y[c] = std::floor (y[c] / cfg.lsb + 0.5 + (cfg.dither ? rng.nextFloat() - rng.nextFloat() : 0.0f)) * cfg.lsb;   // cuantizacion con dither
    }
    void addNoise (double* y)
    {
        const bool vinyl = cur.fmt == VINILO; const double norm = hissNorm[cur.fmt == CD ? 1 : 0];
        if (cfg.noise > 0) for (int c = 0; c < 2; ++c) y[c] += hiss[c].tick (rnd()) * norm * cfg.noise;
        if (! vinyl) return;
        if (cfg.rumble > 0) { const double a = 2 * pi * 32 / sr; for (int c = 0; c < 2; ++c) { rum1[c] += a * (rnd() - rum1[c]); rum2[c] += a * (rum1[c] - rum2[c]); y[c] += rum2[c] * cfg.rumble * 1.9 / std::sqrt (a); } }
        if (due (nextClick, cfg.clickRate)) { const double s = cfg.clickAmp * std::pow ((double) rng.nextFloat(), 1.6) * (rng.nextBool() ? 1 : -1), p = 0.35 + 0.65 * rng.nextFloat(); const bool left = rng.nextBool(); clickV[0] += s * (left ? 1 : p); clickV[1] += s * (left ? p : 1); }
        if (cfg.dust > 0 && rng.nextFloat() < 55.0f / (float) sr) { const double s = cfg.dust * rnd() * 3; clickV[rng.nextInt (2)] += s; }
        const double w = 2 * pi * juce::jmin (2600.0, sr * 0.1) / sr; for (int c = 0; c < 2; ++c) { clickV[c] -= w * click[c]; clickV[c] *= 1 - 0.9 * w; click[c] += w * clickV[c]; y[c] += click[c] * 2; }
    }
    const Biquad& pre() const { return cfg.pre; }
    const Biquad& de() const { return deQ; }

    static constexpr int taps = 24, phases = 256;
    double sr = 48000; std::unique_ptr<juce::dsp::Oversampling<float>> os; int osLat = 0, base = 288; std::vector<float> line[2], echo[2], dry[2], table; int mask = 0, echoMask = 0, dryMask = 0, wp = 0, ewp = 0, dwp = 0;
    Settings cur; Config cfg; bool first = true; juce::Random rng { 20261230 };
    std::array<State, maxStages> eqS[2]; State preS[2], deS[2]; Biquad deQ; double eA = 0.5, eB = 0.02;
    double hiLp[2] {}, loLp[2] {}, eLp[2] {}, eHp[2] {}, rum1[2] {}, rum2[2] {}, click[2] {}, clickV[2] {}, hold[2] {}, sideLp = 0; Hiss hiss[2], asp[2]; double env[2] {}, hiEnv[2] {}, nrLp[2] {}, wLp[2] {}, wNow[2] {}, wTo[2] {}, skNow = 0, skTo = 0; int wLeft = 0; double hissNorm[2] { 1, 1 };
    double wowPh = 0, flPh = 0, slow = 0, slowT = 0, fast = 0, fastT = 0; int slowN = 0, fastN = 0; double echoD = 6000;
    double inG = 1, outG = 1, emu = 1, mix = 1, sw = 1, speed = 1, extra = 0, xfade = 1; Phase phase = Run;
    double atk = 0, atkF = 0, rel = 0, nrA = 0, wA0 = 0, wS = 0; double drop = 0, dropG = 0, nextClick = 0, nextDrop = 0, nextErr = 0, nextSkip = 0; int dropLen = 0, dropTot = 1, err = 0, skipLeft = 0, loopLen = 0, loopLeft = 0; double skipExtra = 0;
};
} // namespace fm
