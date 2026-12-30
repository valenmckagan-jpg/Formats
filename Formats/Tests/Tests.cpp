// Pruebas del motor y de la pantalla. No forman parte del plugin.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <iostream>
using namespace juce;
static int fails = 0;
static void check (bool ok, const String& what) { std::cout << (ok ? "ok    " : "FALLA ") << what << std::endl; if (! ok) ++fails; }
static void set (FormatsProcessor& p, const String& id, float v) { auto* q = p.state.getParameter (id); jassert (q); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static void clean (FormatsProcessor& p, int f)
{   // sin ruido, wow ni eventos al azar
    set (p, "formato", (float) f); const int zero[4][6] = { { 1, 2, 3, 4, -1, -1 }, { 1, 2, 3, 5, 4, 6 }, { 1, 2, 3, 6, -1, -1 }, { 0, 1, 2, 3, 4, 6 } }; for (int z : zero[f]) if (z >= 0) set (p, FormatsProcessor::knobId (f, z), 0);
}
static AudioBuffer<float> tone (double sr, double f, float a, int n, bool leftOnly = false) { AudioBuffer<float> b (2, n); for (int i = 0; i < n; ++i) { const float v = a * (float) std::sin (MathConstants<double>::twoPi * f * i / sr); b.setSample (0, i, v); b.setSample (1, i, leftOnly ? 0 : v); } return b; }
static void run (FormatsProcessor& p, AudioBuffer<float>& b, int block = 512) { MidiBuffer m; for (int i = 0; i < b.getNumSamples(); i += block) { const int n = jmin (block, b.getNumSamples() - i); float* c[2] = { b.getWritePointer (0, i), b.getWritePointer (1, i) }; AudioBuffer<float> v (c, 2, n); p.processBlock (v, m); } }
static double level (const AudioBuffer<float>& b, int ch, double sr, double f, int from) { std::complex<double> s; double wsum = 0; const int n = b.getNumSamples() - from; for (int i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos (MathConstants<double>::twoPi * i / n); s += w * b.getSample (ch, from + i) * std::polar (1.0, -MathConstants<double>::twoPi * f * i / sr); wsum += w; } return 20 * std::log10 (std::max (1e-9, 2 * std::abs (s) / wsum)); }
static double rmsDb (const AudioBuffer<float>& b, int ch, int from) { double e = 0; for (int i = from; i < b.getNumSamples(); ++i) e += (double) b.getSample (ch, i) * b.getSample (ch, i); return 10 * std::log10 (std::max (1e-20, e / (b.getNumSamples() - from))); }

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui; const String out = argc > 1 ? argv[1] : "."; const char* nm[4] = { "CD", "casete", "reel", "vinilo" };
    for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        { FormatsProcessor p; p.prepareToPlay (sr, 512); set (p, "emulacion", 0); p.reset(); auto b = tone (sr, 997, 0.5f, (int) sr); auto o = b; run (p, b); double worst = 0; const int l = p.getLatencySamples(); for (int i = l; i < b.getNumSamples(); ++i) worst = std::max (worst, (double) std::abs (b.getSample (0, i) - o.getSample (0, i - l))); check (worst < 1e-6, "Original deja la mezcla intacta a " + String (sr) + ", demora " + String (l)); }
        for (int f = 0; f < 4; ++f)
        {
            FormatsProcessor p; clean (p, f); p.prepareToPlay (sr, 512); const auto cfg = fm::makeConfig (p.settings(), sr); double worst = 0, at = 0;
            for (double hz : { 40.0, 100.0, 1000.0, 5000.0, 10000.0, 15000.0, 18000.0 }) { p.reset(); auto b = tone (sr, hz, 0.01f, (int) (sr * 0.8)); run (p, b); const double got = level (b, 0, sr, hz, (int) (sr * 0.3)) + 40; const double leak = cfg.bassMono ? 20 * std::log10 (1 + cfg.leak0) : 20 * std::log10 (1 + std::pow (10, -cfg.separation (hz, sr) / 20)); const double want = cfg.respDb (hz, 0, sr) + (cfg.mono ? 0 : leak); if (want > -40 && std::abs (got - want) > std::abs (worst)) { worst = got - want; at = hz; } }
            check (std::abs (worst) < 0.6, String (nm[f]) + " " + String (sr) + ": la curva dibujada coincide con el audio, desvio " + String (worst, 2) + " dB en " + String (at));
            p.reset(); auto b = tone (sr, 1000, 0.5f, (int) (sr * 0.8)); run (p, b); const auto h = cfg.harmonics (0, sr); const int from = (int) (sr * 0.3); const double f0 = level (b, 0, sr, 1000, from), h2 = level (b, 0, sr, 2000, from) - f0, h3 = level (b, 0, sr, 3000, from) - f0;
            const int dom = f == 3 ? 0 : 1; const double got = dom ? h3 : h2; check (f == 0 || std::abs (got - h[(size_t) dom]) < 1.0, String (nm[f]) + ": armonico dominante H" + String (dom + 2) + " medido " + String (got, 1) + " dB, dibujado " + String (h[(size_t) dom], 1));
            p.reset(); b = tone (sr, 1000, 0.05f, (int) (sr * 0.8), true); run (p, b); const double sep = level (b, 0, sr, 1000, from) - level (b, 1, sr, 1000, from); check (std::abs (sep - cfg.separation (1000, sr)) < 1.0, String (nm[f]) + ": separacion medida " + String (sep, 1) + ", dibujada " + String (cfg.separation (1000, sr), 1));
        }
    }
    for (int f = 0; f < 4; ++f)
    {
        FormatsProcessor p; clean (p, f); const auto& q = fm::formats[f]; for (int k = 0; k < 8; ++k) if (String (q.knobs[k].name) == "Noise") set (p, FormatsProcessor::knobId (f, k), q.knobs[k].def);
        p.prepareToPlay (48000, 256); AudioBuffer<float> b (2, 96000); b.clear(); run (p, b); const auto c = fm::makeConfig (p.settings(), 48000); const double want = f == 0 ? -3 - c.sn : -18 - c.sn, got = rmsDb (b, 0, 20000);
        check (std::abs (got - want) < (f == 3 ? 4 : 2.0), String (nm[f]) + ": ruido " + String (got, 1) + " dBFS, esperado " + String (want, 1));
    }
    {   // wow: variacion de afinacion
        FormatsProcessor p; clean (p, 1); set (p, "casete_k2", 100); p.prepareToPlay (48000, 512); auto b = tone (48000, 3000, 0.1f, 48000 * 4); run (p, b); double lo = 1e9, hi = 0; int last = -1; double lastPos = 0; std::vector<double> pos;
        for (int i = 24000; i < b.getNumSamples() - 1; ++i) { const float a = b.getSample (0, i), c = b.getSample (0, i + 1); if (a < 0 && c >= 0) pos.push_back (i + a / (a - c)); } ignoreUnused (last, lastPos);
        for (size_t i = 100; i < pos.size(); i += 20) { const double hz = 100 * 48000 / (pos[i] - pos[i - 100]); lo = std::min (lo, hz); hi = std::max (hi, hz); } const double dev = (hi - lo) / 2 / 3000 * 100; check (dev > 0.3 && dev < 0.75, "wow al maximo: desvio de " + String (dev, 2) + " %");
    }
    for (int t = 0; t < 8; ++t) { FormatsProcessor p; clean (p, 2); set (p, "reel_tipo", (float) t); set (p, "reel_k6", 0); p.prepareToPlay (48000, 512); const auto c = fm::makeConfig (p.settings(), 48000); auto b = tone (48000, 1000, 0.5f, 38400); run (p, b); const double f0 = level (b, 0, 48000, 1000, 14400), h3 = level (b, 0, 48000, 3000, 14400) - f0; check (t >= 6 || std::abs (h3 - c.harmonics (0, 48000)[1]) < 1, String::fromUTF8 (fm::formats[2].types[t].name) + ": H3 " + String (h3, 1) + " dB, 15 kHz " + String (c.respDb (15000, 0, 48000), 1) + " dB, ruido " + String (c.sn, 0)); }
    for (int t = 0; t < 8; ++t) { FormatsProcessor p; clean (p, 3); set (p, "vinilo_tipo", (float) t); p.prepareToPlay (48000, 512); const auto c = fm::makeConfig (p.settings(), 48000); auto b = tone (48000, 1000, 0.5f, 38400); run (p, b); const double h2 = level (b, 0, 48000, 2000, 14400) - level (b, 0, 48000, 1000, 14400); check (std::abs (h2 - c.harmonics (0, 48000)[0]) < 1, String::fromUTF8 (fm::formats[3].types[t].name) + ": H2 " + String (h2, 1) + " dB, 15 kHz " + String (c.respDb (15000, 0, 48000), 1) + " dB, ruido " + String (c.sn, 0)); }
    {   // frenado y arranque
        FormatsProcessor p; clean (p, 2); p.prepareToPlay (48000, 512); auto b = tone (48000, 440, 0.3f, 48000); run (p, b); set (p, "marcha", 0); b = tone (48000, 440, 0.3f, 48000 * 3); run (p, b); AudioBuffer<float> tail (2, 24000); for (int c = 0; c < 2; ++c) tail.copyFrom (c, 0, b, c, 48000 * 3 - 24000, 24000); check (tail.getMagnitude (0, 24000) == 0, "frenado: termina en silencio");
        float jump = 0; for (int i = 1; i < b.getNumSamples(); ++i) jump = std::max (jump, std::abs (b.getSample (0, i) - b.getSample (0, i - 1))); check (jump < 0.05f, "frenado sin saltos: " + String (jump, 3)); set (p, "marcha", 1); b = tone (48000, 440, 0.3f, 48000 * 3); run (p, b); check (std::abs (rmsDb (b, 0, 96000) + 13.5) < 1.0, "arranque: vuelve al nivel, " + String (rmsDb (b, 0, 96000), 1));
    }
    {   // delay del reel: demora real segun IPS
        for (int ips = 0; ips < 3; ++ips) { FormatsProcessor p; clean (p, 2); set (p, "reel_a", (float) ips); set (p, "reel_k4", 100); set (p, "reel_k5", 0); p.prepareToPlay (48000, 512); AudioBuffer<float> b (2, 48000); b.clear(); for (int i = 0; i < 40; ++i) for (int c = 0; c < 2; ++c) b.setSample (c, 100 + i, 0.5f); run (p, b); const int d = 100 + p.getLatencySamples(); int at = 0; float pk = 0; for (int i = d + 1500; i < 48000; ++i) if (std::abs (b.getSample (0, i)) > pk) { pk = std::abs (b.getSample (0, i)); at = i; } check (std::abs ((at - d) / 48.0 - fm::headDelay[ips] * 1000) < 4 && pk > 0.05f, "delay a IPS " + String (ips) + ": " + String ((at - d) / 48.0, 0) + " ms"); }
        FormatsProcessor p; clean (p, 2); set (p, "reel_k4", 100); set (p, "reel_k5", 100); p.prepareToPlay (48000, 512); auto b = tone (48000, 300, 0.7f, 48000 * 8); run (p, b); check (b.getMagnitude (0, b.getNumSamples()) < 4, "ecos al maximo: no se dispara, pico " + String (b.getMagnitude (0, b.getNumSamples()), 2));
    }
    {   // todo al extremo y cambios bruscos
        FormatsProcessor p; p.prepareToPlay (44100, 333); Random r (3); double peak = 0; bool finite = true; const auto t0 = Time::getMillisecondCounterHiRes(); MidiBuffer m;
        for (int i = 0; i < 3000; ++i) { if (i % 7 == 0) { auto& ps = p.getParameters(); auto* q = ps[r.nextInt (ps.size())]; if (! q->getName (30).startsWith ("Output")) q->setValueNotifyingHost (r.nextFloat()); } AudioBuffer<float> b (2, 1 + r.nextInt (333)); for (int c = 0; c < 2; ++c) for (int s = 0; s < b.getNumSamples(); ++s) b.setSample (c, s, r.nextFloat() * 1.6f - 0.8f); p.processBlock (b, m); peak = std::max (peak, (double) b.getMagnitude (0, b.getNumSamples())); for (int c = 0; c < 2; ++c) for (int s = 0; s < b.getNumSamples(); ++s) finite = finite && std::isfinite (b.getSample (c, s)); }
        check (finite && peak < 12, "cambios al azar: sin errores, pico " + String (peak, 2)); ignoreUnused (t0);
    }
    for (int f = 0; f < 4; ++f) { FormatsProcessor p; set (p, "formato", (float) f); p.prepareToPlay (48000, 512); auto b = tone (48000, 200, 0.3f, 48000 * 10); const auto t0 = Time::getMillisecondCounterHiRes(); run (p, b); std::cout << "      CPU " << nm[f] << ": " << String ((Time::getMillisecondCounterHiRes() - t0) / 100, 2) << " %" << std::endl; }
    { FormatsProcessor p, q; set (p, "formato", 3); set (p, "vinilo_k1", 77); p.state.state.setProperty ("skin", 1, nullptr); MemoryBlock m; p.getStateInformation (m); q.setStateInformation (m.getData(), (int) m.getSize()); check (std::abs (*q.state.getRawParameterValue ("vinilo_k1") - 77) < 0.01f && q.settings().fmt == 3 && (int) q.state.state["skin"] == 1, "guarda y recupera el proyecto"); }
    { bool ok = true; for (int k = 0; k < 8; ++k) for (float v : { 0.0f, 20.0f, 50.0f, 100.0f }) if (k != fm::POS) ok = ok && std::abs (FormatsProcessor::knobValue (k, FormatsProcessor::knobText (k, v)) - v) < 7; check (ok, "los valores escritos se leen bien"); }
    // capturas de la pantalla
    for (int i = 0; i < 6; ++i)
    {
        FormatsProcessor p; const int f[6] = { 1, 0, 2, 3, 1, 2 }; set (p, "formato", (float) f[i]); if (i == 1) set (p, "marcha", 0); if (i == 4) { set (p, "casete_tipo", 2); set (p, "casete_a", 1); } p.state.state.setProperty ("skin", i >= 4 ? 1 : 0, nullptr); p.state.state.setProperty ("vista", i % 3, nullptr); p.prepareToPlay (48000, 512);
        std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); e->setSize (i == 5 ? 800 : 1200, i == 5 ? 641 : 962); for (int j = 0; j < 40; ++j) { auto b = tone (48000, 220, 0.35f, 1600); run (p, b); static_cast<FormatsEditor*> (e.get())->refresh(); }
        const auto im = e->createComponentSnapshot (e->getLocalBounds()); File g (File::getCurrentWorkingDirectory().getChildFile (out).getChildFile ("ui" + String (i) + ".png")); g.deleteFile(); FileOutputStream os (g); PNGImageFormat().writeImageToStream (im, os);
        if (i == 0) { const auto t0 = Time::getMillisecondCounterHiRes(); for (int j = 0; j < 20; ++j) e->createComponentSnapshot (e->getLocalBounds()); std::cout << "      pantalla completa: " << String ((Time::getMillisecondCounterHiRes() - t0) / 20, 1) << " ms" << std::endl; }
    }
    for (int i = 0; i < 16; ++i)   // un equipo por cada tipo de cinta y de disco
    {
        FormatsProcessor p; const int f = i < 8 ? 2 : 3; set (p, "formato", (float) f); set (p, FormatsProcessor::id (f, "tipo"), (float) (i % 8)); p.state.state.setProperty ("skin", i % 2, nullptr); p.prepareToPlay (48000, 512); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); e->setSize (900, 722);
        const auto im = e->createComponentSnapshot (e->getLocalBounds()); File g (File::getCurrentWorkingDirectory().getChildFile (out).getChildFile ("tipo" + String (i) + ".png")); g.deleteFile(); FileOutputStream os (g); PNGImageFormat().writeImageToStream (im, os);
    }
    std::cout << (fails ? "FALLAS: " + String (fails) : String ("TODO BIEN")) << std::endl; return fails;
}
