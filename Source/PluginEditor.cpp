#include "PluginEditor.h"

using namespace orage;

namespace
{
juce::String fr (const char* utf8) { return juce::String::fromUTF8 (utf8); }
juce::Font font (float h, bool bold = true) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }

juce::Colour heatColour (float t)
{
    t = juce::jlimit (0.f, 1.f, t);
    const juce::Colour a (0xff1a1412), b (0xffa11a08), c (0xffff7a1a), d (0xffffe9b0);
    if (t < 0.4f)  return a.interpolatedWith (b, t / 0.4f);
    if (t < 0.75f) return b.interpolatedWith (c, (t - 0.4f) / 0.35f);
    return c.interpolatedWith (d, (t - 0.75f) / 0.25f);
}

// (l'usure a ete retiree : plus d'ecaillures)
void drawSpecks (juce::Graphics&, juce::Rectangle<int>) {}

juce::Colour C (juce::uint32 c) { return juce::Colour (c); }

void drawPlate (juce::Graphics& g, juce::Rectangle<float> b)
{
    const auto& th = look::T();
    const auto r = b.reduced (1.f);
    g.setGradientFill (juce::ColourGradient (C (th.plateTop).withAlpha (0.86f), r.getX(), r.getY(), C (th.plateBot).withAlpha (0.92f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 5.f);
    g.setColour (juce::Colours::white.withAlpha (0.05f));                         // filet de lumiere en haut
    g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 6.f, r.getRight() - 6.f);
    g.setColour (C (th.trim).withAlpha (0.42f));
    g.drawRoundedRectangle (r, 5.f, 1.1f);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawRoundedRectangle (r.expanded (1.f), 6.f, 1.f);
}

// pierre lumineuse (LED) en relief
void drawJewel (juce::Graphics& g, juce::Rectangle<float> r, bool on, juce::Colour ledCol)
{
    if (on)
    {
        g.setGradientFill (juce::ColourGradient (ledCol.withAlpha (0.55f), r.getCentreX(), r.getCentreY(), ledCol.withAlpha (0.f), r.getCentreX(), r.getY() - r.getHeight() * 0.9f, true));
        g.fillEllipse (r.expanded (r.getWidth() * 1.1f));
    }
    g.setGradientFill (juce::ColourGradient (on ? ledCol.brighter (0.7f) : juce::Colour (0xff4a3a34), r.getX() + r.getWidth() * 0.3f, r.getY() + r.getHeight() * 0.25f,
                                             on ? ledCol.darker (0.6f) : juce::Colour (0xff0d0908), r.getRight(), r.getBottom(), true));
    g.fillEllipse (r);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawEllipse (r, 1.f);
    g.setColour (juce::Colours::white.withAlpha (on ? 0.75f : 0.22f));                // reflet
    g.fillEllipse (r.getX() + r.getWidth() * 0.22f, r.getY() + r.getHeight() * 0.14f, r.getWidth() * 0.34f, r.getHeight() * 0.26f);
}

// touche metallique : en relief au repos, enfoncee quand elle est active
void drawKey (juce::Graphics& g, juce::Rectangle<float> r, bool pressed, bool hover = false)
{
    const auto& th = look::T();
    const juce::Colour mid = C (th.metalMid), lo = C (th.metalLo), hi = C (th.metalHi);
    if (! pressed)
    {
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (r.translated (0.f, 1.6f), 4.f);
        juce::ColourGradient gr (mid.withMultipliedBrightness (hover ? 0.62f : 0.55f), r.getX(), r.getY(), lo.withMultipliedBrightness (0.95f), r.getX(), r.getBottom(), false);
        gr.addColour (0.5, mid.withMultipliedBrightness (0.40f));
        g.setGradientFill (gr);
        g.fillRoundedRectangle (r, 4.f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.13f), r.getX(), r.getY(), juce::Colours::white.withAlpha (0.f), r.getX(), r.getCentreY(), false));
        g.fillRoundedRectangle (r.reduced (1.f, 1.f).withHeight (r.getHeight() * 0.5f), 3.f);
        g.setColour (hi.withAlpha (0.55f));                                          // arete haute
        g.drawHorizontalLine ((int) (r.getY() + 1.f), r.getX() + 4.f, r.getRight() - 4.f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));                       // arete basse
        g.drawHorizontalLine ((int) (r.getBottom() - 1.f), r.getX() + 3.f, r.getRight() - 3.f);
        g.setColour (C (th.trim).withAlpha (0.38f));
        g.drawRoundedRectangle (r, 4.f, 1.f);
    }
    else
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff060505), r.getX(), r.getY(), lo.withMultipliedBrightness (0.75f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r.translated (0.f, 0.6f), 4.f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.55f), r.getX(), r.getY(), juce::Colours::black.withAlpha (0.f), r.getX(), r.getY() + 7.f, false));
        g.fillRoundedRectangle (r.translated (0.f, 0.6f), 4.f);                      // ombre interieure
        if (look::themeIdx == 3)                                                      // theme d'origine : touche active teintee d'orange
        {
            g.setColour (C (th.led).withAlpha (0.16f));
            g.fillRoundedRectangle (r.translated (0.f, 0.6f), 4.f);
        }
        g.setColour (look::themeIdx == 3 ? C (th.led).withAlpha (0.8f) : C (th.trim).withAlpha (0.75f));
        g.drawRoundedRectangle (r.translated (0.f, 0.6f), 4.f, 1.1f);
    }
}

// corps metallique d'un potard (lumiere en haut a gauche) ; angle < 0 : sans repere
void drawKnobBody (juce::Graphics& g, juce::Point<float> c, float kr, float angle, float alpha, bool pointer = true)
{
    const auto& th = look::T();
    const juce::Colour hi = C (th.metalHi), mid = C (th.metalMid), lo = C (th.metalLo);
    for (int i = 0; i < 5; ++i)                                                       // ombre portee douce
    {
        const float e = (float) i * 1.1f;
        g.setColour (juce::Colours::black.withAlpha (0.15f * alpha));
        g.fillEllipse (c.x - kr - e + 1.f, c.y - kr - e + 3.f + (float) i * 0.5f, (kr + e) * 2.f, (kr + e) * 2.f);
    }
    juce::ColourGradient bez (hi, c.x - kr * 0.8f, c.y - kr * 0.9f, lo.darker (0.5f), c.x + kr * 0.8f, c.y + kr * 0.9f, false);   // couronne chromee
    bez.addColour (0.28, mid); bez.addColour (0.52, lo.brighter (0.2f)); bez.addColour (0.78, mid.darker (0.15f));
    g.setGradientFill (bez);
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.f, kr * 2.f);
    for (int i = 0; i < 56; ++i)                                                      // moletage
    {
        const float a = (float) i / 56.f * juce::MathConstants<float>::twoPi, s = std::sin (a), co = std::cos (a);
        g.setColour (juce::Colours::black.withAlpha (0.30f * alpha));
        g.drawLine (c.x + kr * 0.91f * s, c.y - kr * 0.91f * co, c.x + kr * 0.995f * s, c.y - kr * 0.995f * co, 0.9f);
    }
    const float cr = kr * 0.8f;
    g.setColour (juce::Colours::black.withAlpha (0.7f * alpha));                      // gorge
    g.drawEllipse (c.x - kr * 0.86f, c.y - kr * 0.86f, kr * 1.72f, kr * 1.72f, 1.3f);
    juce::ColourGradient cap (hi.interpolatedWith (mid, 0.3f), c.x - cr * 0.7f, c.y - cr * 0.85f, lo.brighter (0.15f), c.x + cr * 0.8f, c.y + cr * 0.95f, false);
    cap.addColour (0.42, mid.interpolatedWith (hi, 0.15f)); cap.addColour (0.75, mid.darker (0.3f));
    g.setGradientFill (cap);
    g.fillEllipse (c.x - cr, c.y - cr, cr * 2.f, cr * 2.f);
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip; clip.addEllipse (c.x - cr, c.y - cr, cr * 2.f, cr * 2.f);
        g.reduceClipRegion (clip);
        for (int i = 1; i < 8; ++i)                                                   // brossage circulaire
        {
            const float r2 = cr * (float) i / 8.f;
            g.setColour ((i % 2 ? juce::Colours::white : juce::Colours::black).withAlpha (0.045f));
            g.drawEllipse (c.x - r2, c.y - r2, r2 * 2.f, r2 * 2.f, 0.8f);
        }
        for (float a0 : { -1.15f, 1.99f })                                            // reflets anisotropes fixes (comme un metal brosse)
        {
            juce::Path w; w.addPieSegment (c.x - cr, c.y - cr, cr * 2.f, cr * 2.f, a0, a0 + 0.55f, 0.f);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.02f), c.x, c.y, juce::Colours::white.withAlpha (0.30f * alpha), c.x + cr, c.y, true));
            g.fillPath (w);
        }
    }
    juce::Path rimHi, rimLo;
    rimHi.addCentredArc (c.x, c.y, cr - 0.5f, cr - 0.5f, 0.f, -2.5f, 0.35f, true);
    rimLo.addCentredArc (c.x, c.y, cr - 0.5f, cr - 0.5f, 0.f, 0.65f, 3.7f, true);
    g.setColour (juce::Colours::white.withAlpha (0.55f * alpha)); g.strokePath (rimHi, juce::PathStrokeType (1.2f));
    g.setColour (juce::Colours::black.withAlpha (0.55f * alpha)); g.strokePath (rimLo, juce::PathStrokeType (1.2f));
    if (pointer)
    {
        const auto xf = juce::AffineTransform::rotation (angle).translated (c.x, c.y);
        juce::Path p; p.addRoundedRectangle (-1.5f, -cr * 0.93f, 3.f, cr * 0.62f, 1.4f);
        g.setColour (juce::Colours::black.withAlpha (0.55f * alpha));
        g.fillPath (p, xf.translated (0.8f, 1.2f));
        g.setColour (C (th.pointer).withAlpha (alpha));
        g.fillPath (p, xf);
        juce::Path hl; hl.addRoundedRectangle (-0.5f, -cr * 0.91f, 1.f, cr * 0.5f, 0.5f);
        g.setColour (juce::Colours::white.withAlpha (0.55f * alpha));
        g.fillPath (hl, xf);
    }
}

// facade : degrade, brossage fin, vignette, filet d'en-tete ; cadre et vis polies si frame
void paintFacadeImpl (juce::Image& img, int W, int H, bool frame)
{
    const auto& th = look::T();
    img = juce::Image (juce::Image::RGB, juce::jmax (1, W), juce::jmax (1, H), false);
    juce::Graphics g (img);
    g.setGradientFill (juce::ColourGradient (C (th.panelTop), 0.f, 0.f, C (th.panelBot), 0.f, (float) H, false));
    g.fillAll();
    juce::Random rr (4242);
    for (int y = 0; y < H; y += 2)                                                    // brossage horizontal tres fin
    {
        g.setColour (juce::Colours::white.withAlpha (0.006f + 0.012f * rr.nextFloat()));
        g.drawHorizontalLine (y, 0.f, (float) W);
    }
    g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, (float) W * 0.5f, (float) H * 0.45f, juce::Colours::black.withAlpha (0.38f), 0.f, 0.f, true));
    g.fillAll();
    if (frame)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.05f), 0.f, 0.f, juce::Colours::transparentWhite, 0.f, (float) kHeaderH, false));
        g.fillRect (0, 0, W, kHeaderH);
        g.setColour (C (th.trim).withAlpha (0.5f));
        g.fillRect (12, kHeaderH - 1, W - 24, 1);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRect (12, kHeaderH, W - 24, 1);
        g.setColour (C (th.trim).withAlpha (0.55f));
        g.drawRect (0, 0, W, H, 2);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawRect (2, 2, W - 4, H - 4, 1);
        const juce::Point<float> screws[] = { { 16.f, 16.f }, { (float) W - 16.f, 16.f }, { 16.f, (float) H - 16.f }, { (float) W - 16.f, (float) H - 16.f } };
        for (auto p : screws)
        {
            g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillEllipse (p.x - 5.5f, p.y - 4.f, 11.f, 11.f);
            g.setGradientFill (juce::ColourGradient (C (th.metalHi), p.x - 4.f, p.y - 4.f, C (th.metalLo), p.x + 4.f, p.y + 4.f, false));
            g.fillEllipse (p.x - 5.f, p.y - 5.f, 10.f, 10.f);
            g.setColour (juce::Colours::black.withAlpha (0.65f)); g.drawLine (p.x - 3.4f, p.y + 1.f, p.x + 3.4f, p.y - 1.f, 1.3f);
        }
    }
}

// pictogrammes d'ondes (selecteurs de forme d'onde, facon MS20)
bool drawGlyph (juce::Graphics& g, const juce::String& name, juce::Rectangle<float> r)
{
    juce::Path p;
    auto pt = [&r] (float x, float y) { return juce::Point<float> (r.getX() + x * r.getWidth(), r.getY() + y * r.getHeight()); };
    if (name == "SAW")                { p.startNewSubPath (pt (0.f, 1.f)); p.lineTo (pt (0.5f, 0.f)); p.lineTo (pt (0.5f, 1.f)); p.lineTo (pt (1.f, 0.f)); }
    else if (name == "PULSE" || name == "SQR") { p.startNewSubPath (pt (0.f, 1.f)); p.lineTo (pt (0.f, 0.f)); p.lineTo (pt (0.5f, 0.f)); p.lineTo (pt (0.5f, 1.f)); p.lineTo (pt (1.f, 1.f)); p.lineTo (pt (1.f, 0.f)); }
    else if (name == "TRI")           { p.startNewSubPath (pt (0.f, 0.5f)); p.lineTo (pt (0.25f, 0.f)); p.lineTo (pt (0.75f, 1.f)); p.lineTo (pt (1.f, 0.5f)); }
    else if (name == "SIN")
    {
        for (int i = 0; i <= 24; ++i)
        {
            const auto q = pt ((float) i / 24.f, 0.5f - 0.5f * std::sin ((float) i / 24.f * 6.2831853f));
            if (i == 0) p.startNewSubPath (q); else p.lineTo (q);
        }
    }
    else if (name == "S&H")
    {
        p.startNewSubPath (pt (0.f, 0.7f)); p.lineTo (pt (0.25f, 0.7f)); p.lineTo (pt (0.25f, 0.15f)); p.lineTo (pt (0.5f, 0.15f));
        p.lineTo (pt (0.5f, 0.9f)); p.lineTo (pt (0.75f, 0.9f)); p.lineTo (pt (0.75f, 0.4f)); p.lineTo (pt (1.f, 0.4f));
    }
    else return false;
    g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
    return true;
}

juce::File themeFile() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Foudre Audio").getChildFile ("theme.txt"); }
int loadThemePref() { const auto f = themeFile(); return f.existsAsFile() ? f.loadFileAsString().trim().getIntValue() : 0; }
juce::File drawerFile() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Foudre Audio").getChildFile ("drawers.txt"); }
int loadDrawerPref() { const auto f = drawerFile(); return f.existsAsFile() ? f.loadFileAsString().trim().getIntValue() : 3; }     // bit 0 : patchbay ouvert, bit 1 : bandeau ouvert
void saveDrawerPref (int v) { const auto f = drawerFile(); f.getParentDirectory().createDirectory(); f.replaceWithText (juce::String (v)); }
juce::File scopeFile() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Foudre Audio").getChildFile ("scope.txt"); }
void saveThemePref (int i) { const auto f = themeFile(); f.getParentDirectory().createDirectory(); f.replaceWithText (juce::String (i)); }

const int kTileNodes[] = { orage::NOct, orage::NDist, orage::NColor, orage::NFilter, orage::NDestroy, orage::NComp, orage::NSpring, orage::NStut, orage::NBbd, orage::NVerb, orage::NGate, orage::NTape };
constexpr int kTileShift = ORAGE_SYNTH ? 46 : 23;    // 12e tuile (CASSETTE, v23), 13e (WAVEFOLDER, v30, synthe) : la section MASTER descend d'une rangee chaque fois
const char* nodeName (int n)
{
    static const char* names[kNumNodes] { "INPUT", "OCTAVER", "DISTORSION", "COLOR", "FILTER", "DESTROY", "COMP", "SPRING", "GATE", "BBD DELAY", "REVERB", "STUTTER", "TAPE", "OUTPUT" };
    return names[juce::jlimit (0, (int) kNumNodes - 1, n)];
}

const juce::Colour kCablePalette[6] { juce::Colour (0xffd8482a), juce::Colour (0xffe3b23a), juce::Colour (0xff3aa0d8),
                                      juce::Colour (0xff53b86a), juce::Colour (0xffc05ad8), juce::Colour (0xffe6e4da) };

