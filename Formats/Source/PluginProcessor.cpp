#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;

String FormatsProcessor::knobText (int kind, float v)
{
    switch (kind)
    {
        case fm::BIAS: { const float b = v * 0.12f - 6; return (b > 0.04f ? "+" : "") + String (std::abs (b) < 0.05f ? 0.0f : b, 1); }
        case fm::WOW5: return String (v * 0.005f, 2) + " %";
        case fm::WOW3: return String (v * 0.003f, 2) + " %";
        case fm::AZI:  return String (roundToInt (v * 0.6f)) + String::fromUTF8 ("′");
        case fm::BITS: return String (roundToInt (4 + v * 0.12f));
        case fm::JIT:  return String (roundToInt (v * v * 0.04f)) + " ns";
        case fm::WOWT: return String (fm::wowPc (v), 2) + " %";
        case fm::FLUT: return String (fm::flutPc (v), 2) + " %";
        case fm::POS:  return v < 34 ? "Borde" : (v < 67 ? "Medio" : "Centro");
        default:       return String (roundToInt (v)) + " %";
    }
}
float FormatsProcessor::knobValue (int kind, const String& text)
{
    const auto t = text.trim().replaceCharacter (',', '.'); const float x = t.retainCharacters ("0123456789.-").getFloatValue(); float v = x;
    switch (kind)
    {
        case fm::BIAS: v = (x + 6) / 0.12f; break;
        case fm::WOW5: v = x / 0.005f; break;
        case fm::WOW3: v = x / 0.003f; break;
        case fm::AZI:  v = x / 0.6f; break;
        case fm::BITS: v = (x - 4) / 0.12f; break;
        case fm::JIT:  v = std::sqrt (jmax (0.0f, x) / 0.04f); break;
        case fm::WOWT: v = 100 * std::sqrt (jmax (0.0f, x) / 2.5f); break;
        case fm::FLUT: v = 100 * std::sqrt (jmax (0.0f, x) / 1.5f); break;
        case fm::POS:  if (t.startsWithIgnoreCase ("b")) v = 0; else if (t.startsWithIgnoreCase ("m")) v = 50; else if (t.startsWithIgnoreCase ("c")) v = 100; break;
        default: break;
    }
    return jlimit (0.0f, 100.0f, v);
}

AudioProcessorValueTreeState::ParameterLayout FormatsProcessor::layout()
{
    AudioProcessorValueTreeState::ParameterLayout l; const auto u = [] (const char* s) { return String::fromUTF8 (s); };
    StringArray names; for (auto& f : fm::formats) names.add (u (f.name));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "formato", 1 }, "Formato", names, fm::CASETE));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "emulacion", 1 }, u ("Emulación"), true));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "marcha", 1 }, "Marcha", true));
    const char* gains[2][2] = { { "input", "Input" }, { "output", "Output" } };
    for (auto& q : gains)
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { q[0], 1 }, q[1], NormalisableRange<float> (-12, 12, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel ("dB")
            .withStringFromValueFunction ([] (float v, int) { return (v > 0.04f ? "+" : "") + String (std::abs (v) < 0.05f ? 0.0f : v, 1) + " dB"; }).withValueFromStringFunction ([] (const String& t) { return t.replaceCharacter (',', '.').retainCharacters ("0123456789.-").getFloatValue(); })));
    for (int f = 0; f < 4; ++f)
    {
        const auto& q = fm::formats[f]; auto g = std::make_unique<AudioProcessorParameterGroup> (q.id, u (q.name), " | "); const auto pre = u (q.name) + ": "; StringArray t, a, b;
        for (int i = 0; i < q.nTypes; ++i) t.add (u (q.types[i].name)); for (int i = 0; i < q.nA; ++i) a.add (u (q.a[i])); for (int i = 0; i < q.nB; ++i) b.add (u (q.b[i]));
        g->addChild (std::make_unique<AudioParameterChoice> (ParameterID { id (f, "tipo"), 1 }, pre + u (q.typeTitle), t, q.defType));
        g->addChild (std::make_unique<AudioParameterChoice> (ParameterID { id (f, "a"), 1 }, pre + u (q.optA), a, q.defA));
        g->addChild (std::make_unique<AudioParameterChoice> (ParameterID { id (f, "b"), 1 }, pre + u (q.optB), b, q.defB));
        for (int k = 0; k < 8; ++k) { const int kind = q.knobs[k].kind; g->addChild (std::make_unique<AudioParameterFloat> (ParameterID { knobId (f, k), 1 }, pre + u (q.knobs[k].name), NormalisableRange<float> (0, 100), q.knobs[k].def,
            AudioParameterFloatAttributes().withStringFromValueFunction ([kind] (float v, int) { return knobText (kind, v); }).withValueFromStringFunction ([kind] (const String& s) { return knobValue (kind, s); }))); }
        l.add (std::move (g));
    }
    return l;
}

