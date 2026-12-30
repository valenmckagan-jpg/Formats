// Modelo de cada formato: textos, perillas y calculo de los filtros.
// Lo usan el motor de audio y la pantalla de analisis, para que lo que se ve sea lo que suena.
#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <complex>

namespace fm
{
constexpr double pi = 3.14159265358979323846;
enum { CD, CASETE, REEL, VINILO };

struct Knob { const char* name; int kind; float def; };   // kind: ver textos en el procesador
enum { PCT, BIAS, WOW5, WOW3, AZI, BITS, JIT, POS };
struct Type { const char* name; const char* detail; double cut, sn, h3; };
struct Format
{
    const char* id; const char* name; const char* unit; const char* typeTitle; int nTypes; Type types[8];
    const char* optA; int nA; const char* a[3]; const char* optB; int nB; const char* b[2]; int defType, defA, defB; Knob knobs[8];
};

inline const Format formats[4] = {
    { "cd", "CD", "Reproductor de los 2000", "Tipo de conversor", 4,
      { { "Filtro abrupto", "Primeros lectores", 20200, 84, -78 }, { "Multibit", "16 bits, firme", 20800, 94, -88 }, { "Un bit", "Suave arriba", 20500, 96, -90 }, { "Portátil", "Pocos graves", 19500, 86, -72 } },
      "Disco", 3, { "Limpio", "Rayado", "Copia" }, "Salida", 2, { "Analógica", "Digital" }, 1, 0, 0,
      { { "Bits", BITS, 100 }, { "Jitter", JIT, 12 }, { "Errores", PCT, 0 }, { "Saltos", PCT, 0 }, { "Noise", PCT, 10 }, { "Diafonía", PCT, 10 }, { "Desgaste", PCT, 10 }, { "Mezcla", PCT, 100 } } },
    { "casete", "Casete", "Casetera de los 80", "Tipo de cinta", 4,
      { { "Tipo I", "Normal, férrico", 13500, 51, -38 }, { "Tipo II", "Cromo", 16000, 55, -36 }, { "Tipo III", "Ferrocromo", 16500, 55, -39 }, { "Tipo IV", "Metal", 18500, 57, -44 } },
      "Reducción de ruido", 3, { "No", "Tipo B", "Tipo C" }, "Velocidad en IPS", 2, { "1⅞", "3¾" }, 1, 0, 0,
      { { "Bias", BIAS, 50 }, { "Noise", PCT, 50 }, { "Wow", WOW5, 14 }, { "Flutter", WOW5, 12 }, { "Azimut", AZI, 10 }, { "Cortes", PCT, 5 }, { "Desgaste", PCT, 15 }, { "Mezcla", PCT, 100 } } },
    { "reel", "Reel to reel", "Grabador de los 80", "Tipo de cinta", 8,
      { { "Años 50", "acetato, oscura y con cuerpo", 12000, 50, -33 }, { "Años 60", "cálida, satura antes", 17000, 56, -36 }, { "Bajo ruido", "la clásica de los 70", 20000, 61, -42 }, { "Alto nivel", "años 80, con más margen", 21000, 64, -46 },
        { "Alta salida", "años 90, la más limpia", 23000, 67, -51 }, { "Cromo", "agudos abiertos, poco ruido", 24000, 66, -43 }, { "Larga duración", "fina, menos nivel y más inestable", 18500, 58, -39 }, { "Envejecida", "con cortes y menos agudos", 11500, 52, -37 } },
      "Velocidad en IPS", 3, { "7.5", "15", "30" }, "Pistas", 2, { "2", "4" }, 3, 1, 0,
      { { "Bias", BIAS, 50 }, { "Noise", PCT, 40 }, { "Wow", WOW3, 8 }, { "Flutter", WOW3, 8 }, { "Delay", PCT, 0 }, { "Ecos", PCT, 25 }, { "Desgaste", PCT, 10 }, { "Mezcla", PCT, 100 } } },
    { "vinilo", "Vinilo", "Bandeja de los 90", "Tipo de disco", 8,
      { { "LP nuevo", "33 rpm, prensado limpio", 20000, 64, -50 }, { "LP usado", "33 rpm, con polvo y rayas", 15500, 54, -44 }, { "LP 180 g", "33 rpm, prensado grueso y silencioso", 21000, 67, -53 }, { "Single 45", "7 pulgadas, corte fuerte", 20500, 60, -46 },
        { "Maxi 45", "12 pulgadas, graves con pegada", 21500, 65, -48 }, { "De color", "33 rpm, algo más de ruido de fondo", 18000, 57, -46 }, { "Flexi", "lámina flexible, frágil e inestable", 10500, 47, -37 }, { "Pasta 78", "78 rpm, mono, ruido fuerte", 7500, 38, -32 } },
      "Púa", 3, { "Cónica", "Elíptica", "Línea fina" }, "Cápsula", 2, { "Imán móvil", "Bobina móvil" }, 0, 1, 0,
      { { "Noise", PCT, 25 }, { "Clics", PCT, 20 }, { "Motor", PCT, 20 }, { "Wow", WOW5, 16 }, { "Flutter", WOW3, 8 }, { "Posición", POS, 30 }, { "Desgaste", PCT, 15 }, { "Mezcla", PCT, 100 } } }
};
constexpr double discRpm[8] = { 33.33, 33.33, 33.33, 45, 45, 33.33, 33.33, 78 };
constexpr double headDelay[3] = { 0.267, 0.133, 0.067 };   // separacion entre cabezas (2 pulgadas) / velocidad

struct Settings
{
    int fmt = CASETE, type = 1, a = 0, b = 0; std::array<float, 8> k {}; float inDb = 0, outDb = 0; bool emu = true, run = true;
    bool sameMachine (const Settings& o) const { return fmt == o.fmt && type == o.type && a == o.a && b == o.b; }
};

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double mag (double w) const { const std::complex<double> z = std::polar (1.0, -w); return std::abs ((b0 + z * (b1 + z * b2)) / (1.0 + z * (a1 + z * a2))); }
    static Biquad norm (double b0, double b1, double b2, double a0, double a1, double a2) { return { b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0 }; }
    static Biquad lp (double f, double q, double sr) { const double w = 2 * pi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q); return norm ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
    static Biquad hp (double f, double q, double sr) { const double w = 2 * pi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q); return norm ((1 + c) / 2, -1 - c, (1 + c) / 2, 1 + al, -2 * c, 1 - al); }
    static Biquad bell (double f, double db, double q, double sr) { const double w = 2 * pi * f / sr, c = std::cos (w), al = std::sin (w) / (2 * q), A = std::pow (10.0, db / 40); return norm (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A); }
    static Biquad high (double f, double db, double sr)
    {
        const double w = 2 * pi * f / sr, c = std::cos (w), A = std::pow (10.0, db / 40), r = 2 * std::sqrt (A) * std::sin (w) * 0.5 * std::sqrt (2.0);
        return norm (A * ((A + 1) + (A - 1) * c + r), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - r), (A + 1) - (A - 1) * c + r, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - r);
    }
    static Biquad lp1 (double f, double sr) { const double x = std::exp (-2 * pi * f / sr); return { 1 - x, 0, 0, -x, 0 }; }
    Biquad inverse() const { return norm (1, a1, a2, b0, b1, b2); }
};