void drawCable (juce::Graphics& g, juce::Point<float> a, juce::Point<float> b, juce::Colour col, float alpha = 0.8f, float extra = 0.f)
{
    const float dx = juce::jmax (30.f, std::abs (b.x - a.x) * 0.4f), sag = 10.f + a.getDistanceFrom (b) * 0.08f;
    juce::Path p;
    p.startNewSubPath (a);
    p.cubicTo (a.x + dx, a.y + sag, b.x - dx, b.y + sag, b.x, b.y);
    g.setColour (juce::Colours::black.withAlpha (0.35f * alpha));
    g.strokePath (p, juce::PathStrokeType (4.4f + extra, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                  juce::AffineTransform::translation (1.f, 3.f));
    g.setColour (col.darker (0.5f).withAlpha (alpha));
    g.strokePath (p, juce::PathStrokeType (4.f + extra, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (col.withAlpha (alpha));
    g.strokePath (p, juce::PathStrokeType (2.6f + extra, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    for (auto c : { a, b })
    {
        g.setColour (juce::Colour (0xff141417).withAlpha (alpha));
        g.fillEllipse (c.x - 8.f, c.y - 8.f, 16.f, 16.f);
        g.setColour (col.withAlpha (alpha));
        g.drawEllipse (c.x - 6.f, c.y - 6.f, 12.f, 12.f, 1.8f);
    }
}

// ================================================================ identite "Bel Air" : logo chrome + modules bi-ton
struct BaWord { juce::Path centre; float width = 0.f; };
BaWord baWord (const char* txt, float sw, float gap, bool bolt)
{
    const float H = 100.f, m = sw * 0.5f; BaWord w; float x = 0.f;
    for (const char* c = txt; *c; ++c)
    {
        juce::Path p; float W = 80.f;
        switch (*c)
        {
        case 'O': W = 92.f; p.addRoundedRectangle (m, m, W - 2 * m, H - 2 * m, 34.f); break;
        case 'R': W = 78.f;
            p.startNewSubPath (m, H); p.lineTo (m, m); p.lineTo (W - m - 16, m); p.quadraticTo (W - m, m, W - m, m + 16);
            p.lineTo (W - m, H * 0.52f - 16); p.quadraticTo (W - m, H * 0.52f, W - m - 16, H * 0.52f); p.lineTo (m, H * 0.52f);
            p.startNewSubPath (W * 0.40f, H * 0.52f); p.lineTo (W - m + 2, H); break;
        case 'A': W = 92.f;
            p.startNewSubPath (m * 0.4f, H); p.lineTo (W * 0.37f, m); p.lineTo (W * 0.63f, m); p.lineTo (W - m * 0.4f, H);
            if (bolt) { p.startNewSubPath (W * 0.14f, H * 0.54f); p.lineTo (W * 0.58f, H * 0.54f); p.lineTo (W * 0.42f, H * 0.82f); p.lineTo (W * 0.86f, H * 0.82f); }
            else { p.startNewSubPath (W * 0.20f, H * 0.68f); p.lineTo (W * 0.80f, H * 0.68f); }
            break;
        case 'G': W = 90.f;
            p.startNewSubPath (W - m, m); p.lineTo (m + 30, m); p.quadraticTo (m, m, m, m + 30); p.lineTo (m, H - m - 30); p.quadraticTo (m, H - m, m + 30, H - m);
            p.lineTo (W - m, H - m); p.lineTo (W - m, H * 0.50f); p.lineTo (W * 0.52f, H * 0.50f); break;
        case 'E': W = 72.f;
            p.startNewSubPath (W - m, m); p.lineTo (m, m); p.lineTo (m, H - m); p.lineTo (W - m, H - m);
            p.startNewSubPath (m, H * 0.5f); p.lineTo (W - m - 10, H * 0.5f); break;
        case 'F': W = 72.f;
            p.startNewSubPath (W - m, m); p.lineTo (m, m); p.lineTo (m, H);
            p.startNewSubPath (m, H * 0.5f); p.lineTo (W - m - 10, H * 0.5f); break;
        case 'X': W = 84.f;
            p.startNewSubPath (m, 0.f); p.lineTo (W - m, H); p.startNewSubPath (W - m, 0.f); p.lineTo (m, H); break;
        }
        w.centre.addPath (p, juce::AffineTransform::translation (x, 0.f)); x += W + gap;
    }
    w.width = x - gap; return w;
}
juce::Path baOutline (const juce::Path& c, float sw)
{
    juce::Path o; juce::PathStrokeType (sw, juce::PathStrokeType::mitered, juce::PathStrokeType::butt).createStrokedPath (o, c); return o;
}
juce::Path baPlaced (const juce::Path& o, float x, float y, float s)
{
    juce::Path q (o); q.applyTransform (juce::AffineTransform::scale (s).translated (x, y)); return q;
}
struct BaChrome { juce::uint32 hi, mid, dark, low, low2; };
const BaChrome kBaGold { 0xfffff6d8, 0xffcfa95c, 0xff3d2d12, 0xffe9d092, 0xfffff1c4 };
const BaChrome kBaSilver { 0xfff7fbff, 0xff95a0b0, 0xff1d2430, 0xffbcc6d4, 0xffeaf0f8 };
const BaChrome kBaCopper { 0xfffff0d8, 0xffc9764a, 0xff3a1a0c, 0xffe8b08a, 0xffffe0c4 };
// remplissage chrome (horizon marque) ; biseau calcule a partir d'un masque pour eviter les aretes internes
void baChromeFill (juce::Graphics& g, juce::Image& img, const juce::Path& o, const BaChrome& c)
{
    const auto bb = o.getBounds();
    for (int i = 4; i >= 1; --i) { g.setColour (juce::Colours::black.withAlpha (0.12f)); g.fillPath (o, juce::AffineTransform::translation ((float) i * 0.6f, (float) i * 0.8f)); }
    juce::ColourGradient gr (C (c.hi), 0.f, bb.getY(), C (c.low2), 0.f, bb.getBottom(), false);
    // v31 : chrome net, sans la bande sombre au milieu des lettres (le logo se lit mieux a petite taille)
    gr = juce::ColourGradient (C (c.hi), 0.f, bb.getY(), C (c.mid).darker (0.15f), 0.f, bb.getBottom(), false);
    gr.addColour (0.42, C (c.hi).interpolatedWith (C (c.low), 0.5f)); gr.addColour (0.62, C (c.low)); gr.addColour (0.86, C (c.mid));
    g.setGradientFill (gr); g.fillPath (o);
    { juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (o);
      g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.30f), bb.getX(), bb.getY(), juce::Colours::white.withAlpha (0.f), bb.getX() + bb.getWidth() * 0.35f, bb.getBottom(), false)); g.fillPath (o); }
    const auto box = bb.getSmallestIntegerContainer().expanded (4).getIntersection (img.getBounds());
    if (box.isEmpty()) return;
    juce::Image mask (juce::Image::ARGB, box.getWidth(), box.getHeight(), true);
    { juce::Graphics gm (mask); gm.addTransform (juce::AffineTransform::translation ((float) -box.getX(), (float) -box.getY())); gm.setColour (juce::Colours::white); gm.fillPath (o); }
    juce::Image ov (juce::Image::ARGB, box.getWidth(), box.getHeight(), true);
    {
        juce::Image::BitmapData m (mask, juce::Image::BitmapData::readOnly), d (ov, juce::Image::BitmapData::writeOnly);
        const int w = box.getWidth(), h = box.getHeight();
        auto at = [&] (int x, int y) { return (x < 0 || y < 0 || x >= w || y >= h) ? 0 : (int) m.getPixelColour (x, y).getAlpha(); };
        const int D = 2;
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x)
        {
            if (at (x, y) >= 128)
            {
                float hi = 0.f, lo = 0.f;
                for (int k = 1; k <= D; ++k) { if (at (x - k, y - k) < 128) hi = juce::jmax (hi, (float) (D + 1 - k) / (float) D); if (at (x + k, y + k) < 128) lo = juce::jmax (lo, (float) (D + 1 - k) / (float) D); }
                if (hi > 0.f) d.setPixelColour (x, y, juce::Colours::white.withAlpha (0.8f * hi));
                else if (lo > 0.f) d.setPixelColour (x, y, juce::Colours::black.withAlpha (0.5f * lo));
            }
            else if (at (x - 1, y) >= 128 || at (x + 1, y) >= 128 || at (x, y - 1) >= 128 || at (x, y + 1) >= 128)
                d.setPixelColour (x, y, juce::Colours::black.withAlpha (0.6f));
        }
    }
    juce::Graphics gi (img); gi.drawImageAt (ov, box.getX(), box.getY());
}
void baSparkle (juce::Graphics& g, juce::Point<float> c, float r)
{
    juce::Path s; s.startNewSubPath (c.x, c.y - r); s.quadraticTo (c.x, c.y, c.x + r * 0.9f, c.y); s.quadraticTo (c.x, c.y, c.x, c.y + r); s.quadraticTo (c.x, c.y, c.x - r * 0.9f, c.y); s.quadraticTo (c.x, c.y, c.x, c.y - r); s.closeSubPath();
    g.setColour (juce::Colours::white.withAlpha (0.3f)); g.fillEllipse (c.x - r * 0.45f, c.y - r * 0.45f, r * 0.9f, r * 0.9f);
    g.setColour (juce::Colours::white); g.fillPath (s);
}
// pictogrammes des modules (id 0..9) ; -1 : eclair
void baGlyph (juce::Graphics& g, int id, juce::Rectangle<float> r, juce::Colour c, float sw)
{
    g.setColour (c);
    juce::Path p; const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight(), cy = y + h * 0.5f;
    auto sine = [&] (float yc, float amp, float per) { p.startNewSubPath (x, yc); for (int i = 0; i <= 40; ++i) { const float t = (float) i / 40.f; p.lineTo (x + w * t, yc - amp * std::sin (t * per * 6.2832f)); } };
    switch (id)
    {
    case 0: p.startNewSubPath (x, y + h * .8f); p.lineTo (x + w * .25f, y + h * .8f); p.lineTo (x + w * .25f, y + h * .2f); p.lineTo (x + w * .75f, y + h * .2f); p.lineTo (x + w * .75f, y + h * .8f); p.lineTo (x + w, y + h * .8f); break;
    case 1: sine (y + h * .3f, h * .2f, 1.f); sine (y + h * .72f, h * .2f, 2.f); break;
    case 2: p.startNewSubPath (x, cy); for (int i = 0; i <= 40; ++i) { const float t = (float) i / 40.f; p.lineTo (x + w * t, cy - juce::jlimit (-h * .22f, h * .22f, h * .5f * std::sin (t * 6.2832f * 1.5f))); } break;
    case 3: for (int i = 0; i < 3; ++i) p.addEllipse (x + w * (.22f * (float) i), y + h * (i == 1 ? .02f : .30f), w * .56f, h * .56f); break;
    case 4: p.startNewSubPath (x, y + h * .25f); p.lineTo (x + w * .45f, y + h * .25f); p.cubicTo (x + w * .7f, y + h * .25f, x + w * .7f, y + h * .8f, x + w, y + h * .8f); break;
    case 5: for (int i = 0; i < 16; ++i) { const float a = (float) i / 16.f * 6.2832f, rr = (i % 2 ? .22f : .5f) * w; const juce::Point<float> q (x + w * .5f + rr * std::cos (a), cy + rr * std::sin (a)); i == 0 ? p.startNewSubPath (q) : p.lineTo (q); } p.closeSubPath(); break;
    case 6: p.startNewSubPath (x, y + h * .22f); p.lineTo (x + w * .42f, cy); p.lineTo (x, y + h * .78f); p.startNewSubPath (x + w, y + h * .22f); p.lineTo (x + w * .58f, cy); p.lineTo (x + w, y + h * .78f); break;
    case 7: p.startNewSubPath (x, cy); for (int i = 0; i <= 80; ++i) { const float t = (float) i / 80.f; p.lineTo (x + w * t + w * .1f * std::cos (t * 6.2832f * 4.f) - w * .1f, cy + h * .38f * std::sin (t * 6.2832f * 4.f)); } break;
    case 8: for (int i = 0; i < 4; ++i) { const float hh = h * .45f * std::pow (.72f, (float) i), xx = x + w * ((float) i + .5f) / 4.f; p.startNewSubPath (xx, cy - hh); p.lineTo (xx, cy + hh); } break;
    case 9: p.addRectangle (x + w * .05f, y + h * .12f, w * .9f, h * .76f); p.addEllipse (x + w * .5f - w * .14f, cy - h * .14f, w * .28f, h * .28f); p.addEllipse (x + w * .5f - w * .3f, cy - h * .3f, w * .6f, h * .6f); break;
    case 10: for (int i = 0; i < 4; ++i) { const float xx = x + w * ((float) i + .5f) / 4.f, hh = h * (i == 0 ? .5f : .34f); p.addRectangle (xx - w * .07f, cy - hh, w * .14f, hh * 2.f); } break;
    case 11: p.addRoundedRectangle (x + w * .02f, y + h * .12f, w * .96f, h * .76f, h * .08f);                    // cassette : boitier, deux bobines, fenetre
             p.addEllipse (x + w * .30f - h * .15f, cy - h * .15f, h * .3f, h * .3f); p.addEllipse (x + w * .70f - h * .15f, cy - h * .15f, h * .3f, h * .3f);
             p.startNewSubPath (x + w * .30f, cy + h * .15f); p.lineTo (x + w * .70f, cy + h * .15f);
             p.startNewSubPath (x + w * .22f, y + h * .88f); p.lineTo (x + w * .30f, y + h * .74f); p.lineTo (x + w * .70f, y + h * .74f); p.lineTo (x + w * .78f, y + h * .88f); break;
    default: p.startNewSubPath (x + w * .62f, y); p.lineTo (x + w * .2f, y + h * .56f); p.lineTo (x + w * .5f, y + h * .56f); p.lineTo (x + w * .36f, y + h); p.lineTo (x + w * .82f, y + h * .4f); p.lineTo (x + w * .54f, y + h * .4f); p.closeSubPath(); break;
    }
    g.strokePath (p, juce::PathStrokeType (sw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
void baCrest (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour fill, int glyphId, juce::Colour rimHi, juce::Colour rimLo)
{
    juce::Path v; const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
    v.startNewSubPath (x, y + h * .12f); v.lineTo (x + w * .35f, y + h * .12f); v.lineTo (x + w * .5f, y + h * .22f); v.lineTo (x + w * .65f, y + h * .12f); v.lineTo (x + w, y + h * .12f); v.lineTo (x + w * .86f, y + h * .5f); v.lineTo (x + w * .5f, y + h); v.lineTo (x + w * .14f, y + h * .5f); v.closeSubPath();
    g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillPath (v, juce::AffineTransform::translation (0.8f, 1.4f));
    g.setGradientFill (juce::ColourGradient (rimHi, x, y, rimLo, x + w, y + h, false)); g.fillPath (v);
    juce::Path vi (v); vi.applyTransform (juce::AffineTransform::scale (0.78f, 0.78f, x + w * .5f, y + h * .5f)); g.setColour (fill); g.fillPath (vi);
    baGlyph (g, glyphId, { x + w * .27f, y + h * .32f, w * .46f, h * .34f }, juce::Colours::white, 1.5f);
}
int baIndex (const juce::String& t)
{
    static const char* keys[12] { "NOISE GATE", "OCTAVER", "DISTORSION", "COLOR", "FILTER", "DESTROY", "TUBE COMP", "SPRING", "BBD", "PLATE", "STUTTER", "CASSETTE" };
    for (int i = 0; i < 12; ++i) if (t.startsWithIgnoreCase (keys[i])) return i;
    if (t.startsWithIgnoreCase ("TAPE")) return 11;                              // v25 : TAPE prend la face de CASSETTE
    return -1;
}
struct BaTone { juce::uint32 tint; float mix, sat, bright; juce::uint32 cream; };
BaTone baTone()
{
    static const BaTone t[4] { { 0xffd4b26a, 0.30f, 0.86f, 1.00f, 0xfff2e6c8 }, { 0xff9db4d0, 0.34f, 0.74f, 1.00f, 0xffeef1f6 },
                               { 0xffc97a4e, 0.32f, 0.86f, 1.00f, 0xfff3e0d2 }, { 0xff8a8a90, 0.50f, 0.52f, 0.86f, 0xffe4e0d4 } };
    return t[juce::jlimit (0, 3, look::themeIdx)];
}
const juce::uint32 kBaBody[12] { 0xff2c3036, 0xff1d8f8c, 0xffc7432e, 0xffb98a22, 0xff3b78ad, 0xffa8132a, 0xff3a9a72, 0xffbd5876, 0xff6a4d98, 0xff1c6670, 0xff7b8a2e, 0xff8c6a4a };
} // namespace

void paintFacade (juce::Image& img, int W, int H, bool frame) { paintFacadeImpl (img, W, H, frame); }

// ================================================================ look & feel
namespace { std::vector<OrageLookAndFeel*>& lafList() { static std::vector<OrageLookAndFeel*> v; return v; } }

OrageLookAndFeel::OrageLookAndFeel() { lafList().push_back (this); refresh(); }
OrageLookAndFeel::~OrageLookAndFeel() { auto& v = lafList(); v.erase (std::remove (v.begin(), v.end(), this), v.end()); }
void OrageLookAndFeel::refreshAll() { for (auto* l : lafList()) l->refresh(); }

void OrageLookAndFeel::refresh()
{
    const auto& th = look::T();
    const juce::Colour trim (th.trim), dark (0xff0b0b0c);
    setColour (juce::ComboBox::backgroundColourId, dark);
    setColour (juce::ComboBox::textColourId, look::print);
    setColour (juce::ComboBox::outlineColourId, trim.withAlpha (0.55f));
    setColour (juce::ComboBox::arrowColourId, trim);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff121213));
    setColour (juce::PopupMenu::textColourId, look::print);
    setColour (juce::PopupMenu::headerTextColourId, trim);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (th.metalMid).withMultipliedBrightness (0.5f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff232326));
    setColour (juce::TextButton::buttonOnColourId, juce::Colour (th.metalMid).withMultipliedBrightness (0.5f));
    setColour (juce::TextButton::textColourOffId, look::print);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::ScrollBar::thumbColourId, trim.withAlpha (0.55f));
    setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff141415));
    setColour (juce::AlertWindow::textColourId, look::print);
    setColour (juce::AlertWindow::outlineColourId, trim.withAlpha (0.6f));
    setColour (juce::TextEditor::backgroundColourId, dark);
    setColour (juce::TextEditor::textColourId, look::print);
    setColour (juce::TextEditor::outlineColourId, trim.withAlpha (0.6f));
    setColour (juce::Slider::thumbColourId, juce::Colour (th.metalHi));
    setColour (juce::Slider::trackColourId, juce::Colour (th.metalMid).withMultipliedBrightness (0.8f));
    setColour (juce::Slider::backgroundColourId, dark);
}

void OrageLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    drawKey (g, b.getLocalBounds().toFloat().reduced (1.5f), down || b.getToggleState(), over);
}

void OrageLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down)
{
    g.setFont (font (juce::jmin (12.f, (float) b.getHeight() * 0.5f + 2.f)));
    g.setColour ((b.getToggleState() || down) ? (look::themeIdx == 3 ? juce::Colour (look::T().led).brighter (0.3f) : juce::Colours::white) : look::print.withAlpha (0.95f));
    g.drawText (b.getButtonText(), b.getLocalBounds().translated (0, down ? 1 : 0), juce::Justification::centred, false);
}

void OrageLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    juce::LookAndFeel_V4::positionComboBoxText (box, label);
    if (box.getProperties().contains ("dot")) label.setBounds (label.getBounds().withTrimmedLeft (16));   // v30 : pastille de couleur de la source (matrice)
}

void OrageLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0.f, 0.f, (float) w, (float) h).reduced (1.f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff050505), r.getX(), r.getY(), juce::Colour (0xff151516), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.f);
    g.setColour (juce::Colour (look::T().trim).withAlpha (box.isEnabled() ? 0.6f : 0.3f));
    g.drawRoundedRectangle (r, 4.f, 1.1f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 4.f, r.getRight() - 4.f);
    juce::Path chev;
    const float cx = (float) w - 14.f, cy = (float) h * 0.5f;
    chev.startNewSubPath (cx - 4.f, cy - 2.f); chev.lineTo (cx, cy + 2.5f); chev.lineTo (cx + 4.f, cy - 2.f);
    g.setColour (juce::Colour (look::T().trim));
    g.strokePath (chev, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void OrageLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float startAngle, float endAngle, juce::Slider& s)
{
    const auto c = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const bool numbered = false;
    const float r = (float) juce::jmin (w, h) * 0.5f, kr = r * (numbered ? 0.58f : 0.66f);
    const float angle = startAngle + pos * (endAngle - startAngle);
    drawKnobBody (g, c, kr, angle, s.isEnabled() ? 1.f : 0.5f);
}

// ================================================================ potard
KnobUnit::KnobUnit (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, const juce::String& t,
                    const juce::String& lo, const juce::String& hi, int cvIdx)
    : text (t), loText (lo), hiText (hi), cvIndex (cvIdx), attachment (apvts, id, slider)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    slider.setPopupDisplayEnabled (true, true, nullptr);
    slider.setScrollWheelEnabled (false);                                   // la molette fait defiler le rack
    slider.getProperties().set ("seed", id.hashCode());
    if (auto* prm = apvts.getParameter (id))
        slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    if (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0) slider.detent = 0.0;           // cran au zero des reglages +/-
    if (slider.getMinimum() == 0.0 && slider.getMaximum() == 1.0)
        slider.textFromValueFunction = [] (double v) { return juce::String (v * 10.0, 1); };
    prm = apvts.getParameter (id);
    slider.onValueChange = [this] { if (modern::zone (this)) repaint(); };
    addAndMakeVisible (slider);
#if ORAGE_SYNTH
    paramId = id;
    proc = dynamic_cast<OrageAudioProcessor*> (&apvts.processor);
    if (proc != nullptr)
    {
        mapIdx = proc->mapIndex (id); modDst = OrageAudioProcessor::modDstOfParam (id);
        slider.addMouseListener (this, false); startTimerHz (6);
        if (modDst > 0) slider.intercept = [this] (const juce::MouseEvent& ev, int ph) { return modInterceptor (ev, ph); };
    }
#endif
}

void KnobUnit::timerCallback()
{
#if ORAGE_SYNTH
    if (proc == nullptr) return;
    proc->flushMidiMapIfDirty();
    if (modDst > 0)                                                            // anneaux : on suit la matrice et les sources vivantes (macros, molette)
    {
        OrageAudioProcessor::KnobMod km[2]; const int n = proc->knobMods (modDst, km);
        int hs = n * 977 + (int) (slider.getValue() * 1000.0);
        for (int k = 0; k < n; ++k) hs += km[k].src * 131 * (k + 1) + km[k].dir * 7919 + (int) (km[k].amt * 1000.f) + (int) (proc->modSourceLive (km[k].src) * 1000.f);
        if (hs != hash || n != nMods) { hash = hs; nMods = n; repaint(); }
        const int wantMs = n > 0 ? 40 : 160;
        if (getTimerInterval() != wantMs) startTimer (wantMs);
    }
    const int cc = proc->ccAt (mapIdx); const bool lr = proc->learningAt (mapIdx);
    if (cc != shownCc || lr != shownLearn || look::showMidi != shownShow) { shownCc = cc; shownLearn = lr; shownShow = look::showMidi; repaint(); }
#endif
}

void KnobUnit::mouseDown (const juce::MouseEvent& e)
{
#if ORAGE_SYNTH
    if (! e.mods.isPopupMenu() || proc == nullptr || (mapIdx < 0 && modDst <= 0)) return;
    const int macroK = (paramId.length() == 4 && paramId.startsWith ("s_m")) ? paramId.getLastCharacters (1).getIntValue() - 1 : -1;
    const int cc = mapIdx >= 0 ? proc->ccAt (mapIdx) : -1, dflt = mapIdx >= 0 ? proc->defaultCcOf (paramId) : -1, mode = proc->takeoverMode.load();
    const bool learning = mapIdx >= 0 && proc->learningAt (mapIdx);
    juce::PopupMenu m;
    if (modDst > 0)                                                            // modulation : sources classees par categorie, 2 par potard
    {
        OrageAudioProcessor::KnobMod km[2]; const int n = proc->knobMods (modDst, km);
        auto has = [&] (int s) { for (int k = 0; k < n; ++k) if (km[k].src == s) return true; return false; };
        auto fam = [&] (const char* title, std::vector<int> srcs)
        {
            juce::PopupMenu sub;
            for (int s : srcs) sub.addItem (100 + s, kModSrcNames[s], n < 2 || has (s), has (s));
            m.addSubMenu (juce::String::fromUTF8 (title), sub);
        };
        m.addSectionHeader (juce::String::fromUTF8 ("Modulation de ce potard (2 sources max)"));
        fam ("Assigner \xc3\xa0  >  LFO", { MsLfo1, MsLfo2, MsLfo3, MsLfo4 });
        fam ("Assigner \xc3\xa0  >  MACROS", { MsMac1, MsMac2, MsMac3, MsMac4, MsMac5, MsMac6, MsMac7, MsMac8 });
        fam ("Assigner \xc3\xa0  >  ENVELOPPES", { MsEnv, MsAmpEnv, MsEnv3 });
        fam ("Assigner \xc3\xa0  >  JEU", { MsVel, MsWheel, MsChanAT, MsPolyAT, MsKey, MsRandom });
        fam ("Assigner \xc3\xa0  >  PISTES ARP", { MsArp1, MsArp2, MsArp3, MsArp4, MsArp5, MsArp6, MsArp7, MsArp8 });
        static const char* const dirName[3] { "Avant  (l'anneau part du potard vers le haut)", "Arri\xc3\xa8re  (l'anneau part du potard vers le bas)", "Les deux  (l'anneau s'\xc3\xa9largit des deux c\xc3\xb4t\xc3\xa9s)" };
        for (int k = 0; k < n; ++k)                                            // sens de chaque anneau : avant / arriere / les deux
        {
            juce::PopupMenu sd;
            for (int d = 0; d < 3; ++d) sd.addItem (300 + km[k].slot * 3 + d, juce::String::fromUTF8 (dirName[d]), true, km[k].dir == d);
            m.addSubMenu (juce::String::fromUTF8 ("Sens de l'anneau  >  ") + kModSrcNames[km[k].src], sd);
        }
        for (int k = 0; k < n; ++k)
            m.addItem (200 + km[k].slot, juce::String::fromUTF8 ("Supprimer : ") + kModSrcNames[km[k].src] + "  (" + juce::String (juce::roundToInt (km[k].amt * 100.f)) + " %)");
        if (n >= 2) m.addItem (999, juce::String::fromUTF8 ("2 sources d\xc3\xa9j\xc3\xa0 : supprime-en une pour en changer"), false);
        if (n > 0) m.addItem (998, juce::String::fromUTF8 ("Ctrl + clic gauche et glisser sur le potard : r\xc3\xa9gler l'anneau"), false);
        if (mapIdx >= 0) m.addSeparator();
    }
    if (mapIdx >= 0) {
    m.addItem (1, learning ? "Annuler l'apprentissage MIDI" : juce::String::fromUTF8 (cc >= 0 ? "R\xc3\xa9" "assigner MIDI" : "Assigner MIDI") + " (bouge un potard du clavier)" + (cc >= 0 ? "  [CC " + juce::String (cc) + "]" : juce::String()));
    m.addItem (2, juce::String ("Supprimer l'assignation MIDI") + (cc >= 0 ? "  [CC " + juce::String (cc) + "]" : juce::String()), cc >= 0);
    if (dflt >= 0) m.addItem (3, "Remettre le CC d'origine (" + juce::String (dflt) + ")", cc != dflt);
    m.addSeparator();
    m.addSectionHeader (juce::String::fromUTF8 ("Reprise de valeur (tous les potards)"));
    m.addItem (11, juce::String::fromUTF8 ("SCALE : rejoint le potard sans saut (conseill\xc3\xa9)"), true, mode == 0);
    m.addItem (12, juce::String::fromUTF8 ("PICKUP : attend que le potard croise la valeur"), true, mode == 1);
    m.addItem (13, juce::String::fromUTF8 ("DIRECT : saute \xc3\xa0 la position du potard"), true, mode == 2);
    }
    if (macroK >= 0 && macroK < 8) { m.addSeparator(); m.addItem (50, juce::String::fromUTF8 ("Renommer la macro...")); }
    auto* pr = proc; const auto id = paramId; const int dst = modDst;
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [pr, id, learning, dst, macroK] (int r)
    {
        if (r == 50 && macroK >= 0)
        {
            auto* w = new juce::AlertWindow ("MACRO " + juce::String (macroK + 1), juce::String::fromUTF8 ("Nom de la macro (vide = nom automatique) :"), juce::MessageBoxIconType::NoIcon);
            w->addTextEditor ("n", pr->macroName (macroK));
            w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
            w->addButton ("ANNULER", 0, juce::KeyPress (juce::KeyPress::escapeKey));
            w->enterModalState (true, juce::ModalCallbackFunction::create ([w, pr, macroK] (int ok) { if (ok == 1) pr->setMacroName (macroK, w->getTextEditorContents ("n").trim().toUpperCase().substring (0, 14)); }), true);
            return;
        }
        if (r >= 100 && r < 200) pr->assignKnobMod (dst, r - 100);
        else if (r >= 200 && r < 300) pr->clearKnobMod (r - 200);
        else if (r >= 300 && r < 400) pr->setKnobModDir ((r - 300) / 3, (r - 300) % 3);
        else if (r == 1) { if (learning) pr->cancelMidiLearn(); else pr->startMidiLearn (id); }
        else if (r == 2) pr->clearMidiAssign (id);
        else if (r == 3) pr->defaultMidiAssign (id);
        else if (r >= 11 && r <= 13) { pr->takeoverMode.store (r - 11); pr->markMidiMapDirty(); }
    });
#else
    juce::ignoreUnused (e);
#endif
}

juce::String KnobUnit::valueString() const
{
    if (valueText) return valueText (slider.getValue());
    if (! choices.isEmpty()) return choices[juce::jlimit (0, choices.size() - 1, juce::roundToInt (slider.getValue()))];
    if (prm == nullptr) return {};
    const auto rg = prm->getNormalisableRange();
    const double v = slider.getValue();
    if (rg.start == 0.f && rg.end == 1.f) return juce::String (juce::roundToInt (v * 100.0)) + " %";
    if (rg.start == -1.f && rg.end == 1.f) return (v > 0.0005 ? "+" : "") + juce::String (juce::roundToInt (v * 100.0)) + " %";
    return juce::String (v, std::abs (v) >= 100.0 ? 0 : 1) + (prm->getLabel().isNotEmpty() ? " " + prm->getLabel() : juce::String());
}

void KnobUnit::resized()
{
    auto b = getLocalBounds().withTrimmedBottom (modern::zone (this) ? 28 : 16);   // v30 : une ligne de plus pour la valeur
    if (! choices.isEmpty() && choices.size() <= 8)                                 // potard cranté : place pour les libellés autour (les plus longs sur les cotes ne doivent pas sortir du cadre)
    {
        const juce::Font f (juce::FontOptions (8.8f, juce::Font::bold));
        int side = 0;
        for (int i = 0; i < choices.size(); ++i)
        {
            const float a = juce::MathConstants<float>::pi * (1.2f + 1.6f * (choices.size() > 1 ? (float) i / (float) (choices.size() - 1) : 0.5f));
            side = juce::jmax (side, (int) ((float) juce::GlyphArrangement::getStringWidthInt (f, choices[i]) * std::abs (std::sin (a))));
        }
        const int d = juce::jmin ((int) (juce::jmin (b.getWidth(), b.getHeight()) * 0.74f), (int) ((float) (b.getWidth() - 2 * side - 8) / 1.04f));
        b = b.withSizeKeepingCentre (d, d);
    }
    else if (! choices.isEmpty()) b = b.withSizeKeepingCentre ((int) (juce::jmin (b.getWidth(), b.getHeight()) * 0.74f), (int) (juce::jmin (b.getWidth(), b.getHeight()) * 0.74f));
    slider.setBounds (b);
}

void KnobUnit::setCvActive (bool a) { if (a != cvActive) { cvActive = a; repaint(); } }