FormatsProcessor::FormatsProcessor() : AudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo()).withOutput ("Output", AudioChannelSet::stereo())), state (*this, nullptr, "Formats", layout())
{
    const auto p = [this] (const String& i) { auto* r = state.getRawParameterValue (i); jassert (r != nullptr); return r; };
    fmtP = p ("formato"); emuP = p ("emulacion"); runP = p ("marcha"); inP = p ("input"); outP = p ("output");
    for (int f = 0; f < 4; ++f) { raw[f].type = p (id (f, "tipo")); raw[f].a = p (id (f, "a")); raw[f].b = p (id (f, "b")); for (int k = 0; k < 8; ++k) raw[f].k[k] = p (knobId (f, k)); }
}

fm::Settings FormatsProcessor::settings() const
{
    fm::Settings s; s.fmt = jlimit (0, 3, roundToInt (fmtP->load())); const auto& r = raw[s.fmt]; s.type = roundToInt (r.type->load()); s.a = roundToInt (r.a->load()); s.b = roundToInt (r.b->load());
    for (size_t k = 0; k < 8; ++k) s.k[k] = r.k[k]->load(); s.inDb = inP->load(); s.outDb = outP->load(); s.emu = emuP->load() > 0.5f; s.run = runP->load() > 0.5f; return s;
}

bool FormatsProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto o = l.getMainOutputChannelSet(); return o == l.getMainInputChannelSet() && (o == AudioChannelSet::stereo() || o == AudioChannelSet::mono()); }

void FormatsProcessor::prepareToPlay (double r, int n)
{
    rate = r; block = n; work.setSize (2, jmax (1, n)); engine.prepare (r); setLatencySamples (engine.latency()); meanOut[0] = meanOut[1] = 0;
}

void FormatsProcessor::meterOut (const AudioBuffer<float>& b)
{
    const int chans = jmin (2, getTotalNumOutputChannels()), n = b.getNumSamples(); const double a = 1 - std::exp (-1 / (0.3 * rate.load()));
    for (int c = 0; c < 2; ++c)
    {
        const auto* d = b.getReadPointer (jmin (c, chans - 1)); float pk = 0; double m = meanOut[c]; for (int i = 0; i < n; ++i) { pk = jmax (pk, std::abs (d[i])); m += a * ((double) d[i] * d[i] - m); }
        meanOut[c] = m; auto& t = meters[1][c]; if (pk > t.peak.load()) t.peak = pk; t.mean = (float) m;
    }
}

void FormatsProcessor::processBlock (AudioBuffer<float>& b, MidiBuffer&)
{
    ScopedNoDenormals nd; const int n = b.getNumSamples(), chans = getTotalNumInputChannels(); if (n == 0 || chans == 0) return;
    const auto s = settings(); if (work.getNumSamples() < 1) return;
    if (chans >= 2) { float* io[2] = { b.getWritePointer (0), b.getWritePointer (1) }; engine.process (io, n, s); }
    else for (int p = 0; p < n;) { const int m = jmin (work.getNumSamples(), n - p); for (int c = 0; c < 2; ++c) work.copyFrom (c, 0, b, 0, p, m); float* io[2] = { work.getWritePointer (0), work.getWritePointer (1) }; engine.process (io, m, s); b.copyFrom (0, p, work, 0, 0, m); p += m; }
    for (int c = 0; c < 2; ++c) { auto& t = meters[0][c]; if (engine.inPeak[c] > t.peak.load()) t.peak = engine.inPeak[c]; engine.inPeak[c] = 0; t.mean = engine.meanIn[c]; }
    meterOut (b);
}

void FormatsProcessor::processBlockBypassed (AudioBuffer<float>& b, MidiBuffer&)
{   // igual que Original: sin tocar el sonido, pero con la misma demora
    ScopedNoDenormals nd; auto s = settings(); s.emu = false; const int n = b.getNumSamples(); if (n == 0 || getTotalNumInputChannels() == 0) return;
    if (getTotalNumInputChannels() >= 2) { float* io[2] = { b.getWritePointer (0), b.getWritePointer (1) }; engine.process (io, n, s); }
    else for (int p = 0; p < n;) { const int m = jmin (work.getNumSamples(), n - p); for (int c = 0; c < 2; ++c) work.copyFrom (c, 0, b, 0, p, m); float* io[2] = { work.getWritePointer (0), work.getWritePointer (1) }; engine.process (io, m, s); b.copyFrom (0, p, work, 0, 0, m); p += m; }
}

void FormatsProcessor::getStateInformation (MemoryBlock& m) { if (auto x = state.copyState().createXml()) copyXmlToBinary (*x, m); }
void FormatsProcessor::setStateInformation (const void* d, int n) { if (auto x = getXmlFromBinary (d, n)) if (x->hasTagName (state.state.getType())) state.replaceState (ValueTree::fromXml (*x)); }
AudioProcessorEditor* FormatsProcessor::createEditor() { return new FormatsEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FormatsProcessor(); }
