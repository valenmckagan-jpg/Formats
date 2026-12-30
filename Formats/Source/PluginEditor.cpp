#include "PluginEditor.h"
#include "BinaryData.h"
using namespace juce;
using RF = Rectangle<float>;
static String u (const char* s) { return String::fromUTF8 (s); }

namespace
{
const Colour vfd (0xff7fd0ff), amber (0xffffb25c), red (0xffff5a4a), glass (0xff05070a), dim (0xff8fb4cc), pale (0xffd6efff), dark (0xff07121a), grid (0xff1b2c39);
const Skin skins[2] = {
    { Colour (0xff17191c), Colour (0xff33363a), Colour (0xff55585b), Colour (0xffe9e9e5), Colour (0xffbcbcb7), Colour (0xffa3a39f), Colour (0xffbdbdb8), Colour (0xffff5a1f), Colour (0xff6a5a52), Colours::white.withAlpha (0.6f), 1.0f },
    { Colour (0xffeceae4), Colour (0xffb9b7b1), Colour (0xff08090a), Colour (0xff3b3e43), Colour (0xff212327), Colour (0xff0c0d0f), Colour (0xff17191c), Colour (0xffff6a2a), Colour (0xff6d6a66), Colours::white.withAlpha (0.14f), 0.18f } };
// posiciones de cada pieza animada dentro de la foto de 1945 x 714
const int bayR[4] = { 248, 175, 670, 441 }, tapeR[4] = { 773, 493, 951, 548 }, nrR[4] = { 1001, 493, 1179, 548 }, hubR[4] = { 298, 208, 623, 372 }, litR[4] = { 823, 175, 1382, 264 }, reelsR[4] = { 580, 18, 1362, 403 }, discR[4] = { 320, 61, 1252, 594 }, reelR[4] = { 581, 21, 966, 404 }, reelStep[2] = { 396, 0 }, ipsR[4] = { 670, 616, 735, 682 }, labelR[4] = { 632, 192, 943, 379 };
const AffineTransform labelT (0.335591f, -0.013357f, 370.950671f, -0.000000f, 0.190123f, 117.003972f);
const float spindle[3] = { 0.404908f, 0.371472f, 0.401204f };
const float rimXY[80][2] = { { 0.64302f, 0.42112f }, { 0.64119f, 0.39239f }, { 0.63795f, 0.36428f }, { 0.63335f, 0.33693f }, { 0.62746f, 0.31049f }, { 0.62034f, 0.28509f }, { 0.61204f, 0.26084f }, { 0.60264f, 0.23784f }, { 0.59220f, 0.21621f }, { 0.58081f, 0.19602f }, { 0.56853f, 0.17734f }, { 0.55545f, 0.16026f }, { 0.54162f, 0.14483f }, { 0.52714f, 0.13109f }, { 0.51208f, 0.11911f }, { 0.49651f, 0.10890f }, { 0.48051f, 0.10051f }, { 0.46416f, 0.09396f }, { 0.44753f, 0.08927f }, { 0.43070f, 0.08645f }, { 0.41374f, 0.08551f }, { 0.39674f, 0.08645f }, { 0.37977f, 0.08927f }, { 0.36290f, 0.09396f }, { 0.34621f, 0.10051f }, { 0.32978f, 0.10890f }, { 0.31369f, 0.11911f }, { 0.29801f, 0.13109f }, { 0.28283f, 0.14483f }, { 0.26822f, 0.16026f }, { 0.25426f, 0.17734f }, { 0.24102f, 0.19602f }, { 0.22860f, 0.21621f }, { 0.21706f, 0.23784f }, { 0.20648f, 0.26084f }, { 0.19694f, 0.28509f }, { 0.18852f, 0.31049f }, { 0.18127f, 0.33693f }, { 0.17528f, 0.36428f }, { 0.17060f, 0.39239f }, { 0.16730f, 0.42112f }, { 0.16542f, 0.45030f }, { 0.16501f, 0.47976f }, { 0.16611f, 0.50932f }, { 0.16875f, 0.53877f }, { 0.17295f, 0.56793f }, { 0.17871f, 0.59658f }, { 0.18603f, 0.62451f }, { 0.19488f, 0.65150f }, { 0.20524f, 0.67734f }, { 0.21706f, 0.70180f }, { 0.23027f, 0.72469f }, { 0.24481f, 0.74580f }, { 0.26056f, 0.76493f }, { 0.27744f, 0.78190f }, { 0.29532f, 0.79656f }, { 0.31406f, 0.80876f }, { 0.33353f, 0.81838f }, { 0.35356f, 0.82532f }, { 0.37400f, 0.82951f }, { 0.39468f, 0.83091f }, { 0.41543f, 0.82951f }, { 0.43609f, 0.82532f }, { 0.45648f, 0.81838f }, { 0.47643f, 0.80876f }, { 0.49580f, 0.79656f }, { 0.51443f, 0.78190f }, { 0.53217f, 0.76493f }, { 0.54891f, 0.74580f }, { 0.56452f, 0.72469f }, { 0.57891f, 0.70180f }, { 0.59198f, 0.67734f }, { 0.60366f, 0.65150f }, { 0.61389f, 0.62451f }, { 0.62264f, 0.59658f }, { 0.62986f, 0.56793f }, { 0.63555f, 0.53877f }, { 0.63970f, 0.50932f }, { 0.64231f, 0.47976f }, { 0.64341f, 0.45030f } };
const float needle[2][4] = { { 0.386788f, 0.801681f, 0.386678f, 0.738433f }, { 0.440564f, 0.801681f, 0.440506f, 0.738433f } };
void txt (Graphics& g, const String& s, float x, float y, float w, float h, Justification j) { g.drawText (s, RF (x, y, w, h), j, false); }
}