#if ORAGE_SYNTH
static const juce::Colour kRingCol[2] { juce::Colour (0xff3d9bff), juce::Colour (0xff3fe0c0) };
// Ctrl + clic gauche + glisser : regle la quantite d'une source (anneau). Zone exterieure du potard = anneau 1, centre = anneau 2.
bool KnobUnit::modInterceptor (const juce::MouseEvent& e, int phase)
{
    if (proc == nullptr || modDst <= 0) return false;
    if (phase == 0)
    {
        if (! e.mods.isCtrlDown() || e.mods.isPopupMenu()) return false;
        OrageAudioProcessor::KnobMod km[2]; const int n = proc->knobMods (modDst, km);
        if (n == 0) return true;                                                   // rien a regler : on ne tourne pas le potard par accident
        int k = 0;
        if (n == 2)
        {
            const auto c = slider.getLocalBounds().toFloat().getCentre();
            const float r = juce::jmin ((float) slider.getWidth(), (float) slider.getHeight()) * 0.5f;
            k = e.position.getDistanceFrom (c) >= 0.62f * r ? 0 : 1;
        }
        ringSlot = km[k].slot; ringStartAmt = km[k].amt; dragStartY = e.position.y;
        dragText = juce::String (kModSrcNames[km[k].src]);
        return true;
    }
    if (ringSlot < 0) return true;
    if (phase == 1)
    {
        const float amt = juce::jlimit (0.f, 1.f, ringStartAmt + (dragStartY - e.position.y) / 150.f);       // la quantite grandit vers le haut ; le sens (avant / arriere / les deux) est celui du routage
        proc->setKnobModAmt (ringSlot, amt);
        dragText = dragText.upToFirstOccurrenceOf ("  ", false, false) + "  " + juce::String (juce::roundToInt (amt * 100.f)) + " %";
        repaint();
    }
    else { ringSlot = -1; dragText = {}; repaint(); }
    return true;
}

void KnobUnit::paintOverChildren (juce::Graphics& g)
{
    if (proc == nullptr || modDst <= 0) return;
    OrageAudioProcessor::KnobMod km[2]; const int n = proc->knobMods (modDst, km);
    if (n == 0) return;
    const auto sb = slider.getBounds().toFloat();
    const auto c = sb.getCentre();
    const float r = juce::jmin (sb.getWidth(), sb.getHeight()) * 0.5f;
    const float sa = juce::MathConstants<float>::pi * 1.2f, ea = juce::MathConstants<float>::pi * 2.8f;
    const float base = (float) slider.valueToProportionOfLength (slider.getValue());
    const bool numbered = false;                                                 // chiffres 0..10 supprimes
    const float sw = juce::jlimit (1.5f, 2.2f, r * 0.047f);
    for (int k = 0; k < n; ++k)
    {
        const float rad = r * (numbered ? (k == 0 ? 0.705f : 0.64f) : (k == 0 ? 0.82f : 0.74f));       // entre le corps du potard et les graduations : jamais sur les chiffres ni sur les bords
        const float sc = OrageAudioProcessor::modScaleOfDst (modDst), span = std::fabs (km[k].amt) * sc;
        const float lo = juce::jlimit (0.f, 1.f, km[k].dir == 0 ? base : base - span), hi = juce::jlimit (0.f, 1.f, km[k].dir == 1 ? base : base + span);   // avant : [potard, +] ; arriere : [-, potard] ; les deux : [-, +]
        const float a0 = sa + lo * (ea - sa), a1 = sa + hi * (ea - sa);
        juce::Path p; p.addCentredArc (c.x, c.y, rad, rad, 0.f, a0, juce::jmax (a1, a0 + 0.02f), true);
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.strokePath (p, juce::PathStrokeType (sw + 1.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (kRingCol[k]); g.strokePath (p, juce::PathStrokeType (sw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float live = proc->modSourceLive (km[k].src);                        // point vivant : ou le reglage est reellement en ce moment
        if (live > -50.f)
        {
            const float pos = juce::jlimit (0.f, 1.f, base + sc * orage::slotMod (km[k].src, live, km[k].amt, km[k].dir)), a = sa + pos * (ea - sa);
            g.setColour (juce::Colours::white); g.fillEllipse (c.x + rad * std::sin (a) - 2.6f, c.y - rad * std::cos (a) - 2.6f, 5.2f, 5.2f);
            g.setColour (kRingCol[k]);           g.drawEllipse (c.x + rad * std::sin (a) - 2.6f, c.y - rad * std::cos (a) - 2.6f, 5.2f, 5.2f, 1.3f);
        }
    }
    if (dragText.isNotEmpty())
    {
        const auto box = juce::Rectangle<float> (c.x - 46.f, c.y - 9.f, 92.f, 18.f);
        g.setColour (juce::Colours::black.withAlpha (0.82f)); g.fillRoundedRectangle (box, 4.f);
        g.setColour (juce::Colours::white); g.setFont (font (10.5f)); g.drawText (dragText, box.toNearestInt(), juce::Justification::centred, false);
    }
}
#else
void KnobUnit::paintOverChildren (juce::Graphics&) {}
bool KnobUnit::modInterceptor (const juce::MouseEvent&, int) { return false; }
#endif

void KnobUnit::setChoices (const juce::StringArray& names)
{
    choices = names;
    resized();
    slider.getProperties().set ("numbered", false);
    slider.textFromValueFunction = [this] (double v) { return choices[juce::jlimit (0, juce::jmax (0, choices.size() - 1), juce::roundToInt (v))]; };
    if (names.size() > 8)                                                          // beaucoup de crans : points seulement, la valeur active s'ecrit dans l'etiquette
    {
        baseText = text;
        slider.onValueChange = [this] { repaint(); };
    }
    else slider.onValueChange = [this] { repaint(); };
    slider.setPopupDisplayEnabled (true, true, nullptr);
    repaint();
}

void KnobUnit::paint (juce::Graphics& g)
{
    const auto sb = slider.getBounds().toFloat();
    const auto c = sb.getCentre();
    const float r = juce::jmin (sb.getWidth(), sb.getHeight()) * 0.5f;
    const float sa = juce::MathConstants<float>::pi * 1.2f, ea = juce::MathConstants<float>::pi * 2.8f;
    const float alpha = slider.isEnabled() ? 1.f : 0.45f;
    const bool numbered = false;
    if (choices.size() > 8) text = baseText + "  " + choices[juce::jlimit (0, choices.size() - 1, juce::roundToInt (slider.getValue()))];
    if (! choices.isEmpty())                                                       // potard cranté : graduations nommées, la valeur active en clair
    {
        const int n = choices.size(), cur = juce::jlimit (0, n - 1, juce::roundToInt (slider.getValue()));
        g.setFont (font (8.8f));
        for (int i = 0; i < n; ++i)
        {
            const float a = sa + (n > 1 ? (float) i / (float) (n - 1) : 0.5f) * (ea - sa);
            g.setColour ((i == cur ? look::cvRing : look::print).withAlpha ((i == cur ? 1.f : 0.85f) * alpha));
            g.fillEllipse (c.x + r * 0.74f * std::sin (a) - 1.8f, c.y - r * 0.74f * std::cos (a) - 1.8f, 3.6f, 3.6f);
            if (n <= 8)                                                            // l'etiquette s'ecarte du potard de la moitie de sa largeur sur les cotes : jamais masquee par le bouton
            {
                const float tw = (float) juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), choices[i]), sn = std::sin (a);
                const float lx = c.x + (r * 1.02f + 0.5f * tw * std::abs (sn)) * sn;
                g.drawText (choices[i], (int) lx - 30, (int) (c.y - r * 1.0f * std::cos (a)) - 6, 60, 12, juce::Justification::centred, false);
            }
        }
    }
    else                                                                           // anneau lumineux fin (plus de chiffres 0..10) : plage, butees et repere du milieu
    {
        juce::Path arc; arc.addCentredArc (c.x, c.y, r * 0.93f, r * 0.93f, 0.f, sa, ea, true);
        g.setColour (juce::Colours::black.withAlpha (0.35f * alpha)); g.strokePath (arc, juce::PathStrokeType (2.6f));
        g.setColour (look::print.withAlpha (0.42f * alpha));          g.strokePath (arc, juce::PathStrokeType (1.1f));
        for (int i = 0; i <= 2; ++i)
        {
            const float a = sa + (float) i * 0.5f * (ea - sa), rad = r * 0.93f, dot = i == 1 ? 2.4f : 3.4f;
            g.setColour (look::print.withAlpha (0.9f * alpha));
            g.fillEllipse (c.x + rad * std::sin (a) - dot * 0.5f, c.y - rad * std::cos (a) - dot * 0.5f, dot, dot);
        }
    }
    if (! numbered && choices.isEmpty() && ! (loText == "0" && hiText == "10") && ! modern::zone (this))   // v30 : la valeur ecrite remplace les petites butees
    {
        g.setFont (font (9.5f));
        g.setColour (look::print.withAlpha (0.8f * alpha));
        g.drawText (loText, (int) (c.x - r * 0.78f) - 14, (int) (c.y + r * 0.88f), 28, 11, juce::Justification::centred, false);
        g.drawText (hiText, (int) (c.x + r * 0.78f) - 14, (int) (c.y + r * 0.88f), 28, 11, juce::Justification::centred, false);
    }
    if (slider.detent >= slider.getMinimum() && slider.detent <= slider.getMaximum())               // repere orange du cran
    {
        const float a = sa + (float) slider.valueToProportionOfLength (slider.detent) * (ea - sa), rad = r * (numbered ? 0.74f : 0.93f);
        g.setColour (look::cvRing.withAlpha (0.95f * alpha));
        g.fillEllipse (c.x + rad * std::sin (a) - 2.f, c.y - rad * std::cos (a) - 2.f, 4.f, 4.f);
    }
    const bool showVal = modern::zone (this);
    g.setFont (font (getWidth() < 80 ? 11.f : 12.f));
    g.setColour (look::print.withAlpha (0.95f * alpha));
    g.drawText (text, -4, getHeight() - (showVal ? 28 : 15), getWidth() + 8, 14, juce::Justification::centred, false);
    if (showVal)                                                                   // v30 : la valeur, discrete, sous le nom
    {
        g.setFont (font (10.f));
        g.setColour (look::print.withAlpha (0.72f * alpha));
        g.drawText (valueString(), -4, getHeight() - 14, getWidth() + 8, 13, juce::Justification::centred, false);
    }
#if ORAGE_SYNTH
    if (shownLearn || (look::showMidi && shownCc >= 0))                                              // assignation MIDI : petite etiquette orange dans le coin
    {
        const auto tag = shownLearn ? juce::String ("LEARN") : "CC" + juce::String (shownCc);
        g.setFont (font (8.5f));
        const int tw = juce::GlyphArrangement::getStringWidthInt (font (8.5f), tag) + 8, tx = getWidth() - tw - 1;
        g.setColour (juce::Colour (0xffe0662a).withAlpha (shownLearn ? 0.95f : 0.8f));
        g.fillRoundedRectangle ((float) tx, 1.f, (float) tw, 10.f, 3.f);
        g.setColour (juce::Colours::black.withAlpha (0.85f));
        g.drawText (tag, tx, 1, tw, 10, juce::Justification::centred, false);
    }
#endif
    if (cvActive)                                                            // un cable CV est branche sur ce reglage
    {
        g.setColour (look::cvRing.withAlpha (0.3f)); g.fillEllipse ((float) getWidth() - 17.f, 0.f, 15.f, 15.f);
        g.setColour (look::cvRing);                  g.fillEllipse ((float) getWidth() - 14.f, 3.f, 9.f, 9.f);
    }
}

// ================================================================ selecteur / interrupteurs
SegmentSelector::SegmentSelector (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::StringArray names)
    : labels (std::move (names)),
      attachment (*apvts.getParameter (id), [this] (float v) { selected = juce::roundToInt (v); repaint(); })
{
    attachment.sendInitialUpdate();
}

static void paintSegments (juce::Graphics& g, juce::Component& c, const juce::StringArray& labels, int selected);
void SegmentSelector::paint (juce::Graphics& g) { paintSegments (g, *this, labels, selected); }
void FuncSelector::paint (juce::Graphics& g) { paintSegments (g, *this, labels, selected); }
void FuncSelector::mouseDown (const juce::MouseEvent& e)
{
    const int n = labels.size();
    selected = juce::jlimit (0, n - 1, (int) (e.position.x / ((float) getWidth() / (float) n)));
    set (selected); repaint();
}
static void paintSegments (juce::Graphics& g, juce::Component& c, const juce::StringArray& labels, int selected)
{
    const int n = labels.size();
    auto getWidth = [&c] { return c.getWidth(); }; auto getHeight = [&c] { return c.getHeight(); };
    const float w = (float) getWidth() / (float) juce::jmax (1, n);
    for (int i = 0; i < n; ++i)
    {
        auto r = juce::Rectangle<float> (w * (float) i, 0.f, w, (float) getHeight()).reduced (2.f);
        const bool on = (i == selected);
        drawKey (g, r, on);
        drawJewel (g, juce::Rectangle<float> (6.f, 6.f).withCentre ({ r.getCentreX(), r.getY() + 6.5f }), on, juce::Colour (look::T().led));
        g.setColour (on ? (look::themeIdx == 3 ? juce::Colour (look::T().led).brighter (0.4f) : look::print) : look::print.withAlpha (0.72f));
        const auto glyphArea = r.withTrimmedTop (13.f).withTrimmedBottom (r.getHeight() > 36.f ? 11.f : 0.f).reduced (7.f, 2.f);
        if (modern::on)                                                               // v30 (essai, proposition 18) : octaves en pieds d'orgue, formes d'onde en icones
        {
            static const char* const feet[5][2] { { "-2", "32'" }, { "-1", "16'" }, { "0", "8'" }, { "+1", "4'" }, { "+2", "2'" } };
            juce::String t = labels[i];
            for (auto& f : feet) if (t == f[0]) t = f[1];
            const auto ga = r.withTrimmedTop (11.f).reduced (juce::jmax (5.f, r.getWidth() * 0.26f), juce::jmax (3.f, (r.getHeight() - 11.f) * 0.22f));
            if (t == labels[i] && drawGlyph (g, labels[i], ga)) continue;
            g.setFont (font (r.getHeight() >= 36.f ? 12.f : 10.5f));                    // v30 : plus lisible
            g.drawText (t, r.withTrimmedTop (10.f), juce::Justification::centred, false);
            continue;
        }
        if (r.getHeight() > 36.f && drawGlyph (g, labels[i], glyphArea))
        {
            g.setFont (font (8.f));
            g.drawText (labels[i], r.withTrimmedTop (r.getHeight() - 12.f), juce::Justification::centred, false);
        }
        else
        {
            g.setFont (font (9.5f));
            g.drawText (labels[i], r.withTrimmedTop (10.f), juce::Justification::centred, false);
        }
    }
}

void SegmentSelector::mouseDown (const juce::MouseEvent& e)
{
    const int n = labels.size();
    attachment.setValueAsCompleteGesture ((float) juce::jlimit (0, n - 1, (int) (e.position.x / ((float) getWidth() / (float) n))));
}

void LedToggle::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (2.f);
    const bool on = getToggleState();
    drawKey (g, r, on || down, over);
    drawJewel (g, juce::Rectangle<float> (7.f, 7.f).withCentre ({ r.getX() + 12.f, r.getCentreY() }), on, juce::Colour (look::T().led));
    g.setColour (on ? (look::themeIdx == 3 ? juce::Colour (look::T().led).brighter (0.4f) : look::print) : look::print.withAlpha (0.72f));
    g.setFont (font (modern::on && r.getHeight() >= 30.f ? 11.5f : 10.f));       // v30 : plus lisible en nouvelle interface
    g.drawText (getButtonText(), r.withTrimmedLeft (24.f), juce::Justification::centredLeft, false);
}

void FootSwitch::paintButton (juce::Graphics& g, bool, bool down)
{
    auto b = getLocalBounds().toFloat();
    const bool on = getToggleState();
    drawJewel (g, juce::Rectangle<float> (12.f, 12.f).withCentre ({ b.getCentreX(), b.getY() + 8.f }), on, juce::Colour (0xffff3b2a));
    const float d = juce::jmin (b.getWidth() - 8.f, b.getHeight() - 22.f) * (down ? 0.95f : 1.f);
    const juce::Point<float> c (b.getCentreX(), b.getY() + 20.f + (b.getHeight() - 20.f) * 0.5f);
    drawKnobBody (g, c, d * 0.5f, 0.f, 1.f, false);
    g.setColour (juce::Colour (0xff1a1816));
    g.setFont (font (11.f));
    g.drawText ("ON", juce::Rectangle<float> (d, d).withCentre (c), juce::Justification::centred, false);
}

// ================================================================ vumeter a aiguille (patine, papier jauni)
void VuMeter::tick()
{
    shown += (target > shown ? 0.45f : 0.12f) * (target - shown);          // balistique : montee rapide, retombee lente
    if (std::fabs (shown - lastDrawn) > 0.03f) { lastDrawn = shown; repaint(); }
}

void VuMeter::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (1.f);
    juce::Graphics::ScopedSaveState ss (g);
    juce::Path clip; clip.addRoundedRectangle (b, 4.f);
    g.reduceClipRegion (clip);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffddd3ab), b.getX(), b.getY(), juce::Colour (0xff9a8e66), b.getX(), b.getBottom(), false));
    g.fillRect (b);
    juce::Random rr (77);
    for (int k = 0; k < 70; ++k)                                                // taches de vieillissement
    {
        g.setColour (juce::Colour (0xff5a4a28).withAlpha (0.03f + 0.07f * rr.nextFloat()));
        const float s = 2.f + rr.nextFloat() * 7.f;
        g.fillEllipse (b.getX() + rr.nextFloat() * b.getWidth(), b.getY() + rr.nextFloat() * b.getHeight(), s, s);
    }

    const juce::Point<float> pivot (b.getCentreX(), b.getBottom() + 14.f);
    const float R = b.getHeight() * 0.98f + 6.f, a0 = -0.62f, a1 = 0.62f;
    auto dir = [] (float a) { return juce::Point<float> (std::sin (a), -std::cos (a)); };

    for (int i = 0; i <= 20; ++i)                                               // graduations 0..20 dB
    {
        const float a = a0 + (a1 - a0) * (float) i / 20.f, len = (i % 5 == 0) ? 9.f : 5.f;
        const auto p1 = pivot + dir (a) * (R - len), p2 = pivot + dir (a) * R;
        g.setColour (i >= 15 ? juce::Colour (0xffa81c10) : juce::Colour (0xff2a2418));
        g.drawLine (p1.x, p1.y, p2.x, p2.y, (i % 5 == 0) ? 1.6f : 1.f);
        if (i % 5 == 0)
        {
            const auto t = pivot + dir (a) * (R - 19.f);
            g.setFont (font (9.f));
            g.drawText (juce::String (i), (int) t.x - 10, (int) t.y - 6, 20, 12, juce::Justification::centred, false);
        }
    }
    g.setColour (juce::Colour (0xff2a2418));
    g.setFont (font (8.5f));
    g.drawText ("GAIN REDUCTION", b.withTrimmedTop (3.f).withHeight (12.f), juce::Justification::centred, false);
    g.drawText ("dB", b.withTrimmedLeft (6.f).withTrimmedTop (b.getHeight() - 15.f), juce::Justification::centredLeft, false);

    const float v = juce::jlimit (0.f, 21.f, shown), a = a0 + (a1 - a0) * v / 20.f;
    const auto tip = pivot + dir (a) * (R - 3.f);
    g.setColour (juce::Colours::black.withAlpha (0.25f));                        // ombre de l'aiguille
    g.drawLine (pivot.x + 2.f, pivot.y + 1.f, tip.x + 2.f, tip.y + 1.f, 1.6f);
    g.setColour (juce::Colour (0xff101010));
    g.drawLine (pivot.x, pivot.y, tip.x, tip.y, 1.6f);

    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.20f), b.getX(), b.getY(),      // reflet du verre
                                             juce::Colours::white.withAlpha (0.f), b.getX() + b.getWidth() * 0.6f, b.getBottom(), false));
    g.fillRect (b);
    g.setColour (juce::Colour (0xff1b1b1d));
    g.drawRoundedRectangle (b, 4.f, 3.f);
}

void LedLamp::paint (juce::Graphics& g)
{
    const auto led = juce::Rectangle<float> (14.f, 14.f).withCentre ({ (float) getWidth() * 0.5f, 10.f });
    if (lit) { g.setColour (juce::Colour (0xff5be36b).withAlpha (0.35f)); g.fillEllipse (led.expanded (5.f)); }
    g.setColour (lit ? juce::Colour (0xff6bff7a) : juce::Colour (0xff10260f));
    g.fillEllipse (led);
    g.setColour (look::print.withAlpha (0.6f));
    g.drawEllipse (led, 1.f);
    g.setColour (look::print.withAlpha (0.9f));
    g.setFont (font (9.f));
    g.drawText (text, 0, 22, getWidth(), 12, juce::Justification::centred, false);
}

// ================================================================ prise jack
Jack::Jack (PatchBay& o, JackKind k, int i) : kind (k), index (i), owner (o) { setSize (28, 28); }

juce::Point<float> Jack::socketCentre() const { return owner.centreOf (*this); }

void Jack::paint (juce::Graphics& g)
{
    const juce::Rectangle<float> s (3.f, 3.f, 22.f, 22.f);
    const bool cv = kind == JackKind::CvIn || kind == JackKind::CvOut;
    g.setColour (cv ? look::cvRing : look::print.withAlpha (0.9f));                       // anneau serigraphie
    g.drawEllipse (s.expanded (2.5f), 1.6f);
    if (highlight) { g.setColour (juce::Colour (0xff7be37b).withAlpha (0.4f)); g.fillEllipse (s.expanded (5.f)); }
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffbcbcc0), s.getX(), s.getY(), juce::Colour (0xff4a4a50), s.getRight(), s.getBottom(), false));
    g.fillEllipse (s.reduced (2.f));
    g.setColour (juce::Colour (0xff26262a));
    g.drawEllipse (s.reduced (2.f), 1.f);
    juce::Random rr (index * 17 + (int) kind * 101);
    for (int k = 0; k < 7; ++k)
    {
        g.setColour (juce::Colour (0xff2c2c30).withAlpha (0.5f));
        g.fillRect (s.getX() + 4.f + rr.nextFloat() * 14.f, s.getY() + 4.f + rr.nextFloat() * 14.f, 1.5f, 1.5f);
    }
    g.setColour (juce::Colour (0xff050506));
    g.fillEllipse (s.reduced (7.5f));
    g.setColour (juce::Colour (0xff9a9aa0).withAlpha (0.5f));
    g.drawEllipse (s.reduced (7.5f), 1.f);
    if (kind == JackKind::CvOut)                                                          // voyant d'activite
    {
        const float v = owner.proc.engine.modLed[index].load();
        g.setColour (juce::Colour (0xffff3a1a).withAlpha (0.12f + 0.88f * v));
        g.fillEllipse (1.f, 1.f, 6.f, 6.f);
    }
}

void Jack::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { owner.clearJack (*this); return; }
    owner.beginDrag (*this);
}
void Jack::mouseDrag (const juce::MouseEvent& e) { owner.dragMoved (e.getEventRelativeTo (&owner).getPosition()); }
void Jack::mouseUp (const juce::MouseEvent& e)   { owner.endDrag (e.getEventRelativeTo (&owner).getPosition()); }
void Jack::mouseDoubleClick (const juce::MouseEvent&) { owner.clearJack (*this); }
void Jack::mouseEnter (const juce::MouseEvent&) { owner.hover (this); }
void Jack::mouseExit (const juce::MouseEvent&)  { owner.hover (nullptr); }

// ================================================================ calque des cables
PatchBay::PatchBay (OrageAudioProcessor& p) : proc (p)
{
    setInterceptsMouseClicks (false, false);
}

Jack* PatchBay::makeJack (juce::Component& parent, JackKind k, int index)
{
    jacks.push_back (std::make_unique<Jack> (*this, k, index));
    auto* j = jacks.back().get();
    parent.addAndMakeVisible (*j);
    switch (k)
    {
        case JackKind::AudioOut: audioOutJ[index] = j; break;
        case JackKind::AudioIn:  audioInJ[index] = j; break;
        case JackKind::CvOut:    cvOutJ[index] = j; break;
        case JackKind::CvIn:     cvInJ[index] = j; break;
    }
    return j;
}

juce::Point<float> PatchBay::centreOf (const Jack& j) const
{
    return getLocalPoint (&j, j.getLocalBounds().getCentre()).toFloat();
}