constexpr int maxStages = 12;
struct Config
{
    std::array<Biquad, maxStages> eq[2]; int stages = 0; Biquad pre; bool usePre = false;
    double g = 0, bias = 0;                    // saturacion: tanh (g (x + bias))
    double leak0 = 0, leakHi = 0, leakLo = 0; bool mono = false, bassMono = false; double pHi = 0, pLo = 0;
    double noise = 0, sn = 90, rumble = 0, dust = 0, clickRate = 0, clickAmp = 0;
    double wow = 0, wowHz = 1, flutter = 0, flutterHz = 9, skew = 0, jitter = 0;
    double lsb = 0, errRate = 0, skipRate = 0, dropRate = 0, dropDepth = 0;
    double echoTime = 0.133, echo = 0, echoFb = 0, stopTime = 1.1, mix = 1; bool clip = false;

    double shape (double x) const { if (g < 1e-4) return x; const double t = std::tanh (g * bias); return (std::tanh (g * (x + bias)) - t) / (g * (1 - t * t)); }
    double respDb (double f, int ch, double sr) const { double m = 1; const double w = 2 * pi * std::min (f, sr * 0.4999) / sr; for (int i = 0; i < stages; ++i) m *= eq[ch][(size_t) i].mag (w); return 20 * std::log10 (std::max (m, 1e-6)); }
    double separation (double f, double sr) const
    {
        if (mono) return 0; const std::complex<double> z = std::polar (1.0, -2 * pi * std::min (f, sr * 0.4999) / sr);
        const auto lpHi = (1 - pHi) / (1.0 - pHi * z), lpLo = (1 - pLo) / (1.0 - pLo * z);
        std::complex<double> own = 1, x = leak0 + leakHi * (1.0 - lpHi) + leakLo * lpLo;
        if (bassMono) { const auto s = 1.0 - 0.8 * lpLo; own = (1.0 + s) * 0.5 + x * (1.0 - s) * 0.5; x = (1.0 - s) * 0.5 + x * (1.0 + s) * 0.5; }
        return 20 * std::log10 (std::abs (own) / std::max (1e-9, std::abs (x)));
    }
    // armonicos H2 a H7, en dB, de un tono de 1 kHz con pico de -6 dBFS antes de INPUT
    std::array<double, 6> harmonics (double inDb, double sr) const
    {
        constexpr int n = 256; std::array<double, n> y; const auto preDb = [&] (int h) { return usePre ? 20 * std::log10 (pre.mag (2 * pi * std::min (1000.0 * h, sr * 0.49) / sr)) : 0.0; }; const double A = 0.5 * std::pow (10.0, (inDb + preDb (1)) / 20);
        for (int i = 0; i < n; ++i) { double x = A * std::cos (2 * pi * i / n); if (clip) x = std::clamp (x, -1.0, 1.0); y[(size_t) i] = shape (x); }
        const auto bin = [&] (int h) { std::complex<double> s; for (int i = 0; i < n; ++i) s += y[(size_t) i] * std::polar (1.0, -2 * pi * h * i / n); return std::abs (s); };
        const double f0 = bin (1); std::array<double, 6> r; for (int h = 2; h < 8; ++h) r[(size_t) h - 2] = 20 * std::log10 (std::max (1e-6, bin (h) / f0)) + respDb (1000.0 * h, 0, sr) - respDb (1000, 0, sr) - preDb (h) + preDb (1); return r;
    }
};