//==============================================================================
Assets::Assets()
{
    const auto f = [] (const void* d, int n) { return Typeface::createSystemTypefaceFor (d, (size_t) n); };
    regular = f (BinaryData::GeistRegular_ttf, BinaryData::GeistRegular_ttfSize); medium = f (BinaryData::GeistMedium_ttf, BinaryData::GeistMedium_ttfSize); semi = f (BinaryData::GeistSemiBold_ttf, BinaryData::GeistSemiBold_ttfSize); michroma = f (BinaryData::MichromaRegular_ttf, BinaryData::MichromaRegular_ttfSize);
}
Font Assets::font (float px, int w) const { return Font (FontOptions (w >= 600 ? semi : (w >= 500 ? medium : regular)).withPointHeight (px)); }
Font Assets::brand (float px) const { return Font (FontOptions (michroma).withPointHeight (px)); }
Image Assets::image (const String& name)
{
    auto& i = cache[name]; if (i.isValid()) return i;
    const auto load = [] (const String& file) { int n = 0; const char* d = BinaryData::getNamedResource (file.toRawUTF8(), n); return d != nullptr ? ImageFileFormat::loadFrom (d, (size_t) n) : Image(); };
    i = load (name + "_jpg"); if (! i.isValid()) { i = load (name + "_png"); jassert (i.isValid()); return i; }
    if (const auto m = load (name + "_mask_png"); m.isValid())   // foto y transparencia van por separado para que pesen menos
    {
        const auto c = i.convertedToFormat (Image::RGB), a = m.convertedToFormat (Image::RGB); Image o (Image::ARGB, c.getWidth(), c.getHeight(), true); const Image::BitmapData cd (c, Image::BitmapData::readOnly), ad (a, Image::BitmapData::readOnly); Image::BitmapData od (o, Image::BitmapData::writeOnly);
        for (int y = 0; y < o.getHeight(); ++y) for (int x = 0; x < o.getWidth(); ++x) { const auto* p = (const PixelRGB*) cd.getPixelPointer (x, y); const auto al = ((const PixelRGB*) ad.getPixelPointer (x, y))->getGreen(); PixelARGB q (al, p->getRed(), p->getGreen(), p->getBlue()); q.premultiply(); *(PixelARGB*) od.getPixelPointer (x, y) = q; }
        i = o;
    }
    return i;
}

//==============================================================================
void Key::paintButton (Graphics& g, bool over, bool down)
{
    const auto& s = ed.skin(); auto r = getLocalBounds().toFloat(); const auto& art = *ed.art; const bool on = lit || down;
    if (style == Screen)
    {
        if (lit) { g.setColour (vfd); g.fillRoundedRectangle (r, 3); } else if (over) { g.setColour (vfd.withAlpha (0.12f)); g.fillRoundedRectangle (r, 3); }
        g.setColour (lit ? dark : dim); g.setFont (art.font (13, 500)); g.drawText (title, r, Justification::centred, false); if (hasKeyboardFocus (true)) { g.setColour (vfd); g.drawRoundedRectangle (r.reduced (1), 3, 1.5f); } return;
    }
    r = r.reduced (3, 2).withTrimmedBottom (2);
    if (! on) { g.setColour (Colours::black.withAlpha (0.30f)); g.fillRoundedRectangle (r.translated (0, 2).expanded (0.6f, 0), 4); }
    g.setGradientFill (ColourGradient::vertical (on ? s.downTop : s.keyTop, r.getY(), on ? s.downBottom : s.keyBottom, r.getBottom())); g.fillRoundedRectangle (r, 4);
    if (over && ! on) { g.setColour (Colours::white.withAlpha (0.10f)); g.fillRoundedRectangle (r, 4); }
    if (on) { g.setGradientFill (ColourGradient::vertical (Colours::black.withAlpha (0.35f), r.getY(), Colours::transparentBlack, r.getY() + 6)); g.fillRoundedRectangle (r, 4); } else { g.setColour (Colours::white.withAlpha (s.shine)); g.fillRect (r.getX() + 3, r.getY() + 1, r.getWidth() - 6, 1.0f); }
    g.setColour (s.edge); g.drawRoundedRectangle (r.reduced (0.5f), 4, 1);
    const Colour led = lit ? s.led : s.ledOff; g.setColour (led); const float cy = r.getCentreY();
    if (style == Dot) { g.fillEllipse (r.getX() + 13, cy - 3.5f, 7, 7); g.setColour (s.ink); g.setFont (art.font (13, 600)); txt (g, title, r.getX() + 28, r.getY(), r.getWidth() - 30, r.getHeight(), Justification::centredLeft); }
    else if (style == Plain) { g.setColour (s.ink); g.setFont (art.font (13, 600)); g.drawText (title, r, Justification::centred, false); }
    else if (style == Bar) { g.fillRoundedRectangle (r.getCentreX() - 8, r.getY() + 9, 16, 4, 2); g.setColour (s.ink); g.setFont (art.font (12, 600)); txt (g, title, r.getX(), r.getY() + 16, r.getWidth(), r.getHeight() - 20, Justification::centred); }
    else { g.fillEllipse (r.getX() + 10, cy - 4, 8, 8); g.setColour (s.ink); g.setFont (art.font (14, 600)); txt (g, title, r.getX() + 27, cy - 17, r.getWidth() - 28, 18, Justification::centredLeft); g.setColour (s.sub); g.setFont (art.font (12)); txt (g, sub, r.getX() + 27, cy + 1, r.getWidth() - 28, 15, Justification::centredLeft); }
    if (hasKeyboardFocus (true)) { g.setColour (s.led); g.drawRoundedRectangle (r.expanded (1.5f), 5, 1.5f); }
}