bool PatchBay::usable (const Jack* j) const
{
    if (j == nullptr) return false;
    for (const juce::Component* p = j; p != nullptr; p = p->getParentComponent())          // visible = toute la chaine de parents l'est
        if (! p->isVisible()) return false;
    if (auto* vp = j->findParentComponentOfClass<juce::Viewport>())                       // prise defilee hors du rack : pas de cable
        if (! vp->getLocalBounds().contains (vp->getLocalPoint (j, j->getLocalBounds().getCentre()))) return false;
    return true;
}

uint32_t PatchBay::stateHash() const
{
    uint32_t h = cablesVisible ? 17u : 19u;
    for (auto& a : proc.engine.audioIn) h = h * 31u + a.load();
    for (auto& c : proc.engine.cvIn)    h = h * 31u + c.load();
    for (auto& j : jacks)
        if (usable (j.get()))
        {
            const auto p = centreOf (*j);
            h = h * 31u + (uint32_t) ((int) p.x * 4099 + (int) p.y);
        }
    h = h * 31u + (hovered != nullptr ? 1u : 0u);
    return h;
}

void PatchBay::repaintLeds() { for (auto* j : cvOutJ) if (usable (j)) j->repaint(); }

void PatchBay::beginDrag (Jack& j)
{
    dragFrom = &j;
    dragPos = centreOf (j);
    auto isSrc = [] (JackKind k) { return k == JackKind::AudioOut || k == JackKind::CvOut; };
    auto isAudio = [] (JackKind k) { return k == JackKind::AudioOut || k == JackKind::AudioIn; };
    for (auto& o : jacks)
    {
        o->highlight = usable (o.get()) && o.get() != &j && isSrc (o->kind) != isSrc (j.kind) && isAudio (o->kind) == isAudio (j.kind);
        o->repaint();
    }
}

void PatchBay::dragMoved (juce::Point<int> p) { dragPos = p.toFloat(); repaint(); }

void PatchBay::tryConnect (Jack& a, Jack& b)
{
    auto isSrc = [] (JackKind k) { return k == JackKind::AudioOut || k == JackKind::CvOut; };
    Jack* s = &a; Jack* d = &b;
    if (! isSrc (a.kind)) std::swap (s, d);
    if (s->kind == JackKind::AudioOut && d->kind == JackKind::AudioIn)      proc.engine.setAudioCable (s->index, d->index, true);
    else if (s->kind == JackKind::CvOut && d->kind == JackKind::CvIn)       proc.engine.setCvCable (s->index, d->index, true);
}

void PatchBay::endDrag (juce::Point<int> p)
{
    if (dragFrom != nullptr)
    {
        for (auto& o : jacks)
            if (o.get() != dragFrom && usable (o.get()) && centreOf (*o).getDistanceFrom (p.toFloat()) < 18.f) { tryConnect (*dragFrom, *o); break; }
        dragFrom = nullptr;
    }
    for (auto& o : jacks) if (o->highlight) { o->highlight = false; o->repaint(); }
    repaint();
}

void PatchBay::clearJack (Jack& j)
{
    auto& e = proc.engine;
    switch (j.kind)
    {
        case JackKind::AudioIn:  e.audioIn[j.index].store (0); break;
        case JackKind::CvIn:     e.cvIn[j.index].store (0); break;
        case JackKind::AudioOut: for (int d = NOct; d < kNumNodes; ++d) e.setAudioCable (j.index, d, false); break;
        case JackKind::CvOut:    for (int d = 0; d < kNumCv; ++d) e.setCvCable (j.index, d, false); break;
    }
    dragFrom = nullptr;
    repaint();
}

void PatchBay::paint (juce::Graphics& g)
{
    if (! cablesVisible && dragFrom == nullptr) return;
    auto& e = proc.engine;

    std::vector<int> seq { (int) NIn };                                                  // INPUT, modules du rack, OUTPUT
    for (int n : e.getRack()) seq.push_back (n);
    seq.push_back ((int) NOut);
    uint32_t activeSrc = 0;
    for (int n : seq) if (n != NOut) activeSrc |= 1u << n;

    // cablage par defaut (normalise) : traits pointilles tant que l'entree n'est pas cablee
    const float dashes[2] { 4.f, 4.f };
    for (size_t i = 1; i < seq.size(); ++i)
    {
        const int nd = seq[i], prev = seq[i - 1];
        if ((e.audioIn[nd].load() & activeSrc) != 0 || ! usable (audioOutJ[prev]) || ! usable (audioInJ[nd])) continue;
        juce::Path line, dashed;
        line.startNewSubPath (centreOf (*audioOutJ[prev]));
        line.lineTo (centreOf (*audioInJ[nd]));
        juce::PathStrokeType (1.4f).createDashedStroke (dashed, line, dashes, 2);
        g.setColour (look::print.withAlpha (0.3f));
        g.fillPath (dashed);
    }

    auto involved = [this] (const Jack* a, const Jack* b) { return hovered != nullptr && (hovered == a || hovered == b); };
    auto drawIf = [&] (Jack* a, Jack* b, juce::Colour col)
    {
        if (! usable (a) || ! usable (b)) return;
        const bool hot = involved (a, b);
        drawCable (g, centreOf (*a), centreOf (*b), col, hot ? 1.f : 0.72f, hot ? 1.2f : 0.f);
    };
    for (int n : seq)
    {
        if (n == NIn) continue;
        const uint32_t m = e.audioIn[n].load() & activeSrc;
        for (int s = 0; s < NOut; ++s)
            if (m & (1u << s)) drawIf (audioOutJ[s], audioInJ[n], kCablePalette[(s * 3 + n) % 6]);
    }
    for (int d = 0; d < kNumCv; ++d)
    {
        const uint32_t m = e.cvIn[d].load();
        for (int s = 0; s < kNumSrc; ++s)
            if (m & (1u << s)) drawIf (cvOutJ[s], cvInJ[d], kCablePalette[(s + 2 * d + 1) % 6]);
    }
    if (dragFrom != nullptr)
        drawCable (g, centreOf (*dragFrom), dragPos, juce::Colour (0xffe6e4da), 0.9f);
}

// ================================================================ panneau patchbay
namespace
{
const char* cvName (int d)
{
    static const char* n[orage::kNumCv] { "DRIVE", "CLIP", "UNCERT.", "HPF", "LPF", "PEAK", "DESTROY", "D.RATE", "SPRING", "MIX", "S&H IN", "S&H CLK", "STUT GO", "STUT LEN", "STUT DEC", "STUT PIT", "STUT MIX" };
    return n[juce::jlimit (0, (int) orage::kNumCv - 1, d)];
}
int cvOwner (int d)                                         // module qui porte la destination (-1 = toujours disponible)
{
    switch (d)
    {
        case CvDrive: case CvClip: case CvUnc: return NDist;
        case CvHpf: case CvLpf: case CvPeak:   return NFilter;
        case CvDestroy: case CvDRate:          return NDestroy;
        case CvSpring:                         return NSpring;
        case CvStutOn: case CvStutLen: case CvStutDecay: case CvStutPitch: case CvStutMix: return NStut;
        default:                               return -1;
    }
}
}

void PatchPanel::layoutJacks()
{
    labels.clear();
    auto& e = owner.proc.engine;
    std::vector<int> seq { (int) NIn };
    for (int n : e.getRack()) seq.push_back (n);
    seq.push_back ((int) NOut);
    for (int n = 0; n < kNumNodes; ++n)
    {
        if (audioOut[n] != nullptr) audioOut[n]->setVisible (false);
        if (audioIn[n] != nullptr)  audioIn[n]->setVisible (false);
    }
    const int x0 = 12, y0 = 58, pitch = 26, inX = 196, outX = 252;
    for (size_t i = 0; i < seq.size(); ++i)
    {
        const int n = seq[i], y = y0 + (int) i * pitch;
        labels.push_back ({ nodeName (n), { x0, y - 7, 150, 14 }, false, false });
        if (audioIn[n] != nullptr)  { audioIn[n]->setVisible (true);  audioIn[n]->setCentrePosition (inX, y); }
        if (audioOut[n] != nullptr) { audioOut[n]->setVisible (true); audioOut[n]->setCentrePosition (outX, y); }
    }
    ySrc = y0 + ((int) seq.size() - 1) * pitch + 76;                                         // sorties de modulation : juste sous la derniere ligne audio (v26 : avant, place reservee pour 13 modules -> grand vide)
    static const char* srcNames[kNumSrc] { "LFO 1", "LFO 2", "S&H", "ENV" };
    for (int s = 0; s < kNumSrc; ++s)
    {
        const int cx = 12 + 36 + s * 70;
        cvOut[s]->setCentrePosition (cx, ySrc);
        labels.push_back ({ srcNames[s], { cx - 35, ySrc + 20, 70, 12 }, false, true });
    }
    const int yCv = ySrc + 78;                                                               // entrees CV : celles des modules presents, serrees (pas de trou)
    int k = 0;
    for (int d = 0; d < kNumCv; ++d)
    {
        const int ow = cvOwner (d);
        const bool avail = ow < 0 || e.inRack (ow);
        cvIn[d]->setVisible (avail);
        if (! avail) continue;
        const int cx = 12 + 28 + (k % 5) * 56, cy = yCv + (k / 5) * 50;
        cvIn[d]->setCentrePosition (cx, cy);
        labels.push_back ({ cvName (d), { cx - 28, cy + 20, 56, 12 }, false, true });
        ++k;
    }
    juce::StringArray absent;                                                                // les autres : simple liste grisee (module a ajouter au rack)
    for (int d = 0; d < kNumCv; ++d) { const int ow = cvOwner (d); if (ow >= 0 && ! e.inRack (ow)) absent.add (cvName (d)); }
    absentText = absent.isEmpty() ? juce::String() : fr ("Avec un module en plus : ") + absent.joinIntoString (juce::String (juce::CharPointer_UTF8 (" \xc2\xb7 ")));
    absentY = yCv + ((k + 4) / 5) * 50 - 8;
    repaint();
}

void PatchPanel::paint (juce::Graphics& g)
{
    drawPlate (g, getLocalBounds().toFloat());
    auto head = [&] (const juce::String& t, int y)
    {
        g.setColour (look::print.withAlpha (0.95f));
        g.setFont (font (11.f));
        g.drawText (t, 12, y, getWidth() - 24, 16, juce::Justification::centredLeft, false);
        g.setColour (look::print.withAlpha (0.35f));
        g.fillRect (12, y + 19, getWidth() - 24, 1);
    };
    head ("PATCHBAY", 5);
    g.setColour (look::print.withAlpha (0.7f));
    g.setFont (font (9.f));
    g.drawText ("IN", 196 - 20, 36, 40, 11, juce::Justification::centred, false);
    g.drawText ("OUT", 252 - 20, 36, 40, 11, juce::Justification::centred, false);
    g.drawText ("AUDIO", 12, 36, 100, 11, juce::Justification::centredLeft, false);
    head ("MODULATION OUT", ySrc - 46);
    head ("CV IN", ySrc + 40);
    if (absentText.isNotEmpty())
    {
        g.setColour (look::cvRing.withAlpha (0.4f));
        g.setFont (font (8.5f, false));
        g.drawFittedText (absentText, 14, absentY, getWidth() - 28, 30, juce::Justification::topLeft, 3);
    }
    g.setColour (look::print.withAlpha (0.55f));
    g.setFont (font (8.5f, false));
    g.drawFittedText (fr ("Glisser d'une sortie vers une entr\xc3\xa9" "e.  Double-clic sur une prise : d\xc3\xa9" "brancher."),
                      14, getHeight() - 27, getWidth() - 28, 21, juce::Justification::centredLeft, 2);
}

void PatchPanel::paintOverChildren (juce::Graphics& g)
{
    g.setFont (font (9.5f));
    for (const auto& l : labels)
    {
        g.setColour ((l.cv ? look::cvRing : look::print).withAlpha (l.dim ? 0.3f : 0.95f));
        g.drawText (l.text, l.r, l.cv ? juce::Justification::centred : juce::Justification::centredLeft, false);
    }
    drawSpecks (g, getLocalBounds());
}

// ================================================================ module
ModuleUnit::ModuleUnit (RackView* rack, int n, const juce::String& t, int h, bool f)
    : node (n), title (t), fullHeight (h), fixed (f), rackView (rack) {}

ModuleUnit::Region ModuleUnit::regionAt (juce::Point<int> p) const
{
    if (p.y > 24) return None;
    if (fixed) return None;
    if (arrows())
    {
        const int xa = getWidth() - (isActive ? 98 : 62) - 32;
        if (std::abs (p.x - xa) < 11) return Up;
        if (std::abs (p.x - (xa + 22)) < 11) return Down;
    }
    if (p.x > getWidth() - 30) return Remove;
    if (p.x > getWidth() - 58) return Collapse;
    if (p.x > getWidth() - 92 && isActive) return Power;
    return Handle;
}

void ModuleUnit::addJack (Jack* j, int col, int row, const juce::String& label)
{
    jackSlots.push_back ({ j, col, row, label });
    jackCols = juce::jmax (jackCols, col + 1);
}

// ---------------------------------------------------------------- circuit anime : grille transparente + composants qui s'allument avec le signal
juce::Rectangle<float> ModuleUnit::animRect() const
{
    const auto b = getLocalBounds().toFloat().reduced (1.f);
    const float cw = juce::jmin (280.f, b.getWidth() * 0.26f), top = 22.f + 8.f;
    return { b.getRight() - (float) jackStripWidth() - cw - 12.f, b.getY() + top, cw, juce::jmax (10.f, b.getHeight() - top - 10.f) };
}

void ModuleUnit::tickAnim()
{
    float target = 0.f;
    if (level && (! isActive || isActive())) target = juce::jlimit (0.f, 1.f, std::sqrt (juce::jmax (0.f, level())) * 1.25f);
    glow += (target - glow) * (target > glow ? 0.5f : 0.1f);
    animT += (1.f / 30.f) * (0.35f + 2.4f * glow);
    if (! collapsed && isShowing() && (glow > 0.004f || lastGlow > 0.004f)) repaint (animRect().expanded (3.f).toNearestInt());
    lastGlow = glow;
}

