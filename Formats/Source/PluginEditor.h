#pragma once
#include "PluginProcessor.h"

struct Skin { juce::Colour ink, sub, edge, keyTop, keyBottom, downTop, downBottom, led, ledOff, lip; float shine; };

// Imagenes y tipografias. Se cargan una sola vez, aunque haya varias ventanas abiertas.
struct Assets
{
    Assets();
    juce::Image image (const juce::String& name);
    juce::Font font (float px, int weight = 400) const, brand (float px) const;
    juce::Typeface::Ptr regular, medium, semi, michroma;
private:
    std::map<juce::String, juce::Image> cache;
};

class FormatsEditor;

struct Key : juce::Button
{
    void setStyle (int s) { if (s != style) { style = s; repaint(); } }
    Key (FormatsEditor& o, int s) : juce::Button ({}), ed (o), style (s) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintButton (juce::Graphics&, bool, bool) override;
    void set (const juce::String& t, const juce::String& s = {}) { if (t != title || s != sub) { title = t; sub = s; setButtonText (t); setTitle (t); repaint(); } }
    enum { Dot, Plain, Bar, Source, Screen };
    FormatsEditor& ed; int style; bool lit = false; juce::String title, sub;
};

struct Dial : juce::Component, juce::SettableTooltipClient
{
    Dial (FormatsEditor& o, bool b) : ed (o), big (b) { setWantsKeyboardFocus (true); setRepaintsOnMouseActivity (false); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;
    void focusGained (FocusChangeType) override { repaint(); }
    void focusLost (FocusChangeType) override { repaint(); }
    void mouseMove (const juce::MouseEvent& e) override { setMouseCursor (onKnob (e.position) ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor); }
    void bind (juce::RangedAudioParameter*, const juce::String& name, const juce::String& extra);
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;
    void edit(); void nudge (float); juce::String value() const;
    bool onKnob (juce::Point<float> p) const { return p.getDistanceFrom (centre()) < (big ? 46.0f : 27.0f); }
    juce::Point<float> centre() const { return big ? juce::Point<float> (72, 72) : juce::Point<float> (37, 38); }
    FormatsEditor& ed; bool big; juce::RangedAudioParameter* param = nullptr; juce::String name, extra, shown; float last = -1, start = 0; bool dragging = false; std::unique_ptr<juce::TextEditor> box;
};

struct Hero : juce::Component
{
    explicit Hero (FormatsEditor& o) : ed (o) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override; void tick (double dt);
    juce::Rectangle<float> place (int x0, int y0, int x1, int y1) const { return { x0 * sx, y0 * sy, (x1 - x0) * sx, (y1 - y0) * sy }; }
    static constexpr float sx = 1120.0f / 1945.0f, sy = 411.0f / 714.0f;
    FormatsEditor& ed; double angle = 0, speed = 1; int frame = 0; float bar[2] {}, vu[2] {}; int seg[2] { -1, -1 }; juce::Image label; int labelPx = 0, labelType = -1;
};

struct DbMeter : juce::Component
{
    explicit DbMeter (FormatsEditor&); void paint (juce::Graphics&) override; void resized() override; void tick (double dt); void clear();
    static float x (float db) { return 124 + 740 * juce::jlimit (0.0f, 1.0f, (db + 60) / 60); }
    FormatsEditor& ed; Key in, out, reset; int tap = 1; struct Ch { float rms = -120, peak = -120, hold = -120, top = -120; double wait = 0; } ch[2]; juce::String text[4];
};

struct Scope : juce::Component
{
    explicit Scope (FormatsEditor&); void paint (juce::Graphics&) override; void resized() override; void rebuild();
    FormatsEditor& ed; std::unique_ptr<Key> tabs[3]; int view = 0; fm::Settings s; double sr = 48000; bool ready = false; std::vector<float> l, r; std::array<double, 6> h {}; juce::String reads[5];
};

struct Panel : juce::Component { explicit Panel (FormatsEditor& o) : ed (o) {} void paint (juce::Graphics&) override; FormatsEditor& ed; };

class FormatsEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit FormatsEditor (FormatsProcessor&);
    ~FormatsEditor() override;
    void resized() override; void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff1c1d1f)); }
    void refresh();                                       // lee los parametros y mueve medidores e imagenes
    const Skin& skin() const; int skinIndex() const { return skinN; }
    void choose (const juce::String& id, float v); void setProp (const char*, int); int prop (const char*, int def) const;
    juce::Image scaled (const juce::String& name, float w, float h, float scale);   // copia ya reducida al tamaño de la pantalla
    struct Level { float peak = -120, rms = -120; } raws[2][2], levels[2];
    FormatsProcessor& proc; juce::SharedResourcePointer<Assets> art; fm::Settings now;
private:
    void timerCallback() override { refresh(); }
    void build(); void sync();
    static constexpr int W = 1200, H = 962;
    int skinN = 0, builtFmt = -1; double lastT = 0; juce::String header; std::map<juce::String, juce::Image> reduced; juce::String tags[2];
    Panel panel; Hero hero; DbMeter meter; Scope scope; Key emu, orig, stop, alu, black; std::unique_ptr<Key> source[4], type[8], a[3], b[2]; Dial input, output; std::unique_ptr<Dial> dial[8]; juce::TooltipWindow tips { this, 700 };
    friend struct Panel; friend struct Hero; friend struct DbMeter; friend struct Scope;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FormatsEditor)
};