//==============================================================================
String Dial::value() const { return param != nullptr ? param->getCurrentValueAsText() : String(); }
void Dial::bind (RangedAudioParameter* p, const String& n, const String& e)
{
    const auto t = p->getCurrentValueAsText(); const float v = p->getValue(); if (p == param && n == name && e == extra && t == shown && std::abs (v - last) < 1e-5f) return;
    if (p != param) box.reset(); param = p; name = n; extra = e; shown = t; last = v; setTitle (n); setTooltip (n == "Azimut" ? u ("Inclinación del cabezal, en minutos de arco") : String()); repaint();
}
void Dial::paint (Graphics& g)
{
    const auto& s = ed.skin(); const auto c = centre(); const float d = big ? 88.0f : 50.0f, r0 = big ? 50.0f : 29.0f, r1 = big ? 56.0f : 34.0f; g.setColour (s.ink);
    for (int i = 0; i < 11; ++i) { const float a = degreesToRadians (-140.0f + 28 * i), sn = std::sin (a), cs = std::cos (a); g.drawLine (c.x + r0 * sn, c.y - r0 * cs, c.x + r1 * sn, c.y - r1 * cs, 1.5f); if (big) { g.setFont (ed.art->font (11, 600)); txt (g, String (i), c.x + 65 * sn - 10, c.y - 65 * cs - 7, 20, 14, Justification::centred); } }
    const auto k = RF (d, d).withCentre (c); g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.5f), c.x, c.y + 3, Colours::transparentBlack, c.x + d * 0.56f, c.y + 3, true)); g.fillEllipse (k.expanded (4).translated (0, 3));
    const auto im = ed.art->image (ed.skinIndex() ? "knob1" : "knob0"); const int w = im.getWidth() / 7, h = im.getHeight() / 6, n = jlimit (0, 40, roundToInt (last * 40)); Path clip; clip.addEllipse (k);
    { Graphics::ScopedSaveState ss (g); g.reduceClipRegion (clip); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (im, roundToInt (k.getX()), roundToInt (k.getY()), roundToInt (d), roundToInt (d), (n % 7) * w, (n / 7) * h, w, h); }
    if (hasKeyboardFocus (true)) { g.setColour (s.led); g.drawEllipse (k.expanded (1.5f), 1.5f); }
    const float tx = big ? 148.0f : 76.0f, ty = big ? 46.0f : 20.0f, tw = (float) getWidth() - tx; g.setColour (s.ink); g.setFont (ed.art->font (big ? 14.0f : 13.0f, 600)); txt (g, name, tx, ty, tw, 18, Justification::centredLeft);
    g.setFont (ed.art->font (big ? 14.0f : 13.0f, 500)); if (box == nullptr) txt (g, shown, tx, ty + 18, tw, 18, Justification::centredLeft); g.setColour (s.sub); g.setFont (ed.art->font (12)); txt (g, extra, tx, ty + 36, tw, 15, Justification::centredLeft);
}
void Dial::mouseDown (const MouseEvent& e) { dragging = param != nullptr && onKnob (e.position); if (dragging) { start = param->getValue(); param->beginChangeGesture(); } }
void Dial::mouseDrag (const MouseEvent& e) { if (dragging) param->setValueNotifyingHost (jlimit (0.0f, 1.0f, start - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1200.0f : 160.0f))); }
void Dial::mouseUp (const MouseEvent& e) { if (dragging) { param->endChangeGesture(); dragging = false; } else if (! onKnob (e.position) && e.position.y > (big ? 60.0f : 36.0f) && ! e.mouseWasDraggedSinceMouseDown()) edit(); }
void Dial::mouseDoubleClick (const MouseEvent& e) { if (param != nullptr && onKnob (e.position)) nudge (param->getDefaultValue() - param->getValue()); }
void Dial::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) { if (onKnob (e.position)) nudge ((w.isReversed ? -w.deltaY : w.deltaY) * 0.1f); }
bool Dial::keyPressed (const KeyPress& k) { if (k == KeyPress::upKey || k == KeyPress::rightKey) nudge (0.025f); else if (k == KeyPress::downKey || k == KeyPress::leftKey) nudge (-0.025f); else if (k == KeyPress::returnKey) edit(); else return false; return true; }
void Dial::nudge (float d) { if (param == nullptr) return; param->beginChangeGesture(); param->setValueNotifyingHost (jlimit (0.0f, 1.0f, param->getValue() + d)); param->endChangeGesture(); }
void Dial::edit()
{
    if (param == nullptr) return; box = std::make_unique<TextEditor>(); const auto& s = ed.skin(); box->setFont (ed.art->font (13, 500)); box->setColour (TextEditor::backgroundColourId, s.keyTop); box->setColour (TextEditor::textColourId, s.ink); box->setColour (TextEditor::outlineColourId, s.led); box->setColour (TextEditor::focusedOutlineColourId, s.led); box->setColour (CaretComponent::caretColourId, s.ink); box->setIndents (4, 2); box->applyFontToAllText (box->getFont());
    box->setText (shown, false); addAndMakeVisible (*box); box->setBounds (big ? 145 : 73, big ? 62 : 36, jmin (72, getWidth() - (big ? 145 : 73)), 22); box->grabKeyboardFocus(); box->selectAll();
    const auto close = [safe = Component::SafePointer<Dial> (this)] (bool ok) { MessageManager::callAsync ([safe, ok] { if (safe == nullptr || safe->box == nullptr) return; const auto t = safe->box->getText(); safe->box.reset(); if (ok && t.isNotEmpty() && safe->param != nullptr) safe->nudge (safe->param->getValueForText (t) - safe->param->getValue()); safe->repaint(); }); };
    box->onReturnKey = [close] { close (true); }; box->onFocusLost = [close] { close (true); }; box->onEscapeKey = [close] { close (false); }; repaint();
}
std::unique_ptr<AccessibilityHandler> Dial::createAccessibilityHandler()
{
    struct Val : AccessibilityValueInterface
    {
        explicit Val (Dial& o) : d (o) {}
        bool isReadOnly() const override { return d.param == nullptr; }
        double getCurrentValue() const override { return d.param != nullptr ? d.param->getValue() : 0; }
        String getCurrentValueAsString() const override { return d.value(); }
        void setValue (double v) override { if (d.param != nullptr) d.nudge ((float) v - d.param->getValue()); }
        void setValueAsString (const String& t) override { if (d.param != nullptr) d.nudge (d.param->getValueForText (t) - d.param->getValue()); }
        AccessibleValueRange getRange() const override { return { { 0, 1 }, 0.01 }; }
        Dial& d;
    };
    return std::make_unique<AccessibilityHandler> (*this, AccessibilityRole::slider, AccessibilityActions(), AccessibilityHandler::Interfaces { std::make_unique<Val> (*this) });
}