void ModuleUnit::drawCircuit (juce::Graphics& g, juce::Rectangle<float> r, int seed, float glowV, float t, juce::Colour accent) const
{
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (r.toNearestInt());
    const float cell = 16.f;
    const int cols = juce::jmax (3, (int) (r.getWidth() / cell)), rows = juce::jmax (3, (int) (r.getHeight() / cell));
    const float ox = r.getX() + (r.getWidth() - (float) cols * cell) * 0.5f, oy = r.getY() + (r.getHeight() - (float) rows * cell) * 0.5f;
    auto P = [&] (int cx, int cy) { return juce::Point<float> (ox + ((float) cx + 0.5f) * cell, oy + ((float) cy + 0.5f) * cell); };
    // grille transparente
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    for (int i = 0; i <= cols; ++i) g.drawVerticalLine ((int) (ox + (float) i * cell), oy, oy + (float) rows * cell);
    for (int j = 0; j <= rows; ++j) g.drawHorizontalLine ((int) (oy + (float) j * cell), ox, ox + (float) cols * cell);
    // composants poses sur la grille, relies par des pistes en L ; chaque element a un seuil d'allumage
    juce::Random rnd (1234 + seed * 77);
    const int nComp = juce::jlimit (5, 11, (cols * rows) / 14);
    struct Comp { int cx, cy, kind; float th; };
    std::vector<Comp> comps;
    for (int k = 0; k < nComp; ++k)
    {
        Comp c { 1 + rnd.nextInt (juce::jmax (1, cols - 2)), 1 + rnd.nextInt (juce::jmax (1, rows - 2)), rnd.nextInt (6), (float) (k + 1) / (float) (nComp + 1) };
        comps.push_back (c);
    }
    std::sort (comps.begin(), comps.end(), [] (const Comp& a, const Comp& b) { return a.cx != b.cx ? a.cx < b.cx : a.cy < b.cy; });
    for (size_t k = 0; k < comps.size(); ++k) comps[k].th = (float) (k + 1) / (float) (comps.size() + 1);       // allumage de gauche a droite : le signal "traverse" le circuit
    auto lit = [&] (float th) { return juce::jlimit (0.f, 1.f, (glowV - th * 0.85f) / 0.18f); };
    const juce::Colour dim = juce::Colours::white.withAlpha (0.20f);
    for (size_t k = 0; k + 1 < comps.size(); ++k)                                      // pistes
    {
        const auto a = P (comps[k].cx, comps[k].cy), bb = P (comps[k + 1].cx, comps[k + 1].cy); const juce::Point<float> m (bb.x, a.y);
        juce::Path tr; tr.startNewSubPath (a); tr.lineTo (m); tr.lineTo (bb);
        const float L = lit (comps[k + 1].th);
        g.setColour (dim.withAlpha (0.16f)); g.strokePath (tr, juce::PathStrokeType (1.1f));
        if (L > 0.01f)
        {
            g.setColour (accent.withAlpha (0.20f * L)); g.strokePath (tr, juce::PathStrokeType (4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (accent.brighter (0.3f).withAlpha (0.75f * L)); g.strokePath (tr, juce::PathStrokeType (1.3f));
            const float d1 = a.getDistanceFrom (m), d2 = m.getDistanceFrom (bb), tot = d1 + d2;                   // impulsion qui court sur la piste
            float u = std::fmod (t * 0.55f + 0.31f * (float) k, 1.f) * tot;
            const auto pp = u < d1 ? juce::Point<float> (a.x + (m.x - a.x) * (d1 > 0 ? u / d1 : 0.f), a.y) : juce::Point<float> (bb.x, m.y + (bb.y - m.y) * (d2 > 0 ? (u - d1) / d2 : 0.f));
            g.setColour (accent.brighter (0.8f).withAlpha (0.9f * L)); g.fillEllipse (pp.x - 1.8f, pp.y - 1.8f, 3.6f, 3.6f);
        }
    }
    for (const auto& c : comps)                                                         // composants
    {
        const float L = lit (c.th);
        const auto p = P (c.cx, c.cy);
        const auto col = dim.interpolatedWith (accent.brighter (0.2f), L).withAlpha (0.28f + 0.67f * L);
        if (L > 0.01f) { g.setColour (accent.withAlpha (0.16f * L)); g.fillEllipse (p.x - 11.f, p.y - 11.f, 22.f, 22.f); }
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillEllipse (p.x - 1.f, p.y - 1.f, 2.f, 2.f);
        g.setColour (col);
        juce::Path q;
        switch (c.kind)
        {
            case 0: { const float x0 = p.x - 7.f; q.startNewSubPath (x0 - 3.f, p.y); q.lineTo (x0, p.y);                  // resistance
                      for (int z = 0; z < 6; ++z) q.lineTo (x0 + 2.4f * (float) (z + 1), p.y + ((z & 1) ? 3.f : -3.f));
                      q.lineTo (x0 + 17.f, p.y); break; }
            case 1: q.addLineSegment ({ p.x - 9.f, p.y, p.x - 2.f, p.y }, 0.f); q.addLineSegment ({ p.x - 2.f, p.y - 6.f, p.x - 2.f, p.y + 6.f }, 0.f);   // condensateur
                    q.addLineSegment ({ p.x + 2.f, p.y - 6.f, p.x + 2.f, p.y + 6.f }, 0.f); q.addLineSegment ({ p.x + 2.f, p.y, p.x + 9.f, p.y }, 0.f); break;
            case 2: q.addTriangle (p.x - 5.f, p.y - 5.f, p.x - 5.f, p.y + 5.f, p.x + 5.f, p.y); q.addLineSegment ({ p.x + 5.f, p.y - 5.f, p.x + 5.f, p.y + 5.f }, 0.f); break;   // diode
            case 3: { q.addRectangle (p.x - 8.f, p.y - 6.f, 16.f, 12.f);                                                  // circuit integre
                      for (int z = 0; z < 3; ++z) { q.addLineSegment ({ p.x - 8.f + 4.f * (float) z + 2.f, p.y - 9.f, p.x - 8.f + 4.f * (float) z + 2.f, p.y - 6.f }, 0.f);
                                                    q.addLineSegment ({ p.x - 8.f + 4.f * (float) z + 2.f, p.y + 6.f, p.x - 8.f + 4.f * (float) z + 2.f, p.y + 9.f }, 0.f); } break; }
            case 4: for (int z = 0; z < 3; ++z) q.addCentredArc (p.x - 6.f + 6.f * (float) z, p.y, 3.f, 3.f, 0.f, -1.5708f, 1.5708f, z == 0);   // bobine
                    break;
            default: q.addEllipse (p.x - 5.f, p.y - 5.f, 10.f, 10.f); q.addEllipse (p.x - 1.5f, p.y - 1.5f, 3.f, 3.f); break;           // lampe / voyant
        }
        g.strokePath (q, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

void ModuleUnit::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (1.f);
    const int si = baIndex (title);
    const auto& th = look::T(); const auto tone = baTone();
    const juce::Colour body = si < 0 ? C (tone.tint).interpolatedWith (juce::Colours::black, 0.72f)                   // modules neutres : teinte du theme assombrie
                                     : C (kBaBody[si]).interpolatedWith (C (tone.tint), tone.mix).withMultipliedSaturation (tone.sat).withMultipliedBrightness (tone.bright);
    const float rad = 9.f, bandH = 22.f;
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path rp; rp.addRoundedRectangle (b, rad); g.reduceClipRegion (rp);
        g.setGradientFill (juce::ColourGradient (body.brighter (0.22f), 0.f, b.getY(), body.darker (0.38f), 0.f, b.getBottom(), false)); g.fillRect (b);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.20f), b.getX(), b.getY() + bandH, juce::Colours::transparentWhite, b.getX() + b.getWidth() * 0.55f, b.getBottom(), false));
        g.fillRect (b.withTrimmedTop (bandH));
        const juce::Colour cream = C (tone.cream);
        if (modern::on)                                                                       // v30 (essai, proposition 16) : bandeau sombre, filet de la couleur du module
        {
            g.setGradientFill (juce::ColourGradient (body.darker (0.55f), 0.f, b.getY(), body.darker (0.75f), 0.f, b.getY() + bandH, false));
            g.fillRect (b.getX(), b.getY(), b.getWidth(), collapsed ? b.getHeight() : bandH);
        }
        else
        {
        g.setGradientFill (juce::ColourGradient (cream.brighter (0.1f), 0.f, b.getY(), cream.darker (0.14f), 0.f, b.getY() + bandH, false));
        g.fillRect (b.getX(), b.getY(), b.getWidth(), collapsed ? b.getHeight() : bandH);
        }
        if (! collapsed && si >= 0)                                                          // grand pictogramme du module, grave en filigrane sur la peinture
        {
            const float gh = juce::jmin (b.getHeight() - 52.f, 112.f), gw = gh * 1.25f;
            const juce::Rectangle<float> gr (b.getRight() - (float) jackStripWidth() - gw - 34.f, b.getY() + bandH + 14.f + (b.getHeight() - bandH - 14.f - gh) * 0.5f, gw, gh);
            baGlyph (g, si, gr.translated (1.5f, 2.f), juce::Colours::black.withAlpha (0.22f), 10.f);
            baGlyph (g, si, gr, juce::Colours::white.withAlpha (level ? 0.09f : 0.20f), 10.f);
            if (level) drawCircuit (g, animRect(), si, glow, animT, C (th.led).interpolatedWith (juce::Colour (0xffffd070), 0.4f));
        }
    }
    if (! collapsed)                                                                       // lisere chrome sous le bandeau
    {
        const float yy = b.getY() + bandH + 1.f;
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRect (b.getX() + 1.f, yy + 1.5f, b.getWidth() - 2.f, 2.f);
        if (modern::on) { g.setColour ((si >= 0 ? body.brighter (0.5f) : C (th.led)).withAlpha (0.9f)); g.fillRect (b.getX() + 1.f, yy - 1.f, b.getWidth() - 2.f, 2.f); }
        else {
        g.setGradientFill (juce::ColourGradient (C (th.metalHi), 0.f, yy - 1.5f, C (th.metalLo).brighter (0.3f), 0.f, yy + 2.f, false));
        g.fillRect (b.getX() + 1.f, yy - 1.5f, b.getWidth() - 2.f, 3.4f);
        }
    }
    const float cx = fixed ? 8.f : 26.f;
    baCrest (g, { cx, 0.f, 30.f, 34.f }, body.darker (0.3f), si, C (th.metalHi), C (th.metalLo).brighter (0.2f));
    const int tx = (int) cx + 36;
    const juce::Colour bandInk = modern::on ? look::print : juce::Colour (0xff22262a);
    g.setColour (bandInk);
    g.setFont (juce::Font (juce::FontOptions (13.5f, modern::on ? juce::Font::bold : (juce::Font::bold | juce::Font::italic))));
    g.drawText (title, tx, 3, getWidth() - tx - (fixed ? 12 : (isActive ? 98 : 62)) - (arrows() ? 52 : 0), 18, juce::Justification::centredLeft, false);
    if (arrows())                                                                         // v30 : changer l'ordre sans glisser
    {
        const float xa = (float) (getWidth() - (isActive ? 98 : 62) - 32);
        modern::drawChevron (g, { xa, 13.f }, true, bandInk.withAlpha (0.85f));
        modern::drawChevron (g, { xa + 22.f, 13.f }, false, bandInk.withAlpha (0.85f));
    }
    if (! fixed && isActive)                                                             // bouton d'activation (bypass), comme sur Serum 2
    {
        const bool on = isActive();
        const juce::Point<float> pc ((float) getWidth() - 74.f, 13.f);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillEllipse (pc.x - 9.f, pc.y - 8.f, 18.f, 18.f);
        g.setGradientFill (juce::ColourGradient (on ? C (th.led).brighter (0.7f) : juce::Colour (0xff6a6a70), pc.x, pc.y - 9.f, on ? C (th.led).darker (0.35f) : juce::Colour (0xff3a3a40), pc.x, pc.y + 9.f, false));
        g.fillEllipse (pc.x - 9.f, pc.y - 9.f, 18.f, 18.f);
        g.setColour (juce::Colours::black.withAlpha (0.7f)); g.drawEllipse (pc.x - 9.f, pc.y - 9.f, 18.f, 18.f, 1.1f);
        juce::Path pw; pw.addCentredArc (pc.x, pc.y + 0.5f, 4.6f, 4.6f, 0.f, 0.65f, 5.63f, true); pw.startNewSubPath (pc.x, pc.y - 5.5f); pw.lineTo (pc.x, pc.y);
        g.setColour (on ? juce::Colour (0xff2a1a04) : juce::Colour (0xffb8b8be)); g.strokePath (pw, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    if (! fixed)
    {
        g.setColour (bandInk.withAlpha (0.55f));                                          // poignee de deplacement
        for (int cx2 = 0; cx2 < 2; ++cx2) for (int cy = 0; cy < 3; ++cy)
            g.fillEllipse (7.f + (float) cx2 * 7.f, 6.f + (float) cy * 5.f, 3.f, 3.f);
        juce::Path tri;                                                                  // replier / deplier
        const float tx2 = (float) getWidth() - 46.f;
        if (collapsed) tri.addTriangle (tx2, 7.f, tx2, 19.f, tx2 + 10.f, 13.f);
        else           tri.addTriangle (tx2 - 1.f, 8.f, tx2 + 11.f, 8.f, tx2 + 5.f, 18.f);
        g.setColour (bandInk.withAlpha (0.85f));
        g.fillPath (tri);
        const float xx = (float) getWidth() - 20.f;                                      // retirer du rack
        g.setColour (look::cvRing.withAlpha (0.95f));
        g.drawLine (xx, 8.f, xx + 10.f, 18.f, 2.f);
        g.drawLine (xx + 10.f, 8.f, xx, 18.f, 2.f);
    }
    g.setColour (juce::Colours::black.withAlpha (0.55f)); g.drawRoundedRectangle (b.expanded (1.f), rad + 1.f, 1.4f);
    g.setGradientFill (juce::ColourGradient (C (th.metalHi), 0.f, b.getY(), C (th.metalLo).brighter (0.25f), 0.f, b.getBottom(), false)); g.drawRoundedRectangle (b, rad, 2.2f);
    if (! collapsed && ! jackSlots.empty())                                              // etiquettes des prises + filet de separation
    {
        const int x0 = getWidth() - 10 - jackCols * 58;
        g.setColour (look::print.withAlpha (0.3f));
        g.fillRect (x0 - 8, 32, 1, getHeight() - 42);
        g.setFont (font (8.f));
        for (const auto& s : jackSlots)
        {
            const bool cv = s.jack->kind == JackKind::CvIn || s.jack->kind == JackKind::CvOut;
            g.setColour (cv ? look::cvRing : look::print.withAlpha (0.9f));
            g.drawText (s.label, x0 + s.col * 58, 34 + s.row * 38 + 28, 58, 10, juce::Justification::centred, false);
        }
    }
}

void ModuleUnit::paintOverChildren (juce::Graphics& g)
{
    if (isActive && ! isActive() && ! collapsed)                                          // module contourne : face assombrie, titre intact
    {
        g.setColour (juce::Colours::black.withAlpha (0.46f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.f).withTrimmedTop (26.f), 6.f);
    }
}

void ModuleUnit::resized()
{
    for (auto* c : getChildren()) c->setVisible (! collapsed);
    if (collapsed) return;
    const int x0 = getWidth() - 10 - jackCols * 58;
    for (const auto& s : jackSlots)
        s.jack->setCentrePosition (x0 + s.col * 58 + 29, 34 + s.row * 38 + 14);
    if (layoutFn) layoutFn (getLocalBounds().withTrimmedTop (topTrim).withTrimmedBottom (4).withTrimmedLeft (10).withTrimmedRight (10 + jackStripWidth()));
}

void ModuleUnit::mouseDown (const juce::MouseEvent& e)
{
    pressed = regionAt (e.getPosition());
    if (pressed == Handle && rackView != nullptr) { grabOffset = e.y; rackView->dragStart (this, grabOffset); }
}

void ModuleUnit::mouseDrag (const juce::MouseEvent& e)
{
    if (pressed == Handle && rackView != nullptr) rackView->dragMove (this, e.getEventRelativeTo (rackView).y, grabOffset);
}

void ModuleUnit::mouseUp (const juce::MouseEvent& e)
{
    const auto region = regionAt (e.getPosition());
    if (pressed == Handle && rackView != nullptr) rackView->dragEnd (this);
    else if (pressed == Collapse && region == Collapse)
    {
        collapsed = ! collapsed;
        resized(); repaint();
        if (rackView != nullptr) rackView->relayout();
    }
    else if (pressed == Power && region == Power && onToggleActive) { onToggleActive(); repaint(); }
    else if (pressed == Remove && region == Remove && onRemove) onRemove();
    else if ((pressed == Up || pressed == Down) && region == pressed && rackView != nullptr) rackView->moveBy (this, pressed == Up ? -1 : 1);
    pressed = None;
}

void RackView::moveBy (ModuleUnit* u, int dir)
{
    auto it = std::find (order.begin(), order.end(), u);
    if (it == order.end() || u->node == kFoldNode) return;
    const int i = (int) (it - order.begin()), j = i + dir;
    if (j < 0 || j >= (int) order.size() || order[(size_t) j]->node == kFoldNode) return;
    std::swap (order[(size_t) i], order[(size_t) j]);
    layoutUnits (order);
    std::vector<int> nodes;
    for (auto* o : order) nodes.push_back (o->node);
    owner.rackChangedByUser (nodes);
}

// ================================================================ rack
void RackView::paint (juce::Graphics& g)
{
    if (order.empty())
    {
        g.setColour (look::print.withAlpha (0.7f));
        g.setFont (font (14.f));
        g.drawText (fr ("RACK VIDE - clique sur un module \xc3\xa0 gauche pour l'ajouter"), getLocalBounds().withHeight (80),
                    juce::Justification::centred, false);
    }
}

void RackView::setUnits (std::vector<ModuleUnit*> list)
{
    for (auto* c : getChildren()) c->setVisible (false);
    order = std::move (list);
    for (auto* u : order) u->setVisible (true);
    layoutUnits (order);
}

void RackView::layoutUnits (const std::vector<ModuleUnit*>& list, ModuleUnit* dragged, int draggedY)
{
    const int w = getWidth(), gap = 8;
    int y = 0;
    for (auto* u : list)
    {
        if (u != dragged) u->setBounds (0, y, w, u->currentHeight());
        y += u->currentHeight() + gap;
    }
    const int total = juce::jmax (y, 90);
    if (dragged != nullptr)
    {
        dragged->setBounds (0, juce::jlimit (0, juce::jmax (0, total - dragged->currentHeight()), draggedY), w, dragged->currentHeight());
        dragged->toFront (false);
    }
    if (getHeight() != total) setSize (w, total);
}

void OrageAudioProcessorEditor::layoutTiles()
{
    tilePos.assign (tiles.size(), 0);
    int pos = 0;
    for (int n : proc.engine.getRack())                                                    // d'abord les modules du rack, dans l'ordre du rack
        for (size_t i = 0; i < tiles.size(); ++i) if (kTileNodes[i] == n) tilePos[i] = pos++;
    for (size_t i = 0; i < tiles.size(); ++i) if (! proc.engine.inRack (kTileNodes[i])) tilePos[i] = pos++;   // puis les autres, dans l'ordre d'origine
    for (size_t i = 0; i < tiles.size(); ++i) tiles[i]->setBounds (8, 32 + tilePos[i] * 23, 124, 21);
#if ORAGE_SYNTH
    foldTile.setBounds (8, 32 + (int) tiles.size() * 23, 124, 21);
    foldTile.setToggleState (foldVisible(), juce::dontSendNotification);
#endif
}

bool OrageAudioProcessorEditor::foldVisible() const
{   // v30 : le module WAVEFOLDER s'affiche s'il a ete ajoute, s'il plie deja, ou si une modulation le pilote
#if ORAGE_SYNTH
    auto raw = [this] (const juce::String& id) { auto* p = proc.apvts.getRawParameterValue (id); return p != nullptr ? p->load() : 0.f; };
    if (raw ("s_foldShow") > 0.5f || raw ("s_fold") > 0.0005f) return true;
    for (int s = 1; s <= orage::kSlots; ++s)
    {
        const int d = juce::roundToInt (raw ("s_slot" + juce::String (s) + "Dst"));
        if ((d == orage::MdFold || d == orage::MdFoldSym) && juce::roundToInt (raw ("s_slot" + juce::String (s) + "Src")) > 0) return true;
    }
#endif
    return false;
}

void OrageAudioProcessorEditor::removeFold()
{
    for (auto* id : { "s_fold", "s_foldSym", "s_foldShow", "s_foldByp" })
        if (auto* q = proc.apvts.getParameter (id)) q->setValueNotifyingHost (q->getDefaultValue());
#if ORAGE_SYNTH
    auto setRaw = [this] (const juce::String& id, float v) { if (auto* q = proc.apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    for (int s = 1; s <= orage::kSlots; ++s)                                      // v30 : retirer le module coupe aussi les modulations qui le visent (sinon il revenait tout seul)
    {
        const juce::String pre ("s_slot" + juce::String (s));
        const int d = juce::roundToInt (proc.apvts.getRawParameterValue (pre + "Dst")->load());
        if (d == orage::MdFold || d == orage::MdFoldSym) { setRaw (pre + "Src", 0.f); setRaw (pre + "Dst", 0.f); setRaw (pre + "Amt", 0.f); }
    }
    if (juce::roundToInt (proc.apvts.getRawParameterValue ("s_env2Dst")->load()) == 5) setRaw ("s_env2Dst", 0.f);   // ENV 2 -> Wavefold
#endif
    refreshRack();
}

uint32_t OrageAudioProcessorEditor::rackHash() const
{
    uint32_t h = 0;
    for (auto& s : proc.engine.rackSlot) h = h * 31u + (uint32_t) (s.load() + 2);
    return h * 31u + (foldVisible() ? 7u : 3u);
}

void RackView::dragStart (ModuleUnit* u, int grab) { temp = order; dragU = u; dragGrab = grab; startTimerHz (60); }

void RackView::dragMove (ModuleUnit* u, int pointerY, int grab)
{
    std::vector<ModuleUnit*> others;
    for (auto* o : order) if (o != u) others.push_back (o);
    const int centre = pointerY - grab + u->currentHeight() / 2;
    int idx = 0, y = 0;
    for (auto* o : others) { const int h = o->currentHeight(); if (centre > y + h / 2) ++idx; y += h + 8; }
    temp = others;
    temp.insert (temp.begin() + idx, u);
    lastPointerY = pointerY; dragGrab = grab;
    layoutUnits (temp, u, pointerY - grab);
}

// pendant un deplacement : le rack defile tout seul quand on approche du haut ou du bas de la fenetre
void RackView::timerCallback()
{
    auto* vp = findParentComponentOfClass<juce::Viewport>();
    if (vp == nullptr || dragU == nullptr) return;
    const int top = vp->getViewPositionY(), vh = vp->getViewHeight(), zone = 64;
    const int rel = lastPointerY - top;
    int dy = 0;
    if (rel < zone)           dy = -(int) (2.f + (float) juce::jmin (zone * 2, zone - rel) * 0.25f);
    else if (rel > vh - zone) dy = (int) (2.f + (float) juce::jmin (zone * 2, rel - (vh - zone)) * 0.25f);
    if (dy == 0) return;
    const int ny = juce::jlimit (0, juce::jmax (0, getHeight() - vh), top + dy);
    if (ny == top) return;
    vp->setViewPosition (vp->getViewPositionX(), ny);
    dragMove (dragU, lastPointerY + (ny - top), dragGrab);
}

void RackView::dragEnd (ModuleUnit*)
{
    stopTimer(); dragU = nullptr;
    if (! temp.empty()) order = temp;
    temp.clear();
    layoutUnits (order);
    std::vector<int> nodes;
    for (auto* o : order) nodes.push_back (o->node);
    owner.rackChangedByUser (nodes);
}

// ================================================================ panneau lateral
void PlatePanel::paint (juce::Graphics& g)
{
    drawPlate (g, getLocalBounds().toFloat());
    auto head = [&] (const juce::String& t, int y)
    {
        g.setColour (look::print.withAlpha (0.95f));
        g.setFont (font (11.f));
        g.drawText (t, 12, y, getWidth() - 24, 16, juce::Justification::centredLeft, false);
        g.setColour (look::print.withAlpha (0.35f));
        g.fillRect (12, y + 19, getWidth() - 24, 1);
    };
    head (title, 5);
    for (const auto& s : subtitles) head (s.first, s.second);
}
void PlatePanel::paintOverChildren (juce::Graphics& g)
{
    g.setFont (font (8.f));
    g.setColour (look::print.withAlpha (0.9f));
    for (const auto& n : notes)
        g.drawText (std::get<0> (n), std::get<1> (n) - 30, std::get<2> (n), 60, 10, juce::Justification::centred, false);
    drawSpecks (g, getLocalBounds());
}

// ================================================================ boite de dialogue integree
OrageDialog::OrageDialog (juce::String t, juce::String m, bool askText, juce::String initialText, juce::String okText,
                          std::function<void (bool, const juce::String&)> callback)
    : titleText (std::move (t)), messageText (std::move (m)), hasText (askText), cb (std::move (callback))
{
    setWantsKeyboardFocus (true);
    okBtn.setButtonText (okText);
    cancelBtn.setButtonText ("ANNULER");
    okBtn.onClick = [this] { finish (true); };
    cancelBtn.onClick = [this] { finish (false); };
    addAndMakeVisible (okBtn);
    addAndMakeVisible (cancelBtn);
    if (hasText)
    {
        editor.setText (initialText, false);
        editor.setFont (font (16.f));
        editor.setSelectAllWhenFocused (true);
        editor.setIndents (8, 6);
        editor.onReturnKey = [this] { finish (true); };
        editor.onEscapeKey = [this] { finish (false); };
        addAndMakeVisible (editor);
    }
}

void OrageDialog::focus()
{
    if (hasText) editor.grabKeyboardFocus(); else grabKeyboardFocus();
}

bool OrageDialog::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey) { finish (false); return true; }
    if (k == juce::KeyPress::returnKey) { finish (true); return true; }
    return true;                                                      // modal : rien ne passe a travers
}

void OrageDialog::finish (bool ok)
{
    if (done) return;
    done = true;
    const auto text = editor.getText();
    setVisible (false);
    if (cb) cb (ok, text);
    if (onFinished) onFinished();
}

void OrageDialog::resized()
{
    const int w = 520, h = hasText ? 230 : 200;
    box = juce::Rectangle<int> (w, h).withCentre (getLocalBounds().getCentre());
    if (hasText) editor.setBounds (box.getX() + 28, box.getY() + 96, w - 56, 34);
    cancelBtn.setBounds (box.getRight() - 28 - 140 - 10 - 140, box.getBottom() - 28 - 34, 140, 34);
    okBtn.setBounds (box.getRight() - 28 - 140, box.getBottom() - 28 - 34, 140, 34);
}

void OrageDialog::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.62f));
    const auto b = box.toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRect (b.translated (4.f, 6.f));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1c1c1f), 0.f, b.getY(), juce::Colour (0xff0d0d0f), 0.f, b.getBottom(), false));
    g.fillRect (b);
    g.setColour (look::print.withAlpha (0.8f));
    g.drawRect (b, 1.6f);
    g.drawRect (b.reduced (6.f), 0.8f);
    for (auto p : { juce::Point<float> (b.getX() + 15.f, b.getY() + 15.f), { b.getRight() - 15.f, b.getY() + 15.f },
                    { b.getX() + 15.f, b.getBottom() - 15.f }, { b.getRight() - 15.f, b.getBottom() - 15.f } })
    {
        g.setColour (juce::Colour (0xff8a8a90)); g.fillEllipse (p.x - 4.f, p.y - 4.f, 8.f, 8.f);
        g.setColour (juce::Colour (0xff2a2a2d)); g.drawLine (p.x - 3.f, p.y - 1.f, p.x + 3.f, p.y + 1.f, 1.2f);
    }
    g.setColour (look::print);
    g.setFont (font (16.f));
    g.drawText (titleText, box.getX() + 32, box.getY() + 22, box.getWidth() - 64, 22, juce::Justification::centredLeft, false);
    g.setColour (juce::Colour (0xffc8281c));
    g.fillRect (box.getX() + 32, box.getY() + 48, 60, 3);
    g.setColour (look::print.withAlpha (0.9f));
    g.setFont (font (13.f, false));
    g.drawFittedText (messageText, box.getX() + 32, box.getY() + 60, box.getWidth() - 64, hasText ? 30 : 70, juce::Justification::topLeft, 3);
    drawSpecks (g, box);
}

// ================================================================ editeur
#if ORAGE_SYNTH
// ---------------------------------------------------------------- panneau SETTINGS : reglages globaux (jamais dans les presets)
namespace
{
struct SettingsPanel : public juce::Component
{
    static std::atomic<int>& uiStyle() { static std::atomic<int> v { 0 }; return v; }     // v30 : interface (preference de l'ordinateur, pas du projet)
    explicit SettingsPanel (OrageAudioProcessor& p) : proc (p)
    {
        struct Row { const char* title; const char* hint; juce::StringArray items; std::atomic<int>* v; };
        const Row rows[] {
            { "CONTROLLER", "Hydrasynth : its MIDI map (knobs, ARP...). Osmose CE : MPE on, bend +/-48, no knob map (slider = CC1, learn the pedals).",
              { "Hydrasynth", "Osmose CE" }, &p.controller },
            { "AUDIO QUALITY", "High Fidelity : oversampling x8 on filters, folder and drive. Heavier on CPU.",
              { "Performance  (filters x2)", "Quality  (filters x4)", "High Fidelity  (filters x8)" }, &p.quality },
            { "MIDI SMOOTHING", "Glides knob changes so a 7-bit controller does not zipper.",
              { "Off", "5 ms", "10 ms", "20 ms  (default)", "40 ms", "80 ms" }, &p.ccSmooth },
            { "AFTERTOUCH CURVE", "Shape of the pressure response.",
              { "Linear", "Exponential  (soft start)", "Logarithmic  (sensitive start)", "S-curve" }, &p.atCurve },
            { "AFTERTOUCH RESPONSE", "How fast the pressure follows your finger.",
              { "Instant", "Fast", "Medium  (default)", "Slow", "Slower", "Very slow" }, &p.atSpeed },
            { "VCO PHASE", "Free : like analog oscillators, each note starts at a different point of the cycle. Reset : every note starts the same (punchy, repeatable).",
              { "Free running  (analog, default)", "Reset on each note" }, &p.vcoPhase },
            { "VCO MODEL", "1978 : the real waves of a 1978 monophonic synth, measured note by note. Analog : slightly curved ramp, AC-coupled outputs. Clean : mathematically perfect waves.",
              { "Analog", "Clean digital", "1978  (default)" }, &p.vcoModel },
            { "HPF MODEL", "Rev 1 : gentle 6 dB/oct high-pass of a late-70s semi-modular, measured on hardware ; screams and self-oscillates at full PEAK. Classic : the 12 dB/oct high-pass of older projects.",
              { "Classic 12 dB/oct", "Rev 1  (default)" }, &p.hpfModel },

            { "MPE MODE", "On : each note has its own pressure, slide (CC74) and pitch bend (channel 1 = master). Hydrasynth and Osmose CE : MPE mode.",
              { "Off  (standard MIDI)", "On  (MPE, channels 2-16)" }, &p.mpeOn },
            { "MPE BEND RANGE", "Must match the keyboard (MPE default: 48 semitones).",
              { "+/- 2 semitones", "+/- 12 semitones", "+/- 24 semitones", "+/- 48 semitones  (MPE default)" }, &p.mpeBend },
            { "MIDI TAKEOVER", "When a hardware knob does not match the plugin knob.",
              { "Scale  (converges smoothly)", "Pickup  (waits to cross)", "Direct  (jumps)" }, &p.takeoverMode } };
        uiStyle().store (modern::on ? 1 : 0);
        for (const auto& r : rows)
        {
            auto lb = std::make_unique<juce::Label>(); lb->setText (r.title, juce::dontSendNotification);
            lb->setFont (juce::Font (juce::FontOptions (11.f, juce::Font::bold))); lb->setColour (juce::Label::textColourId, juce::Colour (0xffe8d9a8));
            auto hn = std::make_unique<juce::Label>(); hn->setText (r.hint, juce::dontSendNotification);
            hn->setFont (juce::Font (juce::FontOptions (9.5f))); hn->setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.55f));
            auto cb = std::make_unique<juce::ComboBox>(); cb->addItemList (r.items, 1);
            cb->setSelectedId (r.v->load() + 1, juce::dontSendNotification);
            auto* a = r.v; auto* c = cb.get();
            vals.push_back (a);
            cb->onChange = [this, a, c] { a->store (c->getSelectedId() - 1); if (a == &uiStyle()) { modern::on = a->load() == 1; modern::savePref (a->load()); return; } if (a == &proc.controller) { proc.applyControllerProfile (a->load()); refreshCombos(); } proc.settingChanged(); };
            addAndMakeVisible (*lb); addAndMakeVisible (*hn); addAndMakeVisible (*cb);
            labels.push_back (std::move (lb)); hints.push_back (std::move (hn)); combos.push_back (std::move (cb));
        }
        // assignations MIDI : par defaut la table du Hydrasynth ; on peut tout vider (autre controleur) puis apprendre ses propres CC (clic droit sur un potard)
        midiTitle.setText ("MIDI ASSIGNMENTS", juce::dontSendNotification);
        midiTitle.setFont (juce::Font (juce::FontOptions (11.f, juce::Font::bold))); midiTitle.setColour (juce::Label::textColourId, juce::Colour (0xffe8d9a8));
        midiHint.setText ("Default: Hydrasynth map (see CONTROLLER above). Clear all to use another controller, then right-click a knob > Assign MIDI.", juce::dontSendNotification);
        midiHint.setFont (juce::Font (juce::FontOptions (9.5f))); midiHint.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.55f));
        clearBtn.setButtonText ("CLEAR ALL ASSIGNMENTS"); hydraBtn.setButtonText ("RESTORE HYDRASYNTH MAP");
        clearBtn.onClick = [this] { proc.clearAllMidiAssign(); };
        hydraBtn.onClick = [this] { proc.applyControllerProfile (0); refreshCombos(); };
        addAndMakeVisible (midiTitle); addAndMakeVisible (midiHint); addAndMakeVisible (clearBtn); addAndMakeVisible (hydraBtn);
        setSize (420, 24 + (int) combos.size() * 58 + 78);
    }
    void refreshCombos() { for (size_t k = 0; k < combos.size(); ++k) combos[k]->setSelectedId (vals[k]->load() + 1, juce::dontSendNotification); }
    bool wide() const { return getWidth() >= 760; }
    void paint (juce::Graphics& g) override
    {
        if (! wide()) { g.fillAll (juce::Colour (0xff1a1713)); return; }
        g.setColour (juce::Colour (0xffe8d9a8)); g.setFont (juce::Font (juce::FontOptions (12.f, juce::Font::bold)));
        const int cw = (getWidth() - 30) / 2;
        g.drawText ("SOUND  &  INTERFACE", 0, 4, cw, 16, juce::Justification::centredLeft, false);
        g.drawText ("KEYBOARD  &  MIDI", cw + 30, 4, cw, 16, juce::Justification::centredLeft, false);
        g.setColour (juce::Colours::white.withAlpha (0.12f)); g.fillRect (cw + 14, 4, 1, getHeight() - 8);
    }
    void resized() override
    {
        if (wide())                                                            // v30 : fenetre en deux colonnes
        {
            const int cw = (getWidth() - 30) / 2;
            static const int left[] { 1, 5, 6, 7 }, right[] { 0, 2, 3, 4, 8, 9, 10 };
            const bool help = ! modern::on;                                        // v30 : textes d'aide retires en nouvelle interface (trop petits)
            const int step = help ? 64 : 46;
            for (auto& h : hints) h->setVisible (help);
            midiHint.setVisible (help);
            auto place = [&] (int k, int x, int y) { labels[(size_t) k]->setBounds (x, y + 2, 150, 18); combos[(size_t) k]->setBounds (x + 158, y - 2, cw - 158, 26); hints[(size_t) k]->setBounds (x, y + 24, cw, 28); hints[(size_t) k]->setJustificationType (juce::Justification::topLeft); };
            int y = 34; for (int k : left) if (k < (int) combos.size()) { place (k, 0, y); y += step; }
            midiTitle.setBounds (0, y + 6, 200, 16); midiHint.setBounds (0, y + 24, cw, 28);
            clearBtn.setBounds (0, y + (help ? 50 : 30), (cw - 8) / 2, 26); hydraBtn.setBounds ((cw - 8) / 2 + 8, y + (help ? 50 : 30), cw - (cw - 8) / 2 - 8, 26);
            y = 34; for (int k : right) if (k < (int) combos.size()) { place (k, cw + 30, y); y += step; }
            return;
        }
        int y = 12;
        for (size_t k = 0; k < combos.size(); ++k)
        {
            labels[k]->setBounds (12, y, 150, 16); combos[k]->setBounds (170, y - 2, getWidth() - 182, 24);
            hints[k]->setBounds (12, y + 22, getWidth() - 24, 14); y += 58;
        }
        midiTitle.setBounds (12, y, 200, 16); midiHint.setBounds (12, y + 18, getWidth() - 24, 14);
        clearBtn.setBounds (12, y + 40, (getWidth() - 32) / 2, 24); hydraBtn.setBounds (20 + (getWidth() - 32) / 2, y + 40, (getWidth() - 32) / 2, 24);
    }
    OrageAudioProcessor& proc;
    std::vector<std::unique_ptr<juce::Label>> labels, hints;
    std::vector<std::unique_ptr<juce::ComboBox>> combos; std::vector<std::atomic<int>*> vals;
    juce::Label midiTitle, midiHint; juce::TextButton clearBtn, hydraBtn;
};