inline double lin (double db) { return std::pow (10.0, db / 20); }

inline Config makeConfig (const Settings& s, double sr)
{
    Config c; const auto& T = formats[s.fmt].types[s.type]; const auto& k = s.k;
    const auto add = [&] (const Biquad& l, const Biquad& r) { if (c.stages < maxStages) { c.eq[0][(size_t) c.stages] = l; c.eq[1][(size_t) c.stages++] = r; } };
    const auto both = [&] (const Biquad& q) { add (q, q); };
    const double top = 0.46 * sr;
    // cerca del limite de muestreo un filtro de orden 4 cae demasiado rapido: se usa uno mas suave
    const auto lowpass = [&] (double f, int order) { if (order == 4 && f > 0.27 * sr) order = 2; if (f < top) for (int i = 0; i < order / 2; ++i) both (Biquad::lp (f, 1 / (2 * std::cos (pi * (2 * i + 1) / (2 * order))), sr)); };
    // la saturacion se calibra con un tono de -6 dBFS de pico
    const auto drive = [&] (double h3, double h2) { constexpr double A = 0.5; c.g = std::sqrt (12 * lin (h3)) / A; c.bias = h2 > -119 ? 2 * lin (h2) / (c.g * c.g * A) : 0; };
    const auto leak = [&] (double sep, double hi, double lo) { c.leak0 = lin (-sep); c.leakHi = c.leak0 * hi; c.leakLo = c.leak0 * lo; };
    c.pHi = std::exp (-2 * pi * 6000 / sr); c.pLo = std::exp (-2 * pi * 110 / sr); c.mix = k[7] / 100; c.pre = Biquad::high (3200, 6, sr);
    const auto noiseDb = [] (float v, double nominal, double slope) { return v < 0.5f ? 200.0 : (nominal - v) * slope; };   // 0 = sin ruido

    if (s.fmt == CD)
    {
        const double wear = k[6] / 100; const int bits = (int) std::lround (8 + k[0] * 0.08);
        if (s.type == 3) both (Biquad::hp (38, 0.707, sr));
        if (s.type == 0) { both (Biquad::bell (9000, 0.4, 2, sr)); both (Biquad::bell (14000, -0.4, 2, sr)); }
        if (s.type == 2) both (Biquad::high (std::min (16000.0, top), -0.8, sr));
        lowpass (T.cut * (1 - 0.05 * wear), 8);
        if (s.b == 0) drive (T.h3, T.h3 - 6);
        leak ((s.b ? 96 : 90) - k[5] * 0.35, 1.2, 0); c.clip = true;
        c.lsb = std::pow (2.0, 1 - bits); const double extra = noiseDb (k[4], 10, 0.3);
        const double snNoise = T.sn - (s.a == 1 ? 6 : s.a == 2 ? 1 : 0) + extra; c.noise = extra > 150 ? 0 : lin (-3 - snNoise);
        c.sn = -3 - 10 * std::log10 (c.noise * c.noise + c.lsb * c.lsb / 4);
        c.jitter = k[1] * 20e-12; const double scr = s.a == 1 ? 0.35 : s.a == 2 ? 0.04 : 0;
        const double e = k[2] / 100 + scr + (wear > 0.3 ? (wear - 0.3) * 0.3 : 0); c.errRate = 20 * e * e; c.skipRate = 0.8 * std::pow (k[3] / 100, 1.5); c.stopTime = 0.02;
        return c;
    }
    if (s.fmt == CASETE)
    {
        const double bi = k[0] * 0.06 - 3, wear = k[6], fast = s.b ? 1.25 : 1;
        both (Biquad::hp (24, 0.707, sr)); both (Biquad::bell (s.b ? 110 : 62, 1.6, 1.3, sr)); both (Biquad::high (8000, -bi * 1.5, sr));
        lowpass (T.cut * (1 - 0.0035 * wear) * fast, 4);
        const double az = k[4] * 0.3, fl = 90000 / (1 + az * 0.3), fr = 90000 / (1 + az * 0.42);
        add (fl < top ? Biquad::lp1 (fl, sr) : Biquad(), fr < top ? Biquad::lp1 (fr, sr) : Biquad());
        drive (T.h3 - bi * 1.8, -60); c.usePre = true; leak (41 - az * 0.3, 1.3, 0.8);
        const double n = noiseDb (k[1], 50, 0.3); c.sn = T.sn + (s.a == 1 ? 9 : s.a == 2 ? 18 : 0) + n + (s.b ? 3 : 0); c.noise = n > 150 ? 0 : lin (-18 - c.sn);
        const double div = s.b ? 1.6 : 1; c.wow = k[2] * 0.005 / div; c.flutter = k[3] * 0.005 / div; c.wowHz = 0.9; c.flutterHz = s.b ? 13 : 9; c.skew = az * 5.5e-6 / (s.b ? 2 : 1);
        c.dropRate = 3.0 * std::pow (k[5] / 100, 1.3) + wear * 0.002; c.dropDepth = 6 + k[5] * 0.16; c.stopTime = 0.9;
    }
    else if (s.fmt == REEL)
    {
        const double bi = k[0] * 0.06 - 3; const double hp[3] = { 18, 24, 38 }, up[3] = { 38, 64, 115 }, dn[3] = { 80, 135, 240 }, sp[3] = { 0.82, 1.05, 1.35 }, wf[3] = { 1.5, 1, 0.7 }, nn[3] = { -3, 0, 2 }, fh[3] = { 8, 12, 18 };
        both (Biquad::hp (hp[s.a], 0.707, sr)); both (Biquad::bell (up[s.a], 1.9, 1.4, sr)); both (Biquad::bell (dn[s.a], -0.7, 1.6, sr)); both (Biquad::high (9000, -bi * 1.1, sr));
        lowpass (T.cut * sp[s.a] * (1 - 0.003 * k[6]), 4);
        drive (T.h3 - bi * 1.6, -68); c.usePre = true; leak (s.b ? 46 : 54, 1.1, 0.8);
        const double n = noiseDb (k[1], 40, 0.3); c.sn = T.sn + nn[s.a] - (s.b ? 3 : 0) + n; c.noise = n > 150 ? 0 : lin (-18 - c.sn);
        c.wow = k[2] * 0.003 * wf[s.a]; c.flutter = k[3] * 0.003 * wf[s.a]; c.wowHz = 0.7 * (1 + 0.5 * s.a); c.flutterHz = fh[s.a];
        c.echoTime = headDelay[s.a]; c.echo = std::pow (k[4] / 100, 1.3); c.echoFb = k[5] * 0.0088; c.dropRate = k[6] * 0.004; c.dropDepth = 5; c.stopTime = 1.5;
        if (s.type == 6) { c.wow *= 1.3; c.flutter *= 1.5; c.dropRate += 0.15; }                       // cinta fina
        if (s.type == 7) { c.wow *= 1.4; c.flutter *= 1.8; c.dropRate += 0.9; c.dropDepth = 11; }      // cinta vieja
    }
    else
    {
        const double inn = k[5] / 100, wear = k[6] / 100; const double st[3] = { 0.72, 1, 1.15 }; const bool mono = s.type == 7;
        both (Biquad::hp (mono ? 70 : 22, 0.707, sr)); both (Biquad::bell (s.type == 4 ? 70 : 95, s.type == 4 ? 1.6 : 0.5, 0.9, sr));
        const double res = s.b ? 17000 : 12500; if (res < top) both (Biquad::bell (res, s.b ? 1.8 : 1, 2.2, sr));
        add (Biquad(), Biquad::high (8000, -0.4, sr));
        lowpass (T.cut * st[s.a] * (1 - 0.38 * inn) * (1 - 0.3 * wear), 4);
        const double d = inn * 9 + wear * 8 - s.a * 2; drive (T.h3 - 8 + inn * 6 - s.a * 2, T.h3 + d);
        c.mono = mono; c.bassMono = ! mono; leak ((s.b ? 32 : 28) - 5 * wear, 1.5, 0);
        const double n = noiseDb (k[0], 25, 0.24); c.sn = T.sn + n - wear * 6; c.noise = n > 150 ? 0 : lin (-18 - c.sn); c.dust = c.noise * 5;
        const double rough[8] = { 1, 2.6, 0.5, 1.2, 0.8, 1.5, 2, 4 }; c.clickRate = 5 * std::pow (k[1] / 100, 1.4) * rough[s.type]; c.clickAmp = lin (-34 + k[1] * 0.2);
        c.rumble = k[2] < 0.5f ? 0 : lin (-84 + k[2] * 0.4); const double rpm = discRpm[s.type];
        c.wowHz = rpm / 60; c.wow = k[3] * 0.005 * (s.type == 6 ? 2 : 1); c.flutter = k[4] * 0.003 * (s.type == 6 ? 2 : 1); c.flutterHz = 7; c.stopTime = 1.4;
    }
    return c;
}
} // namespace fm