//==============================================================================
void Hero::tick (double dt)
{
    const auto& s = ed.now; speed += ((s.run ? 1.0 : 0.0) - speed) * jmin (1.0, dt * 2.4); if (! s.run && speed < 0.01) speed = 0;
    const double cas[2] = { 80, 160 }, rl[3] = { 110, 220, 400 }; const double sp = s.fmt == fm::CASETE ? cas[s.b] : s.fmt == fm::REEL ? rl[s.a] : s.fmt == fm::VINILO ? fm::discRpm[s.type] * 6 : 0; const int n[4] = { 1, 12, 15, 360 }, st[4] = { 1, 10, 8, 1 };
    angle = std::fmod (angle + dt * sp * speed, 36000.0); const int f = (int) (angle / st[s.fmt]) % n[s.fmt]; const auto area = [this] (const int* r) { return place (r[0], r[1], r[2], r[3]).getSmallestIntegerContainer(); };
    if (f != frame) { frame = f; if (s.fmt == fm::CASETE) repaint (area (hubR)); if (s.fmt == fm::REEL) repaint (area (reelsR)); if (s.fmt == fm::VINILO) repaint (area (labelR)); }
    for (int c = 0; c < 2; ++c)
    {
        const float pk = ed.levels[c].peak, rm = ed.levels[c].rms;
        // casetera: 0 dB = -6 dBFS de pico. Vumetro: 0 VU = -14 dBFS RMS
        const float db[8] = { -40, -20, -10, -5, -3, 0, 3, 8 }, at[8] = { 0, 4, 8, 11, 14, 17, 20, 23 }; const float x = pk + 6; float p = -1; if (x >= 8) p = 23; else if (x > -40) for (int i = 0; i < 7; ++i) if (x >= db[i] && x < db[i + 1]) p = at[i] + (at[i + 1] - at[i]) * (x - db[i]) / (db[i + 1] - db[i]);
        bar[c] = jmax (p, bar[c] - (float) dt * 22); const int q = (int) std::floor (bar[c]) + 1; if (q != seg[c]) { seg[c] = q; if (s.fmt == fm::CASETE) repaint (area (litR)); }
        const float vd[7] = { -60, -20, -10, -5, -3, 0, 3 }, vp[7] = { -0.03f, 0, 0.22f, 0.44f, 0.56f, 0.75f, 1 }; const float v = rm + 14; float t = -0.03f; if (v >= 3) t = 1.02f; else for (int i = 0; i < 6; ++i) if (v >= vd[i] && v < vd[i + 1]) t = vp[i] + (vp[i + 1] - vp[i]) * (v - vd[i]) / (vd[i + 1] - vd[i]);
        const float o = vu[c]; vu[c] += (t - vu[c]) * jmin (1.0f, (float) dt * 9); if (s.fmt == fm::REEL && std::abs (o - vu[c]) > 0.0005f) repaint (RF (needle[c][0] * 1120 - 24, needle[c][3] * 411 - 6, 48, 40).getSmallestIntegerContainer());
    }
}
void Hero::paint (Graphics& g)
{
    const auto& s = ed.now; Path clip; clip.addRoundedRectangle (getLocalBounds().toFloat(), 6); g.reduceClipRegion (clip); g.setImageResamplingQuality (Graphics::mediumResamplingQuality); const float ps = g.getInternalContext().getPhysicalPixelScaleFactor();
    const bool k = ed.skinIndex() == 1, small45 = s.type == 3; const char* bg[2][4] = { { s.run ? "cd0" : "cd1", "deck", "rbase0", small45 ? "single0" : "vinyls" }, { s.run ? "cdb0" : "cdb1", "deckb", "rbase1", small45 ? "single1" : "vinyl" } }; g.drawImage (ed.scaled (bg[k][s.fmt], 1120, 411, ps), getLocalBounds().toFloat());
    const auto part = [&] (const String& name, const int* r, int i, int n) { const auto d = place (r[0], r[1], r[2], r[3]); if (! g.getClipBounds().toFloat().intersects (d)) return; const auto im = ed.art->image (name); const int h = im.getHeight() / n; g.drawImage (im.getClippedImage ({ 0, i * h, im.getWidth(), h }), d); };
    if (s.fmt == fm::CASETE)
    {
        const char* hubs[4] = { "hub0", "hub1", "hub2", "hub3" }; part ("bays", bayR, s.type, 4); part (k ? "tapesb" : "tapes", tapeR, s.type, 4); part (k ? "nrsb" : "nrs", nrR, s.a, 3); part (hubs[s.type], hubR, frame, 12);
        const auto lit = place (litR[0], litR[1], litR[2], litR[3]); for (int c = 0; c < 2; ++c) if (seg[c] > 0) { Graphics::ScopedSaveState ss (g); g.reduceClipRegion (RF (lit.getX(), lit.getY() + (c ? lit.getHeight() / 2 : 0), (float) (838.5 + 23.0764 * (seg[c] - 1) + 11.5 - 823) * sx, lit.getHeight() / 2).toNearestInt()); part ("lit", litR, 0, 1); }
    }
    if (s.fmt == fm::REEL)
    {
        const String t (s.type); part ("pack" + t, reelsR, 0, 1); const int r2[4] = { reelR[0] + reelStep[0], reelR[1] + reelStep[1], reelR[2] + reelStep[0], reelR[3] + reelStep[1] }; part ("rl" + t, reelR, frame, 15); part ("rl" + t, r2, frame, 15); part (k ? "ipssb" : "ipss", ipsR, s.a, 3);
        for (int c = 0; c < 2; ++c) { const Point<float> p (needle[c][0] * 1120, needle[c][1] * 411), t (needle[c][2] * 1120, needle[c][3] * 411); const float a = degreesToRadians (-46.0f + 92 * vu[c]); const auto rot = AffineTransform::rotation (a, p.x, p.y); g.setColour (Colour (0xff17120c)); g.drawLine (Line<float> (p.translated (0, -7).transformedBy (rot), t.transformedBy (rot)), 1.3f); }
    }
    if (s.fmt == fm::VINILO)
    {
        if (! small45) { Graphics::ScopedSaveState ss (g); Path e; for (int i = 0; i < 80; ++i) { const Point<float> p (rimXY[i][0] * 1120, rimXY[i][1] * 411); if (i) e.lineTo (p); else e.startNewSubPath (p); } e.closeSubPath(); g.reduceClipRegion (e); part ("disc" + String (s.type), discR, 0, 1); }
        // la etiqueta es plana: se gira y despues se acuesta en perspectiva
        const int px = jlimit (128, 512, roundToInt (190 * ps)); if (px != labelPx || s.type != labelType) { labelPx = px; labelType = s.type; label = ed.art->image ("label" + String (s.type)).rescaled (px, px, Graphics::highResamplingQuality); }
        const float half = (float) px * 0.5f; g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImageTransformed (label, AffineTransform::rotation (degreesToRadians ((float) std::fmod (angle, 360.0)), half, half).scaled (512.0f / (float) px).followedBy (labelT)); g.setColour (Colours::black.withAlpha (0.16f)); { Path o; o.addEllipse (0, 0, 512, 512); g.fillPath (o, labelT); } g.setOpacity (1.0f);
        Graphics::ScopedSaveState ss (g); Path pin; pin.addRoundedRectangle (RF (spindle[0] * 1120 - 4.6f, spindle[1] * 411 - 2.6f, 9.2f, (spindle[2] - spindle[1]) * 411 + 5.0f), 3.5f); g.reduceClipRegion (pin); if (small45) g.drawImage (ed.scaled (bg[k][3], 1120, 411, ps), getLocalBounds().toFloat()); else part ("disc" + String (s.type), discR, 0, 1);
    }
    if (! s.emu) g.fillAll (Colour (0xff0b0c0e).withAlpha (0.62f));
}