// v30 (nouvelle interface) : SETTINGS devient une vraie fenetre, au milieu du plugin : plaque, titre, deux colonnes, bouton de fermeture
struct SettingsWindow : public juce::Component
{
    SettingsWindow (OrageAudioProcessor& p, std::function<void()> close) : panel (p), onClose (std::move (close))
    {
        setWantsKeyboardFocus (true);
        addAndMakeVisible (panel);
        closeBtn.setButtonText ("CLOSE");
        closeBtn.onClick = [this] { if (onClose) onClose(); };
        addAndMakeVisible (closeBtn);
    }
    juce::Rectangle<int> box() const { return getLocalBounds().withSizeKeepingCentre (920, 540); }
    void resized() override
    {
        const auto b = box();
        panel.setBounds (b.reduced (22, 0).withTrimmedTop (52).withTrimmedBottom (14));
        closeBtn.setBounds (b.getRight() - 112, b.getY() + 12, 92, 26);
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.62f));
        const auto b = box().toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (b.translated (0.f, 5.f).expanded (3.f), 12.f);
        drawPlate (g, b);
        g.setColour (look::print); g.setFont (font (16.f));
        g.drawText ("SETTINGS", (int) b.getX() + 24, (int) b.getY() + 12, 300, 26, juce::Justification::centredLeft, false);
        g.setColour (look::print.withAlpha (0.55f)); g.setFont (font (10.f, false));
        g.drawText ("saved on this computer  -  the sound of your presets is not changed", (int) b.getX() + 130, (int) b.getY() + 12, 420, 26, juce::Justification::centredLeft, false);
        g.setColour (juce::Colour (look::T().trim).withAlpha (0.6f)); g.fillRect (b.getX() + 22.f, b.getY() + 44.f, b.getWidth() - 44.f, 1.f);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (! box().contains (e.getPosition()) && onClose) onClose(); }      // clic a cote : on ferme
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey && onClose) { onClose(); return true; } return false; }
    SettingsPanel panel;
    juce::TextButton closeBtn;
    std::function<void()> onClose;
};

// v30 (nouvelle interface) : SETTINGS en onglet : une plaque comme les autres pages, le panneau en deux colonnes, sans textes d'aide
struct SettingsPage : public juce::Component
{
    explicit SettingsPage (OrageAudioProcessor& p) : unit (nullptr, -1, "SETTINGS", 100, true), panel (p)
    {
        addAndMakeVisible (unit);
        unit.addAndMakeVisible (panel);
        unit.layoutFn = [this] (juce::Rectangle<int> r) { panel.setBounds (r.reduced (14, 6)); };
    }
    void resized() override
    {
        paintFacade (tex, getWidth(), getHeight(), false);
        unit.fullHeight = getHeight() - 8;
        unit.setBounds (10, 0, getWidth() - 20, getHeight() - 8);
    }
    void paint (juce::Graphics& g) override { g.drawImageAt (tex, 0, 0); }
    juce::Image tex;
    ModuleUnit unit;
    SettingsPanel panel;
};
}
std::unique_ptr<juce::Component> makeSettingsPage (OrageAudioProcessor& p) { return std::make_unique<SettingsPage> (p); }
namespace {
}
#endif

OrageAudioProcessorEditor::OrageAudioProcessorEditor (OrageAudioProcessor& p, juce::String title, juce::String subtitle)
    : AudioProcessorEditor (&p), proc (p), titleText (std::move (title)), subText (std::move (subtitle)), patchBay (p)
{
    setLookAndFeel (&laf);
    look::applyTheme (loadThemePref());
    OrageLookAndFeel::refreshAll();
#if ORAGE_SYNTH
    modern::on = true;                                                          // v30 : la nouvelle interface est definitive (l'ancienne est retiree)
#endif
    shownModern = modern::on;
    rackView.getProperties().set ("modernZone", true);
    side.getProperties().set ("modernZone", true);

    {
        const auto f = scopeFile();
        if (f.existsAsFile()) { juce::StringArray t; t.addTokens (f.loadFileAsString().trim(), ",", ""); if (t.size() >= 3) { scopeAuto = t[0].getIntValue() != 0; scopeTrimDb = t[1].getFloatValue(); scopeManualDb = t[2].getFloatValue(); } }
    }
    addAndMakeVisible (themeBtn);
    themeBtn.onClick = [this] { cycleTheme(); };
    addAndMakeVisible (prevBtn); addAndMakeVisible (nameBtn); addAndMakeVisible (nextBtn); addAndMakeVisible (saveBtn);
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (1); };
    nameBtn.onClick = [this] { presetMenu(); };
    saveBtn.onClick = [this] { saveDialog(); };
    nameBtn.setButtonText (proc.presetName);

    viewport.setViewedComponent (&rackView, false);
    viewport.setScrollBarsShown (true, false);
    viewport.setScrollBarThickness (10);
    addAndMakeVisible (viewport);
    addAndMakeVisible (side);
    addAndMakeVisible (patchPanel);

    buildUnits();

    addAndMakeVisible (cablesBtn);                                  // le calque des cables passe par-dessus tout
    cablesBtn.setButtonText ("CABLES");
    cablesBtn.setToggleState (true, juce::dontSendNotification);
    cablesBtn.onClick = [this] { patchBay.cablesVisible = cablesBtn.getToggleState(); patchBay.repaint(); };
#if ORAGE_SYNTH
    addAndMakeVisible (midiMon);                                    // moniteur : dernier message MIDI recu + position de la molette
    midiMon.setFont (juce::Font (juce::FontOptions (11.f, juce::Font::bold))); midiMon.setColour (juce::Label::textColourId, juce::Colour (0xffe8d9a8)); midiMon.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (midiBtn);                                    // montre / cache les etiquettes CC des potards assignes
    midiBtn.setButtonText ("MIDI");
    {
        const auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Foudre Audio").getChildFile ("midishow.txt");
        look::showMidi = f.existsAsFile() && f.loadFileAsString().trim().getIntValue() != 0;
    }
    midiBtn.setToggleState (look::showMidi, juce::dontSendNotification);
    midiBtn.onClick = [this]
    {
        look::showMidi = midiBtn.getToggleState();
        const auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Foudre Audio").getChildFile ("midishow.txt");
        f.getParentDirectory().createDirectory(); f.replaceWithText (look::showMidi ? "1" : "0");
    };
    addAndMakeVisible (settingsBtn);
    settingsBtn.setButtonText ("SETTINGS");
    settingsBtn.onClick = [this]
    {
        if (modern::on && onSettingsTab) { onSettingsTab(); return; }              // v30 : SETTINGS est un onglet
        if (modern::on && dialogHost != nullptr)                                   // v30 : vraie fenetre au milieu du plugin
        {
            juce::Component::SafePointer<OrageAudioProcessorEditor> sp (this);
            auto w = std::make_unique<SettingsWindow> (proc, [sp] { juce::MessageManager::callAsync ([sp] { if (sp != nullptr) sp->settingsWin.reset(); }); });
            w->setBounds (dialogHost->getLocalBounds());
            dialogHost->addAndMakeVisible (*w);
            w->grabKeyboardFocus();
            settingsWin = std::move (w);
            return;
        }
        juce::CallOutBox::launchAsynchronously (std::make_unique<SettingsPanel> (proc), settingsBtn.getScreenBounds(), getTopLevelComponent());
    };
#endif
    {   // tiroirs (v24) : la patchbay est cachee par defaut (le rack joue en simple chaine) ; elle s'ouvre d'elle-meme si le projet a des cables
        const int dv = loadDrawerPref(); stripOpen = (dv & 2) != 0;
        lastCables = proc.engine.cableCount(); patchOpen = lastCables > 0;
        if (std::getenv ("FOUDRE_PATCH") != nullptr) patchOpen = true;                                  // banc d'essai (capture de la patchbay) ; jamais defini dans un DAW
        addAndMakeVisible (patchToggle); addAndMakeVisible (stripToggle);
        patchToggle.onClick = [this] { patchOpen = ! patchOpen; updateDrawers(); };
        stripToggle.onClick = [this] { stripOpen = ! stripOpen; updateDrawers(); };
        patchToggle.setTooltip ("Montrer / cacher la patchbay (cables entre les modules). Sans cable, le rack joue les modules dans l'ordre.");
        stripToggle.setTooltip ("Replier / deplier les LFO, S&H et suiveur d'enveloppe");
    }
    if (kPatchbay) addAndMakeVisible (patchBay);
    else
    {   // v30 : Orage joue le rack en simple chaine ; la modulation des effets passe par la matrice
        patchOpen = false; stripOpen = false;
        patchToggle.setVisible (false); stripToggle.setVisible (false);
    }

    setSize (1440, kFxH);
    refreshRack();
    startTimerHz (30);
#if ORAGE_SYNTH
    if (std::getenv ("FOUDRE_SETTINGS") != nullptr) juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<OrageAudioProcessorEditor> (this)] { if (sp != nullptr && sp->settingsBtn.onClick) sp->settingsBtn.onClick(); });   // banc d'essai (capture de SETTINGS) ; jamais defini dans un DAW
#endif
}

OrageAudioProcessorEditor::~OrageAudioProcessorEditor() { stopTimer(); setLookAndFeel (nullptr); }

KnobUnit* OrageAudioProcessorEditor::mk (juce::Component& parent, const char* id, const juce::String& text,
                                         const char* lo, const char* hi, int cv)
{
    knobs.push_back (std::make_unique<KnobUnit> (proc.apvts, id, text, lo, hi, cv));
    auto* k = knobs.back().get();
    knobById[id] = k;
    parent.addAndMakeVisible (*k);
    return k;
}

ModuleUnit* OrageAudioProcessorEditor::newUnit (int node, const juce::String& title, int height, bool fixed)
{
    if (fixed)
    {
        stripUnits.push_back (std::make_unique<ModuleUnit> (nullptr, node, title, height, true));
        stripUnits.back()->topTrim = 33;
        addAndMakeVisible (*stripUnits.back());
        return stripUnits.back().get();
    }
    auto u = std::make_unique<ModuleUnit> (&rackView, node, title, height, false);
    auto* raw = u.get();
    raw->topTrim = 33;
    u->onRemove = [this, node] { proc.engine.removeFromRack (node); refreshRack(); };
    u->isActive = [this, node] { return (proc.engine.bypassMask.load() & (1u << node)) == 0; };
    u->level = [this, node] { return proc.engine.nodeLvl[node].load (std::memory_order_relaxed); };
    u->onToggleActive = [this, node]                                         // v26 : ON / OFF = vrai A/B, les reglages sont conserves (comme Zephyr)
    {
        proc.engine.bypassMask.fetch_xor (1u << node); lastBypass = proc.engine.bypassMask.load();
    };
    rackView.addChildComponent (*raw);
    rackUnits[node] = std::move (u);
    return raw;
}