//==============================================================================
DbMeter::DbMeter (FormatsEditor& o) : ed (o), in (o, Key::Screen), out (o, Key::Screen), reset (o, Key::Screen)
{
    in.set ("IN"); out.set ("OUT"); reset.set ("Reset"); in.setTooltip (u ("Nivel de entrada, después de INPUT")); out.setTooltip ("Nivel de salida"); reset.setTooltip (u ("Borra el peak máximo")); for (auto* k : { &in, &out, &reset }) addAndMakeVisible (k);
    in.onClick = [this] { ed.setProp ("medidor", 0); clear(); }; out.onClick = [this] { ed.setProp ("medidor", 1); clear(); }; reset.onClick = [this] { clear(); };
}
void DbMeter::clear() { for (auto& c : ch) c.top = -120; repaint(); }
void DbMeter::resized() { in.setBounds (8, 8, 42, 38); out.setBounds (50, 8, 42, 38); reset.setBounds (1060, 8, 52, 38); }
void DbMeter::tick (double dt)
{
    const int t = ed.prop ("medidor", 1); if (t != tap) { tap = t; for (auto& c : ch) c = {}; } if (in.lit != (tap == 0)) { in.lit = tap == 0; in.repaint(); } if (out.lit != (tap == 1)) { out.lit = tap == 1; out.repaint(); }
    bool dirty = false; const auto show = [] (float d) { return d <= -99 ? String ("-inf") : String (d, 1); };
    for (int c = 0; c < 2; ++c)
    {
        auto& m = ch[c]; const auto& r = ed.raws[tap][c]; const auto old = m; m.rms = r.rms; m.peak = jmax (r.peak, m.peak - (float) dt * 24); if (r.peak >= m.hold) { m.hold = r.peak; m.wait = 1.5; } else { m.wait -= dt; if (m.wait < 0) m.hold = jmax (m.peak, m.hold - (float) dt * 18); } m.top = jmax (m.top, r.peak);
        dirty = dirty || (int) x (old.rms) != (int) x (m.rms) || (int) x (old.peak) != (int) x (m.peak) || (int) x (old.hold) != (int) x (m.hold); const String a = show (m.rms), b = show (m.top); if (a != text[c * 2] || b != text[c * 2 + 1]) { text[c * 2] = a; text[c * 2 + 1] = b; dirty = true; }
    }
    if (dirty) repaint();
}
void DbMeter::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat(); g.setGradientFill (ColourGradient (Colour (0xff10151b), 0, 0, glass, b.getWidth() * 0.45f, b.getHeight(), false)); g.fillRoundedRectangle (b, 4); const auto& art = *ed.art;
    for (int c = 0; c < 2; ++c)
    {
        const float y = c ? 37.0f : 5.0f; const auto& m = ch[c]; g.setColour (dim); g.setFont (art.font (12, 600)); txt (g, c ? "R" : "L", 102, y - 1, 14, 14, Justification::centred); g.setColour (Colour (0xff0f1a22)); g.fillRect (124.0f, y, 740.0f, 12.0f);
        const auto fill = [&] (float db, float alpha) { const float to = x (db); const std::pair<float, Colour> z[3] = { { 124 + 592, vfd }, { 124 + 703, amber }, { 864, red } }; float from = 124; for (auto& q : z) { if (to > from) { g.setColour (q.second.withAlpha (alpha)); g.fillRect (from, y, jmin (to, q.first) - from, 12.0f); } from = q.first; } };
        fill (m.peak, 0.38f); fill (m.rms, 1.0f); g.setColour (glass); for (float q = 128; q < 864; q += 5) g.fillRect (q, y, 1.0f, 12.0f); if (m.hold > -60) { g.setColour (Colours::white); g.fillRect (jmin (861.0f, x (m.hold)), y, 3.0f, 12.0f); }
        g.setColour (dim); txt (g, c ? "R" : "L", 888, c ? 35.0f : 19.0f, 14, 16, Justification::centredLeft); g.setFont (art.font (14, 600)); g.setColour (pale); txt (g, text[c * 2], 916, c ? 35.0f : 19.0f, 68, 16, Justification::centredRight); g.setColour (m.top > -0.05f ? Colour (0xffff6b5c) : pale); txt (g, text[c * 2 + 1], 984, c ? 35.0f : 19.0f, 62, 16, Justification::centredRight);
    }
    g.setFont (art.font (11)); for (int d : { -60, -48, -36, -30, -24, -18, -12, -6, -3, 0 }) { const float q = x ((float) d); g.setColour (Colour (0xff5f7f94)); g.fillRect (q - 0.5f, 17.0f, 1.0f, 3.0f); g.fillRect (q - 0.5f, 34.0f, 1.0f, 3.0f); g.setColour (dim); txt (g, String (d), q - 15, 20, 30, 14, Justification::centred); }
    g.setFont (art.font (11, 600)); g.setColour (dim); txt (g, "dBFS", 888, 3, 34, 15, Justification::centredLeft); txt (g, "RMS", 916, 3, 68, 15, Justification::centredRight); txt (g, "Peak", 984, 3, 62, 15, Justification::centredRight); g.setColour (Colour (0xff2c4252)); g.drawRoundedRectangle (reset.getBounds().toFloat().reduced (0.5f), 3, 1);
}

//==============================================================================
Scope::Scope (FormatsEditor& o) : ed (o) { const char* n[3] = { "Respuesta", "Distorsión", "Imagen estéreo" }; for (int i = 0; i < 3; ++i) { tabs[i] = std::make_unique<Key> (o, Key::Screen); tabs[i]->set (u (n[i])); tabs[i]->onClick = [this, i] { ed.setProp ("vista", i); }; addAndMakeVisible (*tabs[i]); } }
void Scope::resized() { const int x[4] = { 6, 93, 181, 294 }; for (int i = 0; i < 3; ++i) tabs[i]->setBounds (x[i], 5, x[i + 1] - x[i], 30); }
void Scope::rebuild()
{
    const auto n = ed.now; const int v = ed.prop ("vista", 0); const double r0 = ed.proc.rate.load(); if (ready && v == view && r0 == sr && n.sameMachine (s) && n.k == s.k && n.inDb == s.inDb && n.emu == s.emu) return;
    s = n; view = v; sr = r0; ready = true; for (int i = 0; i < 3; ++i) if (tabs[i]->lit != (i == v)) { tabs[i]->lit = i == v; tabs[i]->repaint(); }
    const auto c = fm::makeConfig (s, sr); h = c.harmonics (s.inDb, sr); const auto f = [] (int i) { return 20 * std::pow (1200.0, i / 199.0); }; l.resize (200); r.resize (200);
    for (int i = 0; i < 200; ++i) { l[(size_t) i] = (float) (v == 2 ? (s.emu ? c.separation (f (i), sr) : 100) : (s.emu ? c.respDb (f (i), 0, sr) : 0)); r[(size_t) i] = (float) (s.emu ? c.respDb (f (i), 1, sr) : 0); if (f (i) > sr * 0.499) l[(size_t) i] = r[(size_t) i] = -200; }
    const double ref = c.respDb (1000, 0, sr); int lo = 0, hi = 199; while (lo < 199 && c.respDb (f (lo), 0, sr) < ref - 3) ++lo; while (hi > 0 && (f (hi) > sr * 0.499 || c.respDb (f (hi), 0, sr) < ref - 3)) --hi; double e = 0; for (auto d : h) e += std::pow (10, d / 10); const double thd = 100 * std::sqrt (e), sep = c.separation (1000, sr);
    if (s.emu) { reads[0] = (lo ? String (roundToInt (f (lo))) : String ("<20")) + " Hz a " + String (f (hi) / 1000, 1) + " kHz"; reads[1] = String (thd, thd < 0.1 ? 3 : 2) + " %"; reads[2] = c.sn > 120 ? "Sin ruido" : String (roundToInt (c.sn)) + " dB"; reads[3] = sep < 5 ? "Mono" : String (roundToInt (sep)) + " dB"; reads[4] = s.fmt == fm::CD ? "Nulo" : String (c.wow + c.flutter, 2) + " %"; } else for (auto& t : reads) t = "n/d";
    repaint();
}
void Scope::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat(); const auto& art = *ed.art; g.setGradientFill (ColourGradient (Colour (0xff10151b), 0, 0, glass, 180, 200, false)); g.fillRoundedRectangle (b, 5);
    const float x0 = 36, w = 380, y0 = 46, h0 = 116; const float top[3] = { 6, 0, 100 }, bot[3] = { -30, -100, 0 }; const auto Y = [&] (float d) { return y0 + (top[view] - jlimit (bot[view], top[view], d)) / (top[view] - bot[view]) * h0; }; const auto X = [&] (double f) { return x0 + (float) (std::log10 (f / 20) / std::log10 (1200.0)) * w; };
    const std::vector<int> ys = view == 0 ? std::vector<int> { 6, 0, -6, -12, -18, -24, -30 } : view == 1 ? std::vector<int> { 0, -20, -40, -60, -80, -100 } : std::vector<int> { 100, 80, 60, 40, 20, 0 }; g.setFont (art.font (11));
    for (int d : ys) { g.setColour (grid); g.fillRect (x0, Y ((float) d), w, 1.0f); g.setColour (dim); txt (g, (view == 0 && d > 0 ? "+" : "") + String (d), 0, Y ((float) d) - 7, 30, 14, Justification::centredRight); }
    if (view != 1) for (int f : { 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 }) { g.setColour (grid); g.fillRect (X (f), y0, 1.0f, h0); g.setColour (dim); txt (g, f >= 1000 ? String (f / 1000) + "k" : String (f), X (f) - 20, 167, 40, 14, Justification::centred); }
    if (view == 1) { const char* n[6] = { "H2 par", "H3 impar", "H4 par", "H5 impar", "H6 par", "H7 impar" }; for (int i = 0; i < 6; ++i) { const float cx = x0 + (i + 0.5f) * w / 6; g.setFont (art.font (11)); g.setColour (dim); txt (g, n[i], cx - 32, 167, 64, 14, Justification::centred); if (! s.emu) continue; const float y = Y ((float) h[(size_t) i]); g.setColour (i % 2 ? amber : vfd); if (h[(size_t) i] > -100) g.fillRoundedRectangle (cx - 17, y, 34, y0 + h0 - y, 3); const double p = 100 * std::pow (10, h[(size_t) i] / 20); g.setColour (Colours::white); g.setFont (art.font (11, 600)); txt (g, p >= 0.095 ? String (p, 1) + " %" : p >= 0.0095 ? String (p, 2) + " %" : String ("<0.01"), cx - 32, jmax (y0 - 4, y - 16), 64, 14, Justification::centred); } }
    else
    {
        const auto path = [&] (const std::vector<float>& v) { Path p; bool on = false; for (int i = 0; i < 200; ++i) { if (v[(size_t) i] < -150) break; const float px = x0 + (float) i / 199 * w, py = Y (v[(size_t) i]); if (on) p.lineTo (px, py); else { p.startNewSubPath (px, py); on = true; } } return p; };
        if (ready) { auto p = path (l), f = p; const float ex = p.getBounds().getRight(); f.lineTo (ex, y0 + h0); f.lineTo (x0, y0 + h0); f.closeSubPath(); g.setColour (vfd.withAlpha (0.16f)); g.fillPath (f); if (view == 0) { g.setColour (amber); g.strokePath (path (r), PathStrokeType (1.8f)); } g.setColour (vfd); g.strokePath (p, PathStrokeType (2, PathStrokeType::curved)); }
        if (view == 0) { g.setFont (art.font (12)); g.setColour (vfd); txt (g, "Izq.", 358, 12, 26, 16, Justification::centredLeft); g.setColour (amber); txt (g, "Der.", 390, 12, 28, 16, Justification::centredLeft); }
    }
    const char* n[5] = { "Rango a -3 dB", "Distorsión", "Señal a ruido", "Separación", "Wow y flutter" }; const float px[5] = { 12, 134, 203, 285, 347 }; for (int i = 0; i < 5; ++i) { g.setColour (dim); g.setFont (art.font (11)); txt (g, u (n[i]), px[i], 189, 90, 15, Justification::centredLeft); g.setColour (pale); g.setFont (art.font (13, 600)); txt (g, reads[i], px[i], 205, i ? 82.0f : 122.0f, 20, Justification::centredLeft); }
}