void OrageAudioProcessorEditor::buildUnits()
{
    constexpr int kModH = 158, kCell = 108;
    auto addSelector = [this] (juce::Component& parent, const char* id, const juce::StringArray& names)
    {
        auto sel = std::make_unique<SegmentSelector> (proc.apvts, id, names);
        auto* r = sel.get();
        parent.addAndMakeVisible (*r);
        owned.push_back (std::move (sel));
        return r;
    };
    auto addSync = [this] (juce::Component& parent, const char* id, KnobUnit* rate)
    {
        auto cb = std::make_unique<juce::ComboBox>();
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
            cb->addItemList (choice->choices, 1);
        cb->setScrollWheelEnabled (false);
        parent.addAndMakeVisible (*cb);
        comboAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, *cb));
        auto* r = cb.get();
        combos.push_back (std::move (cb));
        syncLinks.push_back ({ r, rate, true });
        return r;
    };
    auto addToggle = [this] (juce::Component& parent, const char* id, const char* label)
    {
        auto b = std::make_unique<LedToggle>();
        b->setButtonText (label);
        parent.addAndMakeVisible (*b);
        buttonAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, id, *b));
        auto* r = b.get();
        owned.push_back (std::move (b));
        return r;
    };
    auto place = [] (juce::Rectangle<int> r, std::vector<KnobUnit*> ks, int x0, int cellW)
    {
        cellW = juce::jmin (cellW, (r.getWidth() - x0) / juce::jmax (1, (int) ks.size()));     // jamais plus large que le module
        int x = r.getX() + x0;
        const int kh = juce::jmin (r.getHeight(), cellW + 22), y = r.getY() + (r.getHeight() - kh) / 2;
        for (auto* k : ks) { k->setBounds (x, y, cellW, kh); x += cellW; }
    };

    // ---------------- modules du rack
    {   // GATE
        auto* u = newUnit (NGate, "NOISE GATE", kModH, false);
        auto* a = mk (*u, "gateThresh", "THRESHOLD");
        auto* b = mk (*u, "gateRel", "RELEASE");
        auto* c = mk (*u, "gateRange", "RANGE");
        auto lamp = std::make_unique<LedLamp> ("OPEN");
        gateLamp = lamp.get();
        u->addAndMakeVisible (*lamp);
        owned.push_back (std::move (lamp));
        auto* lp = gateLamp;
        u->layoutFn = [=] (juce::Rectangle<int> r) { place (r, { a, b, c }, 0, kCell); lp->setBounds (r.getX() + 3 * kCell + 20, r.getCentreY() - 24, 56, 44); };
    }
    {   // OCTAVER
        auto* u = newUnit (NOct, "OCTAVER", kModH, false);
        auto* sel = addSelector (*u, "octMode", juce::StringArray { "OFF", "DOWN", "UP", "BOTH" });
        auto* dose = mk (*u, "octAmt", "DOSE");
        u->layoutFn = [=] (juce::Rectangle<int> r) { sel->setBounds (r.getX(), r.getCentreY() - 18, 280, 36); dose->setBounds (r.getX() + 300, r.getY() + 2, kCell, r.getHeight() - 4); };
    }
    {   // DISTORSION
        auto* u = newUnit (NDist, "DISTORSION", kModH, false);
        juce::StringArray mats; mats.add ("GERMANIUM"); mats.add ("LAMPE"); mats.add (fr ("X" "\xc3\x89" "NON"));
        auto* sel = addSelector (*u, "material", mats);
        auto* a = mk (*u, "power", "PUISSANCE", "0", "10", CvDrive);
        auto* b = mk (*u, "clip", fr ("\xc3\x89" "CR" "\xc3\x8a" "TAGE"), "0", "10", CvClip);
        auto* c = mk (*u, "unc", "INCERTITUDE", "0", "10", CvUnc);
        auto* d = mk (*u, "lightning", "FOUDRE");
        u->layoutFn = [=] (juce::Rectangle<int> r) { sel->setBounds (r.getX(), r.getCentreY() - 18, 270, 36); place (r, { a, b, c, d }, 290, kCell - 8); };
    }
    {   // COLOR
        auto* u = newUnit (NColor, "COLOR", kModH, false);
        auto* a = mk (*u, "low", "LOW", "-12", "+12"); auto* b = mk (*u, "mid", "MID", "-12", "+12"); auto* c = mk (*u, "high", "HI", "-12", "+12");
        u->layoutFn = [=] (juce::Rectangle<int> r) { place (r, { a, b, c }, 0, kCell); };
    }
    {   // FILTER
        auto* u = newUnit (NFilter, "FILTER  HPF > LPF", kModH, false);
        auto* a = mk (*u, "hpf", "HPF CUTOFF", "0", "10", CvHpf);   auto* b = mk (*u, "hpfPeak", "PEAK", "0", "10", CvPeak);
        auto* c = mk (*u, "lpf", "LPF CUTOFF", "0", "10", CvLpf);   auto* d = mk (*u, "lpfPeak", "PEAK", "0", "10", CvPeak);
        u->layoutFn = [=] (juce::Rectangle<int> r) { place (r, { a, b, c, d }, 0, kCell); };
    }
    {   // DESTROY MACHINE
        auto* u = newUnit (NDestroy, "DESTROY MACHINE", kModH, false);
        auto* a = mk (*u, "destroy", "AMOUNT", "0", "10", CvDestroy);
        auto* b = mk (*u, "dRate", "RATE", "0", "10", CvDRate);
        auto* c = mk (*u, "dGrain", "GRAIN");
        auto* sync = addSync (*u, "dSync", b);
        static const struct { const char* id; const char* label; } t[] = {
            { "dStutter", "STUTTER" }, { "dReverse", "REVERSE" }, { "dTape", "TAPE STOP" },
            { "dShred", "SHRED" }, { "dDrop", "DROPOUT" }, { "dBuzz", "BUZZ 50Hz" } };
        std::vector<LedToggle*> tg;
        for (const auto& x : t) tg.push_back (addToggle (*u, x.id, x.label));
        u->layoutFn = [=] (juce::Rectangle<int> r)
        {
            place (r, { a, b, c }, 0, kCell - 12);
            sync->setBounds (r.getX() + 330, r.getCentreY() - 13, 110, 26);
            for (size_t i = 0; i < tg.size(); ++i) tg[i]->setBounds (r.getX() + 456 + (int) (i % 3) * 124, r.getY() + 14 + (int) (i / 3) * 44, 120, 36);
        };
    }
    {   // COMP : type, amount, threshold, attack, vumeter
        auto* u = newUnit (NComp, "TUBE COMP", kModH, false);
        auto* sel = addSelector (*u, "compType", juce::StringArray { "OFF", "EAR 660", "FAIRCHILD" });
        auto* a = mk (*u, "compAmt", "COMP");
        auto* b = mk (*u, "compThresh", "THRESHOLD");
        auto* c = mk (*u, "compAtt", "ATTACK");
        auto meter = std::make_unique<VuMeter>();
        vu = meter.get();
        u->addAndMakeVisible (*meter);
        owned.push_back (std::move (meter));
        auto* mp = vu;
        u->layoutFn = [=] (juce::Rectangle<int> r)
        {
            sel->setBounds (r.getX(), r.getCentreY() - 18, 230, 36);
            place (r, { a, b, c }, 244, 90);
            mp->setBounds (r.getX() + 530, r.getY() + 2, 170, r.getHeight() - 4);
        };
    }
    {   // SPRING
        auto* u = newUnit (NSpring, "SPRING REVERB", kModH, false);
        auto* a = mk (*u, "springMix", "MIX", "0", "10", CvSpring); auto* b = mk (*u, "springDecay", "DECAY"); auto* c = mk (*u, "springDrip", "DRIP");
        u->layoutFn = [=] (juce::Rectangle<int> r) { place (r, { a, b, c }, 0, kCell); };
    }

    {   // STUTTER : repetition rythmique de l'audio (tous les parametres sont pilotables depuis les pistes du sequenceur)
        auto* u = newUnit (NStut, "STUTTER / BEAT REPEAT", kModH, false);
        auto* mode = addSelector (*u, "stutMode", juce::StringArray { "BEAT REPEAT", "REVERSE", "GATE", "OFFBEAT" });
        auto* div  = addSelector (*u, "stutDiv", juce::StringArray { "1 BAR", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64" });
        auto* feel = addSelector (*u, "stutFeel", juce::StringArray { "STRAIGHT", "TRIPLET", "DOTTED" });
        auto* len = mk (*u, "stutLen", "LENGTH", "0", "10", CvStutLen); auto* dec = mk (*u, "stutDecay", "DECAY", "0", "10", CvStutDecay); auto* pit = mk (*u, "stutPitch", "PITCH", "-12", "+12", CvStutPitch); auto* mx = mk (*u, "stutMix", "MIX", "0", "10", CvStutMix);
        auto* eng = addToggle (*u, "stutOn", "ENGAGE");
        u->layoutFn = [=] (juce::Rectangle<int> r)
        {
            const int sh = juce::jmin (30, (r.getHeight() - 8) / 3), gap = (r.getHeight() - 3 * sh) / 4;
            mode->setBounds (r.getX(), r.getY() + gap, 340, sh);
            div->setBounds  (r.getX(), r.getY() + 2 * gap + sh, 340, sh);
            feel->setBounds (r.getX(), r.getY() + 3 * gap + 2 * sh, 340, sh);
            place (r, { len, dec, pit, mx }, 356, 92);
            eng->setBounds (r.getX() + 356 + 4 * 92 + 14, r.getCentreY() - 17, 110, 34);
        };
    }

    {   // BBD DELAY
        auto* u = newUnit (NBbd, "BBD DELAY", kModH, false);
        auto* a = mk (*u, "bbdTime", "TIME"); auto* b = mk (*u, "bbdFb", "FEEDBACK"); auto* c = mk (*u, "bbdTone", "TONE");
        auto* d = mk (*u, "bbdMod", "WOBBLE"); auto* e = mk (*u, "bbdMix", "MIX");
        auto* sync = addSync (*u, "bbdSync", a);
        auto* ping = addToggle (*u, "bbdPing", "PING-PONG");
        u->layoutFn = [=] (juce::Rectangle<int> r)
        {
            place (r, { a, b, c, d, e }, 0, kCell - 14);
            sync->setBounds (r.getX() + 5 * (kCell - 14) + 20, r.getCentreY() - 40, 120, 26);
            ping->setBounds (r.getX() + 5 * (kCell - 14) + 20, r.getCentreY() + 4, 120, 34);
        };
    }

    {   // PLATE REVERB
        auto* u = newUnit (NVerb, "PLATE REVERB + SHIMMER", kModH, false);
        auto* a = mk (*u, "revMix", "MIX"); auto* b = mk (*u, "revSize", "SIZE"); auto* c = mk (*u, "revDecay", "DECAY");
        auto* d = mk (*u, "revPre", "PRE-DELAY"); auto* e = mk (*u, "revDamp", "DAMPING"); auto* f = mk (*u, "revMod", "MOTION");
        auto* g2 = mk (*u, "revWidth", "WIDTH"); auto* sh = mk (*u, "revShimmer", "SHIMMER"); auto* lc = mk (*u, "revLowCut", "LOW CUT");
        auto* frz = addToggle (*u, "revFreeze", "FREEZE");
        u->layoutFn = [=] (juce::Rectangle<int> r)
        {
            place (r, { a, b, c, d, e, f, g2, sh, lc }, 0, 76);
            frz->setBounds (r.getX() + 9 * 76 + 14, r.getCentreY() - 17, 110, 34);
        };
    }

#if ORAGE_SYNTH
    {   // v30 : WAVEFOLDER (sorti de la page SYNTH) : il plie toujours chaque note avant le filtre ; il s'affiche en tete du rack quand il sert
        auto* u = newUnit (kFoldNode, "WAVEFOLDER  -  PER VOICE, BEFORE FILTER", kModH, false);
        auto* a = mk (*u, "s_fold", "FOLD"); auto* b = mk (*u, "s_foldSym", "SYMMETRY", "-", "+");
        u->layoutFn = [=] (juce::Rectangle<int> r) { place (r, { a, b }, 0, kCell); };
        u->level = {};
        u->isActive = [this] { return proc.apvts.getRawParameterValue ("s_foldByp")->load() < 0.5f; };
        u->onToggleActive = [this] { if (auto* q = proc.apvts.getParameter ("s_foldByp")) q->setValueNotifyingHost (q->getValue() > 0.5f ? 0.f : 1.f); };
        u->onRemove = [this] { removeFold(); };
    }
#endif
    {   // TAPE (v25) : magnetophone cale sur un Philips D6410 (Foudre-Core). Les projets d'avant gardent l'ancien CASSETTE dans le meme emplacement.
        auto* u = newUnit (NTape, "TAPE", kModH, false);
        auto* a = mk (*u, "tapeWow", "WOW"); auto* b = mk (*u, "tapeFlutter", "FLUTTER"); auto* c = mk (*u, "tapeSat", "SATURATE");
        auto* d = mk (*u, "tapeAge", "AGE"); auto* e = mk (*u, "tapeHiss", "HISS"); auto* f = mk (*u, "tapeCrunch", "CRUNCH"); auto* m = mk (*u, "tapeMix", "MIX");
        auto* t1 = mk (*u, "tpDrive", "DRIVE"); auto* t2 = mk (*u, "tpAlc", "ALC"); auto* t3 = mk (*u, "tpColor", "COLOR"); auto* t4 = mk (*u, "tpWow", "WOW");
        auto* t5 = mk (*u, "tpFlutter", "FLUTTER"); auto* t6 = mk (*u, "tpHiss", "HISS"); auto* t7 = mk (*u, "tpHum", "HUM"); auto* t8 = mk (*u, "tpMix", "MIX");
        auto* mono = addToggle (*u, "tpMono", "MONO");
        auto* up = new juce::TextButton ("-> TAPE"); { std::unique_ptr<juce::Component> o (up); u->addAndMakeVisible (*up); ownedExtra.push_back (std::move (o)); }
        up->setTooltip ("Old project : this slot still runs the old CASSETTE. Click to switch to the new TAPE module (the sound changes).");
        up->onClick = [this] { if (auto* q = proc.apvts.getParameter ("tapeModel")) q->setValueNotifyingHost (1.f); };
        t1->slider.setTooltip ("DRIVE : level sent to the tape. 50 % = the reference deck (clean pass), 100 % = saturated pass");
        t2->slider.setTooltip ("ALC : automatic level control of the recorder (fast attack, slow release)");
        t3->slider.setTooltip ("COLOR : the reference deck's sound : less bass, a treble bump around 8 kHz, nothing above 12 kHz");
        t4->slider.setTooltip ("WOW : slow pitch drift. 50 % = reference deck, more = seasick tape");
        t5->slider.setTooltip ("FLUTTER : fast tremble of the capstan. 50 % = reference deck");
        t6->slider.setTooltip ("HISS : tape hiss. 100 % = the real hiss of the reference deck; the first notches stay subtle");
        t7->slider.setTooltip ("HUM : 50 Hz mains hum. 10 % = reference deck");
        tapeUnit = u;
        u->layoutFn = [=] (juce::Rectangle<int> r)
        {
            const bool neuf = juce::roundToInt (proc.apvts.getRawParameterValue ("tapeModel")->load()) == 1;
            for (auto* k : { a, b, c, d, e, f, m }) k->setVisible (! neuf);
            for (auto* k : { t1, t2, t3, t4, t5, t6, t7, t8 }) k->setVisible (neuf);
            mono->setVisible (neuf); up->setVisible (! neuf);
            if (neuf)
            {
                place (r, { t1, t2, t3, t4, t5, t6, t7, t8 }, 0, 76);
                mono->setBounds (r.getX() + 8 * 76 + 14, r.getCentreY() - 17, 90, 34);
            }
            else
            {
                place (r, { a, b, c, d, e, f, m }, 0, 86);
                up->setBounds (r.getX() + 7 * 86 + 14, r.getCentreY() - 15, 100, 30);
            }
        };
    }

    // ---------------- bandeau de modulation (fixe) : sources CV a droite de chaque module
    auto strip = [&] (const char* title, const char* prefix, int srcIdx, bool hasSync)
    {
        auto* u = newUnit (-1, title, 172, true);
        const juce::String pre (prefix);
        auto* rate  = mk (*u, (pre + "Rate").toRawUTF8(), "RATE");
        auto* shape = mk (*u, (pre + (pre == "sh" ? "Slew" : "Shape")).toRawUTF8(), pre == "sh" ? "SLEW" : "SHAPE", pre == "sh" ? "0" : "SIN", pre == "sh" ? "10" : "SQR");
        auto* level = mk (*u, (pre + "Level").toRawUTF8(), "LEVEL");
        juce::ComboBox* sync = hasSync ? addSync (*u, (pre + "Sync").toRawUTF8(), rate) : nullptr;
        u->layoutFn = [=] (juce::Rectangle<int> r)
        {
            if (sync != nullptr) sync->setBounds (r.getX(), r.getY() + 2, r.getWidth(), 24);
            auto k = r.withTrimmedTop (30);
            const int cw = k.getWidth() / 3;
            rate->setBounds (k.getX(), k.getY(), cw, k.getHeight());
            shape->setBounds (k.getX() + cw, k.getY(), cw, k.getHeight());
            level->setBounds (k.getX() + 2 * cw, k.getY(), cw, k.getHeight());
        };
    };
    strip ("LFO 1", "lfo1", SrcLfo1, true);
    strip ("LFO 2", "lfo2", SrcLfo2, true);
    strip ("SAMPLE & HOLD", "sh", SrcSh, true);
    {   // ENVELOPE FOLLOWER
        auto* u = newUnit (-1, "ENVELOPE FOLLOWER", 172, true);
        auto* a = mk (*u, "envRel", "RELEASE"); auto* b = mk (*u, "envLevel", "LEVEL");
        u->layoutFn = [=] (juce::Rectangle<int> r) { a->setBounds (r.getX(), r.getY() + 30, r.getWidth() / 2, r.getHeight() - 30); b->setBounds (r.getX() + r.getWidth() / 2, r.getY() + 30, r.getWidth() / 2, r.getHeight() - 30); };
    }

    // ---------------- panneau lateral : tuiles de modules + master + remises a zero + entree/sortie
    for (int n : kTileNodes)
    {
        auto b = std::make_unique<juce::TextButton> (nodeName (n));
        b->setClickingTogglesState (false);
        b->onClick = [this, n]
        {
            if (proc.engine.inRack (n)) { proc.engine.removeFromRack (n); refreshRack(); return; }
            proc.engine.addToRack (n);                                                        // v26 : un module ajoute au rack repart de ses reglages neutres (et non plus a chaque rallumage)
            if (const auto it = rackUnits.find (n); it != rackUnits.end())
                for (auto* ch : it->second->getChildren())
                    if (auto* k = dynamic_cast<KnobUnit*> (ch))
                        if (auto* prm = proc.apvts.getParameter (k->getParamId())) prm->setValueNotifyingHost (prm->getDefaultValue());
            refreshRack();
        };
        side.addAndMakeVisible (*b);
        tiles.push_back (std::move (b));
    }
#if ORAGE_SYNTH
    foldTile.setButtonText ("WAVEFOLDER");
    foldTile.onClick = [this] { if (foldVisible()) removeFold(); else if (auto* q = proc.apvts.getParameter ("s_foldShow")) { q->setValueNotifyingHost (1.f); refreshRack(); } };
    side.addAndMakeVisible (foldTile);
#endif
    side.subtitles.push_back ({ "MASTER", 286 + kTileShift });
    side.subtitles.push_back ({ "RESET", 516 + kTileShift });
    for (int n = 0; n < kNumNodes; ++n)                                                   // toutes les prises vivent dans le panneau patchbay
    {
        if (n != NOut) patchPanel.audioOut[n] = patchBay.makeJack (patchPanel, JackKind::AudioOut, n);
        if (n != NIn)  patchPanel.audioIn[n]  = patchBay.makeJack (patchPanel, JackKind::AudioIn, n);
    }
    for (int s = 0; s < kNumSrc; ++s) patchPanel.cvOut[s] = patchBay.makeJack (patchPanel, JackKind::CvOut, s);
    for (int d = 0; d < kNumCv; ++d)  patchPanel.cvIn[d]  = patchBay.makeJack (patchPanel, JackKind::CvIn, d);
    mk (side, "mix", "DRY / WET", "0", "10", CvMix);                                   // v30 : sans les petites butees DRY / WET (elles touchaient le nom)
    mk (side, "output", "OUTPUT");
    side.addAndMakeVisible (foot);
    footAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "on", foot);

    clearRackBtn.setButtonText ("VIDER LE RACK");
    clearPatchBtn.setButtonText ("VIDER LE PATCHBAY");
    resetBtn.setButtonText (fr ("RESET R\xc3\x89" "GLAGES"));
    for (auto* b : { &clearRackBtn, &clearPatchBtn, &resetBtn }) side.addAndMakeVisible (*b);
    clearRackBtn.onClick  = [this] { confirm ("VIDER LE RACK", fr ("Retirer tous les modules du rack ?\nLes r\xc3\xa9" "glages sont conserv\xc3\xa9s."), [this] { proc.clearRack(); refreshRack(); }); };
    clearPatchBtn.onClick = [this] { confirm ("VIDER LE PATCHBAY", "Retirer tous les cables du patchbay ?", [this] { proc.clearPatchbay(); patchBay.repaint(); }); };
    resetBtn.onClick      = [this] { confirm (fr ("RESET DES R\xc3\x89" "GLAGES"), fr ("Remettre tous les r\xc3\xa9" "glages des modules \xc3\xa0 leur valeur par d\xc3\xa9" "faut ?\nLe rack et les c\xc3\xa2" "bles sont conserv\xc3\xa9s."), [this] { proc.resetModules(); }); };
}

// ---------------------------------------------------------------- rack <-> moteur
void OrageAudioProcessorEditor::rackChangedByUser (const std::vector<int>& order)
{
    std::vector<int> newOrder;                                                   // le WAVEFOLDER n'est pas un module audio du rack (il agit dans chaque voix)
    for (int n : order) if (n != kFoldNode) newOrder.push_back (n);
    proc.engine.setRack (newOrder);
    layoutTiles();
    patchBay.repaint();
}

void OrageAudioProcessorEditor::refreshRack()
{
    std::vector<ModuleUnit*> list;
    if (foldVisible()) if (auto it = rackUnits.find (kFoldNode); it != rackUnits.end()) list.push_back (it->second.get());
    for (int n : proc.engine.getRack())
    {
        auto it = rackUnits.find (n);
        if (it != rackUnits.end()) list.push_back (it->second.get());
    }
    rackView.setUnits (list);
    patchPanel.layoutJacks();
    for (size_t i = 0; i < tiles.size(); ++i) tiles[i]->setToggleState (proc.engine.inRack (kTileNodes[i]), juce::dontSendNotification);
    layoutTiles();
    patchBay.repaint();
    lastRackHash = rackHash();
}

void OrageAudioProcessorEditor::afterPreset()
{
    nameBtn.setButtonText (proc.presetName);
    refreshRack();
    patchBay.repaint();
}

// ---------------------------------------------------------------- presets
void OrageAudioProcessorEditor::stepPreset (int dir)
{   // v30 : < et > suivent l'ordre du menu (Init, puis chaque categorie, puis les presets de l'utilisateur) : on ne saute plus d'une categorie a l'autre
    struct It { int factory; juce::String user; };
    std::vector<It> all;
    const int nf = OrageAudioProcessor::getNumFactoryPresets();
    all.push_back ({ 0, {} });
    for (const auto& c : OrageAudioProcessor::getCategories())
        for (int i = 1; i < nf; ++i) if (OrageAudioProcessor::getFactoryPresetCategory (i) == c) all.push_back ({ i, {} });
    for (int i = 1; i < nf; ++i)                                                     // au cas ou une categorie manquerait a la liste
    {
        bool in = false; for (const auto& x : all) if (x.factory == i) { in = true; break; }
        if (! in) all.push_back ({ i, {} });
    }
    const auto user = proc.getUserPresetNames();
    juce::StringArray ucats;
    for (const auto& u : user) { const auto c = proc.getUserPresetCategory (u); if (! ucats.contains (c)) ucats.add (c); }
    ucats.sort (true);
    for (const auto& c : ucats) for (const auto& u : user) if (proc.getUserPresetCategory (u) == c) all.push_back ({ -1, u });
    int cur = -1;
    for (int k = 0; k < (int) all.size(); ++k)
        if ((all[(size_t) k].factory >= 0 && OrageAudioProcessor::getFactoryPresetName (all[(size_t) k].factory) == proc.presetName) || (all[(size_t) k].factory < 0 && all[(size_t) k].user == proc.presetName)) { cur = k; break; }
    if (cur < 0) cur = dir > 0 ? -1 : 0;
    const int n = (int) all.size();
    const auto& nx = all[(size_t) ((cur + dir + n) % juce::jmax (1, n))];
    if (nx.factory >= 0) proc.loadFactoryPreset (nx.factory); else proc.loadUserPreset (nx.user);
    afterPreset();
}

void OrageAudioProcessorEditor::presetMenu()
{
    juce::PopupMenu m;
    const auto cats = OrageAudioProcessor::getCategories();
    const int nf = OrageAudioProcessor::getNumFactoryPresets();
    m.addSectionHeader ("FACTORY");
    m.addItem (100, "Init", true, proc.presetName == "Init");
    for (const auto& c : cats)
    {
        juce::PopupMenu sub;
        int cnt = 0;
        for (int i = 1; i < nf; ++i)
            if (OrageAudioProcessor::getFactoryPresetCategory (i) == c)
            {
                const auto nm = OrageAudioProcessor::getFactoryPresetName (i);
                sub.addItem (100 + i, nm, true, nm == proc.presetName); ++cnt;
            }
        if (cnt > 0) m.addSubMenu (c.toUpperCase() + "  (" + juce::String (cnt) + ")", sub, true, nullptr, proc.presetCategory == c);
    }
    const auto user = proc.getUserPresetNames();
    if (user.size() > 0)
    {
        m.addSeparator();
        m.addSectionHeader ("USER");
        juce::StringArray ucats;
        for (const auto& u : user) { const auto c = proc.getUserPresetCategory (u); if (! ucats.contains (c)) ucats.add (c); }
        ucats.sort (true);
        for (const auto& c : ucats)
        {
            juce::PopupMenu sub;
            for (int i = 0; i < user.size(); ++i)
                if (proc.getUserPresetCategory (user[i]) == c) sub.addItem (1000 + i, user[i], true, user[i] == proc.presetName);
            m.addSubMenu ((c.isEmpty() ? juce::String ("SANS CATEGORIE") : c.toUpperCase()), sub);
        }
    }
    m.addSeparator();
    m.addItem (1, "Save as...");
    if (user.contains (proc.presetName))
    {
        m.addItem (2, "Overwrite \"" + proc.presetName + "\"");
        m.addItem (3, "Delete \"" + proc.presetName + "\"");
    }
    m.addItem (4, "Open preset folder");
    m.addItem (5, "Export preset...  (file to share)");                           // v30 : partager un preset avec un ami
    m.addItem (6, "Import preset files...");

    juce::Component::SafePointer<OrageAudioProcessorEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&nameBtn), [safe, user] (int id)
    {
        if (safe == nullptr || id == 0) return;
        auto& pr = safe->proc;
        if (id >= 1000)      { pr.loadUserPreset (user[id - 1000]); safe->afterPreset(); }
        else if (id >= 100)  { pr.loadFactoryPreset (id - 100); safe->afterPreset(); }
        else if (id == 1)    safe->saveDialog();
        else if (id == 2)    { pr.saveUserPreset (pr.presetName, pr.presetCategory); safe->afterPreset(); }
        else if (id == 3)
        {
            const auto name = pr.presetName;
            safe->confirm ("Supprimer le preset", "Supprimer definitivement \"" + name + "\" ?", [safe, name]
            {
                if (safe != nullptr) { safe->proc.deleteUserPreset (name); safe->proc.presetName = "Init"; safe->afterPreset(); }
            });
        }
        else if (id == 4)    { pr.getPresetDir().createDirectory(); pr.getPresetDir().revealToUser(); }
        else if (id == 5)                                                                   // exporter : le preset courant dans un fichier, ou on veut (bureau...)
        {
            safe->chooser = std::make_unique<juce::FileChooser> ("Export preset", juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getChildFile (pr.presetName + ".orfx"), "*.orfx");
            safe->chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [safe] (const juce::FileChooser& fc)
            {
                if (safe == nullptr) return;
                const auto dest = fc.getResult().withFileExtension ("orfx");
                if (dest == juce::File()) return;
                auto& p2 = safe->proc;
                const auto name = dest.getFileNameWithoutExtension();
                p2.saveUserPreset (name, p2.presetCategory);                                 // aussi garde dans tes presets
                p2.getPresetDir().getChildFile (name + ".orfx").copyFileTo (dest);
                safe->afterPreset();
            });
        }
        else if (id == 6)                                                                   // importer : les fichiers recus vont dans le dossier des presets
        {
            safe->chooser = std::make_unique<juce::FileChooser> ("Import presets", juce::File::getSpecialLocation (juce::File::userDesktopDirectory), "*.orfx");
            safe->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [safe] (const juce::FileChooser& fc)
            {
                if (safe == nullptr) return;
                auto& p2 = safe->proc;
                p2.getPresetDir().createDirectory();
                juce::String first;
                for (const auto& f : fc.getResults())
                    if (f.hasFileExtension ("orfx") && f.copyFileTo (p2.getPresetDir().getChildFile (f.getFileName()))) if (first.isEmpty()) first = f.getFileNameWithoutExtension();
                if (first.isNotEmpty()) { p2.loadUserPreset (first); safe->afterPreset(); }
            });
        }
    });
}

void OrageAudioProcessorEditor::showDialog (const juce::String& title, const juce::String& message, bool askText, const juce::String& initial,
                                            const juce::String& okText, std::function<void (bool, const juce::String&)> cb)
{
    juce::Component* host = dialogHost != nullptr ? dialogHost : this;
    dialog = std::make_unique<OrageDialog> (title, message, askText, initial, okText, std::move (cb));
    juce::Component::SafePointer<OrageAudioProcessorEditor> safe (this);
    dialog->onFinished = [safe]
    {
        juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->dialog.reset(); });
    };
    host->addAndMakeVisible (*dialog);
    dialog->setBounds (host->getLocalBounds());
    dialog->toFront (true);
    dialog->focus();
}

void OrageAudioProcessorEditor::saveDialog()
{
    juce::Component::SafePointer<OrageAudioProcessorEditor> safe (this);
    juce::PopupMenu m;
    m.addSectionHeader ("CATEGORIE DU PRESET");
    const auto cats = OrageAudioProcessor::getCategories();
    for (int i = 0; i < cats.size(); ++i) m.addItem (10 + i, cats[i], true, proc.presetCategory == cats[i]);
    m.addSeparator();
    m.addItem (9, "Sans categorie");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&nameBtn), [safe, cats] (int id)
    {
        if (safe == nullptr || id == 0) return;
        const juce::String cat = id >= 10 ? cats[id - 10] : juce::String();
        safe->showDialog ("SAUVEGARDER LE PRESET", "Nom du preset" + (cat.isEmpty() ? juce::String() : " (" + cat + ")") + " :", true, safe->proc.presetName, "SAUVEGARDER",
                          [safe, cat] (bool ok, const juce::String& text)
        {
            if (ok && safe != nullptr) { safe->proc.saveUserPreset (text, cat); safe->afterPreset(); }
        });
    });
}

void OrageAudioProcessorEditor::confirm (const juce::String& title, const juce::String& message, std::function<void()> action)
{
    showDialog (title, message, false, {}, "OK", [action] (bool ok, const juce::String&) { if (ok) action(); });
}

void OrageAudioProcessorEditor::applyStyle()
{   // v30 : bascule ancienne / nouvelle interface : on remet tout en page
    shownModern = modern::on;
    for (auto& kv : rackUnits) { kv.second->resized(); kv.second->repaint(); }
    for (auto& k : knobs) { k->resized(); k->repaint(); }
    rackView.relayout();
    resized();
    repaint();
    if (onStyleChanged) onStyleChanged();
}

void OrageAudioProcessorEditor::timerCallback()
{
    if (modern::on != shownModern) applyStyle();
    heatShown += 0.2f * (proc.engine.heat.load() - heatShown);
    for (auto& kv : rackUnits) kv.second->tickAnim();
    arcShown = juce::jmax (arcShown * 0.82f, proc.engine.arc.load());
    repaint (headerArea);
    if (const int ps = proc.presetSerial.load(); ps != lastPresetSerial) { lastPresetSerial = ps; afterPreset(); }
    patchBay.repaintLeds();
    {
        const int v = proc.lastMidiMsg.load(), kind = v >> 16, a = (v >> 8) & 255, b = v & 255;
        juce::String s = "IN: -";
        if (kind == 1) s = "IN: NOTE " + juce::String (a) + " v" + juce::String (b);
        else if (kind == 2) s = "IN: CC" + juce::String (a) + " = " + juce::String (b);
        else if (kind == 3) s = "IN: PITCH BEND";
        else if (kind == 4) s = "IN: AFTERTOUCH " + juce::String (b);
        s += "  |  WHEEL " + juce::String (proc.wheelShown.load());
        if (midiMon.getText() != s) midiMon.setText (s, juce::dontSendNotification);
    }

    if (vu != nullptr)       { vu->setValue (proc.engine.compGr.load()); vu->tick(); }
    if (gateLamp != nullptr) gateLamp->set (proc.engine.gateLed.load() > 0.5f);

    if (tapeUnit != nullptr)                                                    // TAPE / ancien CASSETTE : titre et facade suivent le moteur du projet
    {
        const bool neuf = juce::roundToInt (proc.apvts.getRawParameterValue ("tapeModel")->load()) == 1;
        const juce::String t = neuf ? "TAPE" : "CASSETTE  /  VHS  (old project)";
        if (tapeUnit->title != t) { tapeUnit->title = t; tapeUnit->resized(); tapeUnit->repaint(); }
    }
    if (const int nc = proc.engine.cableCount(); nc != lastCables)
    {   // projet ou preset charge avec des cables : la patchbay s'ouvre ; le compte de la languette suit
        const bool open = lastCables == 0 && nc > 0;
        lastCables = nc;
        if (open && kPatchbay) patchOpen = true;
        resized(); repaint();
    }
    const uint32_t h = patchBay.stateHash();                                  // cables : on ne redessine que si quelque chose a bouge
    if (h != lastPatchHash) { lastPatchHash = h; patchBay.repaint(); }
    for (auto& k : knobs)
        if (k->cvIndex >= 0) k->setCvActive (proc.engine.cvIn[k->cvIndex].load() != 0);

    if (const uint32_t bm = proc.engine.bypassMask.load(); bm != lastBypass) { lastBypass = bm; for (auto& kv : rackUnits) kv.second->repaint(); }
    if (rackHash() != lastRackHash) refreshRack();

    for (auto& l : syncLinks)                                                     // le potard RATE est inutile quand la synchro est active
    {
        const bool free = l.box->getSelectedItemIndex() <= 0;
        if (free != l.lastFree)
        {
            l.lastFree = free;
            l.rate->slider.setEnabled (free);
            l.rate->setAlpha (free ? 1.f : 0.5f);
            l.rate->repaint();
        }
    }
}