//==============================================================================
void Panel::paint (Graphics& g)
{
    const auto& s = ed.skin(); auto& art = *ed.art; const float ps = g.getInternalContext().getPhysicalPixelScaleFactor(); g.drawImage (ed.scaled (ed.skinIndex() ? "face1" : "face0", 1200, 962, ps), getLocalBounds().toFloat());
    g.setColour (s.ink); const auto big = art.brand (21); const float w = GlyphArrangement::getStringWidth (big, "Nostalgic"); g.setFont (big); txt (g, "Nostalgic", 60, 9, w + 8, 25, Justification::centredLeft); g.setColour (s.sub); g.setFont (art.brand (7.5f).withExtraKerningFactor (0.36f)); txt (g, "PLUGINS", 60, 35, w + 6, 11, Justification::centred);
    g.setColour (s.ink); g.setFont (art.brand (15)); txt (g, "Formats", 60 + w + 24, 14, 110, 30, Justification::centredLeft);
    const RF d (918, 14, 222, 30); g.setColour (s.lip); g.fillRoundedRectangle (d.translated (0, 1), 4); g.setColour (glass); g.fillRoundedRectangle (d, 4); g.setColour (Colour (0xff86c9f5)); g.setFont (art.font (13)); g.drawText (ed.header, d, Justification::centred, false);
    const auto& f = fm::formats[ed.now.fmt]; g.setColour (s.ink); g.setFont (art.font (13, 600)); txt (g, u (f.typeTitle) + (f.nTypes > 4 ? ": " + u (f.types[ed.now.type].name) + ", " + u (f.types[ed.now.type].detail) : String()), 40, f.nTypes > 4 ? 594.0f : 596.0f, 660, 18, Justification::centredLeft); txt (g, u (f.optA), 480, 676, 240, 18, Justification::centredLeft); txt (g, u (f.optB), 480, 754, 240, 18, Justification::centredLeft);
}

//==============================================================================
FormatsEditor::FormatsEditor (FormatsProcessor& p) : AudioProcessorEditor (p), proc (p), panel (*this), hero (*this), meter (*this), scope (*this), emu (*this, Key::Dot), orig (*this, Key::Dot), stop (*this, Key::Plain), alu (*this, Key::Dot), black (*this, Key::Dot), input (*this, true), output (*this, true)
{
    now = proc.settings(); skinN = prop ("skin", 0); addAndMakeVisible (panel); panel.setSize (W, H); build(); sync(); scope.rebuild();
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) W / H); setResizeLimits (720, 577, 1800, 1443); const int w = jlimit (720, 1800, prop ("ancho", 980)); setSize (w, roundToInt (w * (double) H / W)); lastT = Time::getMillisecondCounterHiRes(); startTimerHz (30);
}
FormatsEditor::~FormatsEditor() { stopTimer(); }
const Skin& FormatsEditor::skin() const { return skins[skinN]; }
int FormatsEditor::prop (const char* n, int d) const { return (int) proc.state.state.getProperty (n, d); }
void FormatsEditor::setProp (const char* n, int v) { proc.state.state.setProperty (n, v, nullptr); refresh(); }
void FormatsEditor::choose (const String& id, float v) { if (auto* q = proc.state.getParameter (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); refresh(); } }
Image FormatsEditor::scaled (const String& name, float w, float h, float scale)
{
    const int pw = jmax (1, roundToInt (w * scale)), ph = jmax (1, roundToInt (h * scale)); auto& i = reduced[name.startsWith ("face") ? String ("face") : String ("hero")]; auto& tag = tags[name.startsWith ("face") ? 0 : 1]; const String t = name + String (pw);
    if (t != tag || ! i.isValid()) { i = art->image (name).rescaled (pw, ph, Graphics::highResamplingQuality); tag = t; } return i;
}
void FormatsEditor::build()
{
    const auto add = [this] (Component& c, int x, int y, int w, int h) { panel.addAndMakeVisible (c); c.setBounds (x, y, w, h); }; const auto key = [&] (Key& k, int x, int y, int w, int h) { add (k, x - 3, y - 2, w + 6, h + 6); };
    const float nw = GlyphArrangement::getStringWidth (art->brand (21), "Nostalgic") + GlyphArrangement::getStringWidth (art->brand (15), "Formats"); int x = roundToInt (60 + nw + 24 + 24);
    struct Top { Key* k; const char* t; int w, gap; }; const Top tops[5] = { { &emu, "Emulación", 106, 8 }, { &orig, "Original", 90, 12 }, { &stop, "Frenar", 112, 14 }, { &alu, "Aluminio", 92, 8 }, { &black, "Negro", 78, 0 } };
    for (const auto& q : tops) { q.k->set (u (q.t)); key (*q.k, x, 13, q.w, 32); x += q.w + q.gap; }
    emu.onClick = [this] { choose ("emulacion", 1); }; orig.onClick = [this] { choose ("emulacion", 0); }; stop.onClick = [this] { choose ("marcha", now.run ? 0.0f : 1.0f); }; alu.onClick = [this] { setProp ("skin", 0); }; black.onClick = [this] { setProp ("skin", 1); };
    for (int i = 0; i < 4; ++i) { source[i] = std::make_unique<Key> (*this, Key::Source); source[i]->set (u (fm::formats[i].name), u (fm::formats[i].unit)); key (*source[i], 40 + 282 * i, 56, 274, 44); source[i]->onClick = [this, i] { choose ("formato", (float) i); }; }
    for (int i = 0; i < 8; ++i) { type[i] = std::make_unique<Key> (*this, Key::Source); panel.addAndMakeVisible (*type[i]); type[i]->onClick = [this, i] { choose (FormatsProcessor::id (now.fmt, "tipo"), (float) i); }; }
    for (int i = 0; i < 3; ++i) { a[i] = std::make_unique<Key> (*this, Key::Bar); panel.addAndMakeVisible (*a[i]); a[i]->onClick = [this, i] { choose (FormatsProcessor::id (now.fmt, "a"), (float) i); }; } for (int i = 0; i < 2; ++i) { b[i] = std::make_unique<Key> (*this, Key::Bar); key (*b[i], 480 + 123 * i, 776, 117, 44); b[i]->onClick = [this, i] { choose (FormatsProcessor::id (now.fmt, "b"), (float) i); }; } for (int i = 0; i < 3; ++i) key (*a[i], 480 + 82 * i, 698, 76, 44);
    add (hero, 40, 112, 1120, 411); add (meter, 40, 532, 1120, 54); add (scope, 736, 598, 424, 236); add (input, 52, 684, 214, 150); add (output, 266, 684, 212, 150); for (int i = 0; i < 8; ++i) { dial[i] = std::make_unique<Dial> (*this, false); add (*dial[i], 40 + 140 * i, 850, 140, 76); }
}
void FormatsEditor::sync()
{
    const auto lit = [] (Key& k, bool on) { if (k.lit != on) { k.lit = on; k.setToggleState (on, dontSendNotification); k.repaint(); } }; const auto& f = fm::formats[now.fmt]; const auto par = [this] (const String& i) { return proc.state.getParameter (i); };
    lit (emu, now.emu); lit (orig, ! now.emu); lit (alu, skinN == 0); lit (black, skinN == 1); stop.set (now.fmt == fm::CD ? (now.run ? "Abrir bandeja" : "Cerrar bandeja") : (now.run ? "Frenar" : "Arrancar"));
    for (int i = 0; i < 4; ++i) { lit (*source[i], now.fmt == i); }
    const bool two = f.nTypes > 4;   // con ocho tipos van en dos filas mas bajas, y el detalle pasa al titulo
    for (int i = 0; i < 8; ++i) { auto& k = *type[i]; k.setVisible (i < f.nTypes); if (i >= f.nTypes) continue; const int kx = 40 + 172 * (i % 4), ky = two ? 616 + 27 * (i / 4) : 618; k.setBounds (kx - 3, ky - 2, 170, (two ? 24 : 48) + 6); k.setStyle (two ? Key::Dot : Key::Source); k.set (u (f.types[i].name), u (f.types[i].detail)); k.setTooltip (two ? u (f.types[i].detail) : String()); lit (k, now.type == i); }
    for (int i = 0; i < 3; ++i) { a[i]->set (u (f.a[i])); lit (*a[i], now.a == i); } for (int i = 0; i < 2; ++i) { b[i]->set (u (f.b[i])); lit (*b[i], now.b == i); }
    input.bind (par ("input"), "INPUT", {}); output.bind (par ("output"), "OUTPUT", {}); for (int i = 0; i < 8; ++i) dial[i]->bind (par (FormatsProcessor::knobId (now.fmt, i)), u (f.knobs[i].name), now.fmt == fm::REEL && i == 4 ? String (roundToInt (fm::headDelay[now.a] * 1000)) + " ms" : String());
}
void FormatsEditor::refresh()
{
    const double t = Time::getMillisecondCounterHiRes(), dt = jlimit (0.001, 0.1, (t - lastT) / 1000); lastT = t; const auto old = now; now = proc.settings(); const int sk = jlimit (0, 1, prop ("skin", 0));
    const auto toDb = [] (float v) { return v > 1e-6f ? 20 * std::log10 (v) : -120.0f; }; for (int m = 0; m < 2; ++m) for (int c = 0; c < 2; ++c) { auto& q = raws[m][c]; q.peak = toDb (proc.meters[m][c].peak.exchange (0)); q.rms = toDb (std::sqrt (proc.meters[m][c].mean.load())); } for (int c = 0; c < 2; ++c) levels[c] = raws[1][c];
    const double r = proc.rate.load(); const int bl = proc.block.load(); const String hd = String (r / 1000, std::fmod (r, 1000) > 1 ? 1 : 0) + " kHz    32 bits    Buffer " + String (bl); const bool face = sk != skinN || old.fmt != now.fmt || old.type != now.type; if (hd != header) { header = hd; panel.repaint (918, 14, 222, 31); }
    skinN = sk; sync(); if (face) panel.repaint(); if (! old.sameMachine (now) || old.run != now.run || old.emu != now.emu) hero.repaint(); hero.tick (dt); meter.tick (dt); scope.rebuild();
}
void FormatsEditor::resized() { panel.setTransform (AffineTransform::scale ((float) getWidth() / W)); proc.state.state.setProperty ("ancho", getWidth(), nullptr); }