// ---------------------------------------------------------------- mise en page
void OrageAudioProcessorEditor::moveToolsTo (juce::Component& host)
{
    toolHost = &host;
#if ORAGE_SYNTH
    for (auto* c : { (juce::Component*) &midiMon, (juce::Component*) &midiBtn, (juce::Component*) &settingsBtn })
        host.addAndMakeVisible (*c);
    midiMon.setJustificationType (juce::Justification::centredRight);
#endif
    host.addAndMakeVisible (themeBtn);
}

void OrageAudioProcessorEditor::layoutTools (int right, int y)
{   // de droite a gauche : SETTINGS | LOOK | MIDI | moniteur (meme hauteur et meme pas que les onglets)
    settingsBtn.setBounds (right - 110, y, 110, 24);
    themeBtn.setBounds (right - 110 - 6 - 100, y, 100, 24);
#if ORAGE_SYNTH
    midiBtn.setBounds (themeBtn.getX() - 6 - 100, y, 100, 24);
    midiMon.setBounds (midiBtn.getX() - 8 - 150, y, 150, 24);
#endif
}

void OrageAudioProcessorEditor::updateDrawers()
{
    saveDrawerPref ((patchOpen ? 1 : 0) | (stripOpen ? 2 : 0));
    resized();
    repaint();
}

void OrageAudioProcessorEditor::resized()
{
    const int W = getWidth(), H = getHeight();
    headerArea = { 0, 0, W, kHeaderH };

    // ---- en-tete : presets
    // v26 : un bloc de 400 px aligne a droite sur la colonne de la patchbay (W - 10) ; ligne 1 = preset, ligne 2 = CABLES / PATCH / MODULATION
    prevBtn.setBounds (W - 410, 28, 30, 28);
    nameBtn.setBounds (W - 374, 28, 254, 28);
    nextBtn.setBounds (W - 116, 28, 30, 28);
    saveBtn.setBounds (W - 80, 28, 70, 28);
    cablesBtn.setBounds (W - 410, 66, 94, 22);
    if (toolHost == nullptr)                                        // Orage FX (pas de barre d'onglets) : LOOK reste dans l'en-tete, ligne 2
        themeBtn.setBounds (W - 516, 66, 100, 22);

    // ---- colonnes : panneau lateral | rack | (bandeau de modulation en bas)
    const int vpW = patchOpen ? W - 170 - 310 : W - 170;
    const int top = kHeaderH + 8;
    const int stripH = stripOpen ? 172 + 8 : 0;
    patchToggle.setBounds (W - 310, 66, 148, 22);
    stripToggle.setBounds (W - 158, 66, 148, 22);
    {   // le texte des languettes suit l'etat (sans reappeler resized)
        juce::String pt = "PATCH";
        if (lastCables > 0) pt << juce::String (juce::CharPointer_UTF8 (" \xc2\xb7 ")) << lastCables << juce::String (juce::CharPointer_UTF8 (lastCables > 1 ? " c\xc3\xa2" "bles" : " c\xc3\xa2" "ble"));
        patchToggle.setButtonText (pt + juce::String (patchOpen ? juce::CharPointer_UTF8 ("  \xe2\x96\xbe") : juce::CharPointer_UTF8 ("  \xe2\x96\xb8")));
        stripToggle.setButtonText (juce::String (stripOpen ? juce::CharPointer_UTF8 ("MODULATION  \xe2\x96\xbe") : juce::CharPointer_UTF8 ("MODULATION  \xe2\x96\xb8")));
    }
    patchPanel.setVisible (patchOpen);
    cablesBtn.setVisible (patchOpen && drawerTab); clearPatchBtn.setVisible (patchOpen && kPatchbay);                                        // le calque des cables n'a de sens que patchbay ouverte
    patchPanel.setBounds (W - 310, top, 300, H - top - 10);
    side.setBounds (10, top, 140, H - top - 10);
    viewport.setBounds (160, top, vpW, H - top - 8 - stripH);
    rackView.setSize (juce::jmax (200, vpW - 10 - 10), juce::jmax (90, rackView.getHeight()));
    rackView.relayout();
    patchBay.setBounds (getLocalBounds());
    patchBay.toFront (false);

    // ---- bandeau de modulation
    {
        const int y = H - 8 - 172, gap = 8;
        for (auto& su : stripUnits) su->setVisible (stripOpen);
        const float weights[4] { 3.f, 3.f, 3.f, 2.6f };
        const int usable = vpW - 3 * gap;
        int x = 160;
        for (size_t i = 0; i < stripUnits.size() && i < 4; ++i)
        {
            const int w = juce::roundToInt ((float) usable * weights[i] / 11.6f);
            stripUnits[i]->setBounds (x, y, w, 172);
            x += w + gap;
        }
    }

    // ---- panneau lateral
    layoutTiles();
    knobById.at ("mix")->setBounds (4, 308 + kTileShift, 66, 94);
    knobById.at ("output")->setBounds (70, 308 + kTileShift, 66, 94);
    foot.setBounds (41, 414 + kTileShift, 58, 90);
    clearRackBtn.setBounds (8, 544 + kTileShift, 124, 28);
    clearPatchBtn.setBounds (8, 578 + kTileShift, 124, 28);
    resetBtn.setBounds (8, (kPatchbay ? 612 : 578) + kTileShift, 124, 28);

    rebuildFacade();
}

void OrageAudioProcessorEditor::rebuildFacade()
{
    const int W = getWidth(), H = getHeight();
    const auto& th = look::T();
    paintFacade (panelTex, W, H, true);
    juce::Graphics g (panelTex);
    {   // logo ORAGE (v31) : lettres chrome espacees, A classique, eclair orange apres le mot, filet de vitesse
        const BaChrome& chrome = (look::themeIdx == 1 || look::themeIdx == 3) ? kBaSilver : look::themeIdx == 2 ? kBaCopper : kBaGold;
        const auto w = baWord ("ORAGE", 20.f, 24.f, false);
        const float s = 0.46f, x = 36.f, y = 11.f;
        baChromeFill (g, panelTex, baPlaced (baOutline (w.centre, 20.f), x, y, s), chrome);
        float xEnd = x + w.width * s;
        if (titleText.endsWith (" FX"))
        {
            const auto f = baWord ("FX", 20.f, 24.f, false);
            baChromeFill (g, panelTex, baPlaced (baOutline (f.centre, 20.f), xEnd + 12.f, y + 17.f, 0.29f), chrome);
            xEnd += 12.f + f.width * 0.29f;
        }
        {   // l'eclair : il ne coupe plus aucune lettre
            const float bx = xEnd + 10.f, by = y + 1.f, bh = 44.f, bw = bh * 0.55f;
            juce::Path b;
            b.startNewSubPath (bx + bw * 0.62f, by); b.lineTo (bx, by + bh * 0.56f); b.lineTo (bx + bw * 0.42f, by + bh * 0.56f);
            b.lineTo (bx + bw * 0.22f, by + bh); b.lineTo (bx + bw, by + bh * 0.38f); b.lineTo (bx + bw * 0.56f, by + bh * 0.38f); b.lineTo (bx + bw * 0.92f, by); b.closeSubPath();
            g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillPath (b, juce::AffineTransform::translation (1.f, 2.f));
            g.setGradientFill (juce::ColourGradient (C (0xffffc066), 0.f, by, C (0xfff07a10), 0.f, by + bh, false)); g.fillPath (b);
            xEnd = bx + bw;
        }
        juce::Path st; const float y0 = 61.f;
        st.startNewSubPath (x, y0); st.lineTo (xEnd + 26.f, y0); st.lineTo (xEnd + 6.f, y0 + 4.f); st.lineTo (x, y0 + 4.f); st.closeSubPath();
        g.setGradientFill (juce::ColourGradient (C (chrome.low), x, 0.f, C (chrome.low).withAlpha (0.f), xEnd + 26.f, 0.f, false)); g.fillPath (st);
        
        baSparkle (g, { x + 4.f, y + 4.f }, 8.f);
    }
    g.setColour (look::print.withAlpha (0.8f));
    g.setFont (font (10.5f));
    g.drawText (subText, 36, 69, 420, 13, juce::Justification::centredLeft, false);
    g.setFont (font (9.f, false));
    g.setColour (juce::Colour (th.trim).withAlpha (0.9f));
    g.drawText ("FOUDRE AUDIO  -  PATCH IT. BREAK IT.", 36, 81, 360, 11, juce::Justification::centredLeft, false);
    g.setColour (look::print.withAlpha (0.8f));
    g.setFont (font (9.5f));
    g.drawText ("PRESET", W - 410, 11, 80, 13, juce::Justification::centredLeft, false);
    repaint();
}

void OrageAudioProcessorEditor::cycleTheme()
{
    look::applyTheme (look::themeIdx + 1 > 3 ? 0 : look::themeIdx + 1);
    saveThemePref (look::themeIdx);
    OrageLookAndFeel::refreshAll();
    themeBtn.setButtonText (look::T().name);
    if (auto* top = getTopLevelComponent()) top->repaint();
    rebuildFacade();
    if (onThemeChanged) onThemeChanged();
}

juce::Rectangle<float> OrageAudioProcessorEditor::scopeBtn (int k) const
{
    const auto scr = lampWindow().reduced (2.f);
    const float y = scr.getBottom() - 15.f;
    if (k == 2) return { scr.getRight() - 38.f, y, 34.f, 12.f };
    if (k == 1) return { scr.getRight() - 58.f, y, 16.f, 12.f };
    return { scr.getRight() - 77.f, y, 16.f, 12.f };
}

void OrageAudioProcessorEditor::saveScopePref() const
{
    const auto f = scopeFile(); f.getParentDirectory().createDirectory();
    f.replaceWithText (juce::String (scopeAuto ? 1 : 0) + "," + juce::String (scopeTrimDb, 1) + "," + juce::String (scopeManualDb, 1));
}

void OrageAudioProcessorEditor::scopeNudge (float dDb)
{
    if (scopeAuto) scopeTrimDb = juce::jlimit (-12.f, 30.f, scopeTrimDb + dDb);
    else           scopeManualDb = juce::jlimit (-12.f, 60.f, scopeManualDb + dDb);
    saveScopePref(); repaint (headerArea);
}

void OrageAudioProcessorEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (proc.headerScope.load() == 1 && lampWindow().contains (e.position)) scopeNudge ((w.deltaY > 0 ? 1.f : -1.f) * (e.mods.isShiftDown() ? 0.25f : 1.f));
}

void OrageAudioProcessorEditor::mouseUp (const juce::MouseEvent& e)
{
    if (proc.headerScope.load() == 1 && lampWindow().contains (e.position) && ! e.mouseWasDraggedSinceMouseDown())
    {
        const float step = e.mods.isShiftDown() ? 0.5f : 3.f;                                 // pas de 3 dB (0,5 dB avec Maj) ; double-clic sur AUTO : remise a zero
        if (scopeBtn (0).expanded (2.f).contains (e.position)) { scopeNudge (-step); return; }
        if (scopeBtn (1).expanded (2.f).contains (e.position)) { scopeNudge (step); return; }
        if (scopeBtn (2).expanded (2.f).contains (e.position))
        {
            if (e.getNumberOfClicks() >= 2) { scopeTrimDb = 0.f; scopeManualDb = 20.f; scopeAuto = ! scopeAuto; }
            else scopeAuto = ! scopeAuto;
            saveScopePref(); repaint (headerArea); return;
        }
    }
    if (lampWindow().contains (e.position) && ! e.mouseWasDraggedSinceMouseDown())
    {
        proc.headerScope.store (proc.headerScope.load() == 0 ? 1 : 0);
        repaint (headerArea);
    }
}

// ---------------------------------------------------------------- dessin dynamique (lampes)
void OrageAudioProcessorEditor::drawBolt (juce::Graphics& g, juce::Point<float> from, juce::Point<float> to)
{
    juce::Path p;
    p.startNewSubPath (from);
    const int seg = 7;
    for (int i = 1; i < seg; ++i)
    {
        const float t = (float) i / (float) seg;
        p.lineTo (from + (to - from) * t + juce::Point<float> ((rnd.nextFloat() - 0.5f) * 16.f, (rnd.nextFloat() - 0.5f) * 10.f));
    }
    p.lineTo (to);
    g.setColour (juce::Colour (0xff8fb8ff).withAlpha (0.35f));
    g.strokePath (p, juce::PathStrokeType (5.f));
    g.setColour (juce::Colour (0xfff2f7ff));
    g.strokePath (p, juce::PathStrokeType (1.6f));
}

void OrageAudioProcessorEditor::drawTube (juce::Graphics& g, juce::Rectangle<float> r, float glow, float arc)
{
    const auto base = r.removeFromBottom (r.getHeight() * 0.13f);
    const auto glass = r.withTrimmedBottom (-8.f);
    const auto col = heatColour (glow);
    if (glow > 0.02f)
    {
        g.setGradientFill (juce::ColourGradient (col.withAlpha (0.55f * glow), glass.getCentreX(), glass.getCentreY() + 4.f,
                                                 col.withAlpha (0.f), glass.getCentreX(), glass.getCentreY() - glass.getHeight() * 0.95f, true));
        g.fillEllipse (glass.expanded (glass.getWidth() * 0.9f));
    }
    g.setColour (juce::Colour (0xff050505));
    g.fillRoundedRectangle (glass, glass.getWidth() * 0.5f);
    auto plate = glass.reduced (glass.getWidth() * 0.22f, 0.f).withTrimmedTop (glass.getHeight() * 0.22f).withTrimmedBottom (glass.getHeight() * 0.18f);
    g.setColour (col);
    g.fillRoundedRectangle (plate, 3.f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    for (float x = plate.getX() + 3.f; x < plate.getRight(); x += 5.f)
        g.drawVerticalLine ((int) x, plate.getY(), plate.getBottom());
    g.setColour (juce::Colour (0xffff9a3a).withAlpha (0.25f + 0.7f * glow));
    g.fillEllipse (glass.getCentreX() - 4.f, glass.getBottom() - glass.getHeight() * 0.14f, 8.f, 6.f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.28f), glass.getX(), glass.getY(),
                                             juce::Colours::white.withAlpha (0.f), glass.getX() + glass.getWidth() * 0.45f, glass.getY(), false));
    g.fillRoundedRectangle (glass.reduced (2.f), glass.getWidth() * 0.45f);
    g.setColour (juce::Colour (0xff8d8d94).withAlpha (0.8f));
    g.drawRoundedRectangle (glass, glass.getWidth() * 0.5f, 1.4f);
    if (arc > 0.2f)
        drawBolt (g, { glass.getCentreX(), glass.getY() + 4.f }, { plate.getCentreX() + (rnd.nextFloat() - 0.5f) * 10.f, plate.getBottom() });
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6c6c72), base.getX(), base.getY(),
                                             juce::Colour (0xff1a1a1c), base.getX(), base.getBottom(), false));
    g.fillRoundedRectangle (base.expanded (3.f, 0.f), 3.f);
}

void OrageAudioProcessorEditor::drawScope (juce::Graphics& g, juce::Rectangle<float> scr)
{
    const auto& th = look::T();
    const juce::Colour ph (th.scope);
    g.setGradientFill (juce::ColourGradient (ph.withAlpha (0.10f), scr.getCentreX(), scr.getCentreY(), juce::Colour (0xff020303), scr.getX(), scr.getY(), true));
    g.fillRect (scr);
    g.setColour (ph.withAlpha (0.10f));
    for (int i = 1; i < 4; ++i) g.drawHorizontalLine ((int) (scr.getY() + scr.getHeight() * (float) i / 4.f), scr.getX(), scr.getRight());
    for (int i = 1; i < 8; ++i) g.drawVerticalLine ((int) (scr.getX() + scr.getWidth() * (float) i / 8.f), scr.getY(), scr.getBottom());
    g.setColour (ph.withAlpha (0.2f));
    g.drawHorizontalLine ((int) scr.getCentreY(), scr.getX(), scr.getRight());

    static float buf[4096];
    proc.copyScope (buf, 4096);
    // v30 : oscilloscope stable (facon MOscilloscope) : periode mesuree par autocorrelation (lissee), 2 periodes affichees,
    // et parmi les passages par zero montants (avec hysteresis), celui qui ressemble le plus a l'image precedente
    int span = 1024, start = 4096 - 1024 - 1;
    {
        float pkAll = 0.f; for (int i = 2048; i < 4096; ++i) pkAll = juce::jmax (pkAll, std::abs (buf[i]));
        if (pkAll > 0.0003f)
        {
            int bestLag = 0; float bestC = 0.f;                                          // periode : correlation normalisee (comme un accordeur) sur la fin du tampon
            {
                const int n0 = 4096 - 1700, nL = 1600 - 32;
                static float c[1600];
                for (int k = 0; k < nL; ++k)
                {
                    const int lag = 32 + k; float ab = 0.f, aa = 0.f, bb = 0.f;
                    for (int i = n0; i < 4096 - lag; i += 2) { const float x = buf[i], y = buf[i + lag]; ab += x * y; aa += x * x; bb += y * y; }
                    c[k] = ab / juce::jmax (1.0e-12f, std::sqrt (aa * bb));
                }
                int z = 0; while (z < nL && c[z] >= 0.f) ++z;                            // apres le premier passage sous zero...
                float cm = 0.f; for (int k = z; k < nL; ++k) cm = juce::jmax (cm, c[k]);
                for (int k = z + 1; k < nL - 1; ++k)                                     // ...le premier pic proche du plus haut = la periode
                    if (c[k] >= 0.85f * cm && c[k] >= c[k - 1] && c[k] >= c[k + 1]) { bestLag = 32 + k; bestC = c[k]; break; }
            }
            if (bestLag > 0 && bestC > 0.3f)
                scopePeriod = (scopePeriod <= 0.f || std::abs ((float) bestLag - scopePeriod) > scopePeriod * 0.08f) ? (float) bestLag : scopePeriod + 0.3f * ((float) bestLag - scopePeriod);
            if (scopePeriod > 0.f) span = juce::jlimit (64, 3000, juce::roundToInt (scopePeriod * 2.f));
            const float hy = pkAll * 0.08f;
            auto score = [&] (int st)                                                    // ecart avec l'image precedente (128 points)
            {
                if (scopePrev.size() != 128) return 0.f;
                float d = 0.f;
                for (int k = 0; k < 128; ++k) { const float v = buf[st + k * span / 128]; d += std::abs (v - scopePrev[(size_t) k]); }
                return d;
            };
            int best = -1; float bestScore = 1.0e30f; bool below = false;
            for (int i = 4096 - span - 2; i > 64 && i > 4096 - span - 2 - 3 * juce::jmax (64, span); --i)
            {   // on remonte le temps : passages montants a travers +hy apres etre passe sous -hy
                if (buf[i] < -hy) below = true;
                if (below && buf[i] < hy && buf[i + 1] >= hy)
                {
                    const float sc = score (i + 1);
                    if (sc < bestScore) { bestScore = sc; best = i + 1; }
                    below = false;
                    if (scopePrev.size() != 128) break;                                  // premiere image : le plus recent suffit
                }
            }
            if (best >= 0) start = best;
            else start = 4096 - span - 1;
            scopePrev.resize (128);
            for (int k = 0; k < 128; ++k) scopePrev[(size_t) k] = buf[start + k * span / 128];
        }
    }
    float pk = 0.f;
    for (int i = 0; i < span; ++i) pk = juce::jmax (pk, std::abs (buf[start + i]));
    if (scopeAuto)
    {
        const float target = pk > 0.0003f ? juce::jmin (400.f, 0.85f / pk) * std::pow (10.f, scopeTrimDb / 20.f) : 1.f;          // auto : cale la crete a 85 % (jusqu'a +52 dB) + ajustement fin
        scopeGain += (target - scopeGain) * 0.15f;
    }
    else scopeGain = std::pow (10.f, scopeManualDb / 20.f);
    juce::Path p;
    const int nx = (int) scr.getWidth();
    for (int x = 0; x <= nx; ++x)
    {
        const float pos = (float) x / (float) nx * (float) (span - 1);
        const int i0 = (int) pos; const float fr = pos - (float) i0;
        const float v = buf[start + i0] + (buf[start + juce::jmin (i0 + 1, span - 1)] - buf[start + i0]) * fr;
        const float py = scr.getCentreY() - juce::jlimit (-1.f, 1.f, v * scopeGain) * scr.getHeight() * 0.44f;
        if (x == 0) p.startNewSubPath (scr.getX(), py); else p.lineTo (scr.getX() + (float) x, py);
    }
    g.setColour (ph.withAlpha (0.16f)); g.strokePath (p, juce::PathStrokeType (5.f, juce::PathStrokeType::curved));
    g.setColour (ph.withAlpha (0.35f)); g.strokePath (p, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved));
    g.setColour (ph.brighter (0.5f));   g.strokePath (p, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved));
    {   // commandes de gain : - / + / AUTO (molette sur l'ecran : 1 dB, Maj : 0,25 dB)
        g.setFont (font (8.5f));
        const juce::String nm[3] { "-", "+", scopeAuto ? "AUTO" : "MAN" };
        for (int k = 0; k < 3; ++k)
        {
            const auto r = scopeBtn (k);
            g.setColour (ph.withAlpha (k == 2 && scopeAuto ? 0.35f : 0.14f)); g.fillRoundedRectangle (r, 2.5f);
            g.setColour (ph.withAlpha (0.7f)); g.drawRoundedRectangle (r, 2.5f, 0.8f);
            g.drawText (nm[k], r, juce::Justification::centred, false);
        }
        const float db = 20.f * std::log10 (juce::jmax (1.0e-3f, scopeGain));
        g.setColour (ph.withAlpha (0.75f));
        g.drawText (juce::String (db >= 0.f ? "+" : "") + juce::String (db, 1) + " dB", scopeBtn (0).translated (-52.f, 0.f).withWidth (50.f), juce::Justification::centredRight, false);
    }
    g.setColour (ph.withAlpha (0.6f));
    g.setFont (font (8.5f));
    g.drawText ("OSC", scr.withTrimmedLeft (5.f).withHeight (12.f).translated (0.f, scr.getHeight() - 13.f), juce::Justification::centredLeft, false);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.07f), scr.getX(), scr.getY(), juce::Colours::transparentWhite, scr.getX(), scr.getCentreY(), false));
    g.fillRect (scr);                                                                  // reflet sur le verre
}

void OrageAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto& th = look::T();
    g.drawImageAt (panelTex, 0, 0);

    const auto win = lampWindow();                       // une seule fenetre : lampe (chauffe avec la distorsion) ou oscilloscope (clic)
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (win.expanded (3.f).translated (0.f, 2.f), 9.f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (th.metalHi), win.getX(), win.getY(), juce::Colour (th.metalLo), win.getRight(), win.getBottom(), false));
    g.fillRoundedRectangle (win.expanded (3.f), 8.f);                                 // lunette metallique
    g.setColour (juce::Colour (0xff040404));
    g.fillRoundedRectangle (win, 6.f);
    const bool scope = proc.headerScope.load() == 1;
    if (scope)
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip; clip.addRoundedRectangle (win.reduced (2.f), 5.f);
        g.reduceClipRegion (clip);
        drawScope (g, win.reduced (2.f));
    }
    else
    {
        const float h = heatShown;
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (win.reduced (3.f).toNearestInt());
        drawTube (g, { win.getCentreX() - 22.f, win.getBottom() - 6.f - 60.f, 44.f, 60.f }, juce::jlimit (0.f, 1.f, h), arcShown);
        if (arcShown > 0.35f)
            drawBolt (g, { win.getX() + 60.f + rnd.nextFloat() * 20.f, win.getY() + 14.f }, { win.getRight() - 60.f - rnd.nextFloat() * 20.f, win.getY() + 18.f });
    }
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (win.reduced (0.5f), 6.f, 1.5f);
    g.setColour (look::print.withAlpha (0.85f));
    g.setFont (font (10.f));
    g.drawText (scope ? "SCOPE" : "HEAT", (int) win.getRight() + 10, (int) win.getCentreY() - 14, 60, 14, juce::Justification::centredLeft, false);
    g.setColour (juce::Colour (th.trim).withAlpha (0.8f));
    g.setFont (font (8.5f, false));
    if (! modern::on) g.drawText ("click to switch", (int) win.getRight() + 10, (int) win.getCentreY(), 74, 12, juce::Justification::centredLeft, false);   // v30 : texte d'aide retire en nouvelle interface
}
