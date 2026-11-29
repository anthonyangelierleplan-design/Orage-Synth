// v30 : « nouvelle interface » (essai) des onglets EFFECTS et MATRIX : cartes plates colorees, potards clairs a anneau de couleur.
// Bascule dans SETTINGS > INTERFACE ; l'ancienne interface reste intacte (rien ne change dans le son ni dans les projets).
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace modern
{
inline bool on = false;                                              // style actif (lu par le dessin du rack et de la matrice)

inline juce::File prefFile() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Foudre Audio").getChildFile ("interface.txt"); }
inline int loadPref() { const auto f = prefFile(); return f.existsAsFile() ? juce::jlimit (0, 1, f.loadFileAsString().trim().getIntValue()) : 0; }
inline void savePref (int v) { const auto f = prefFile(); f.getParentDirectory().createDirectory(); f.replaceWithText (juce::String (v)); }

// palette (maquette Orage) : fond presque noir chaud, cartes un ton au-dessus, accent orange
inline const juce::Colour bg      { 0xff110e0c };
inline const juce::Colour panel   { 0xff1a1512 };
inline const juce::Colour panelHi { 0xff221b17 };
inline const juce::Colour line    { 0xff3a2e26 };
inline const juce::Colour text    { 0xffefe6dc };
inline const juce::Colour dim     { 0xff9c8d80 };
inline const juce::Colour accent  { 0xffff7a1a };

inline juce::Font font (float h, bool bold = true) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)).withHorizontalScale (0.88f).withExtraKerningFactor (0.04f); }

// le composant (ou un de ses parents) est-il dans une zone « nouvelle interface » ?
inline bool zone (const juce::Component* c)
{
    if (! on) return false;
    for (; c != nullptr; c = c->getParentComponent())
        if (c->getProperties().contains ("modernZone")) return true;
    return false;
}
// couleur d'accent heritee (propriete "accent" posee sur une carte de module)
inline juce::Colour accentOf (const juce::Component* c)
{
    for (; c != nullptr; c = c->getParentComponent())
        if (const auto* v = c->getProperties().getVarPointer ("accent")) return juce::Colour ((juce::uint32) (juce::int64) *v);
    return accent;
}

// potard clair : capuchon gris clair, repere sombre, anneau de valeur dans la couleur du module
inline void drawKnob (juce::Graphics& g, juce::Point<float> c, float r, float pos, juce::Colour acc, float alpha, bool bipolar = false)
{
    const float sa = juce::MathConstants<float>::pi * 1.2f, ea = juce::MathConstants<float>::pi * 2.8f, a = sa + pos * (ea - sa);
    const float ringR = r * 0.94f;
    juce::Path track; track.addCentredArc (c.x, c.y, ringR, ringR, 0.f, sa, ea, true);
    g.setColour (juce::Colours::black.withAlpha (0.55f * alpha)); g.strokePath (track, juce::PathStrokeType (r * 0.13f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float from = bipolar ? sa + 0.5f * (ea - sa) : sa;
    if (std::abs (a - from) > 0.01f)
    {
        juce::Path val; val.addCentredArc (c.x, c.y, ringR, ringR, 0.f, juce::jmin (from, a), juce::jmax (from, a), true);
        g.setColour (acc.withAlpha (alpha)); g.strokePath (val, juce::PathStrokeType (r * 0.13f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const float kr = r * 0.70f;
    g.setColour (juce::Colours::black.withAlpha (0.45f * alpha)); g.fillEllipse (c.x - kr, c.y - kr + r * 0.06f, kr * 2.f, kr * 2.f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff4f1ec).withAlpha (alpha), c.x - kr * 0.4f, c.y - kr, juce::Colour (0xffa9a39b).withAlpha (alpha), c.x + kr * 0.3f, c.y + kr, true));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.f, kr * 2.f);
    g.setColour (juce::Colours::white.withAlpha (0.5f * alpha)); g.drawEllipse (c.x - kr + 0.5f, c.y - kr + 0.5f, kr * 2.f - 1.f, kr * 2.f - 1.f, 0.8f);
    juce::Path p; p.startNewSubPath (c.x + kr * 0.25f * std::sin (a), c.y - kr * 0.25f * std::cos (a)); p.lineTo (c.x + kr * 0.82f * std::sin (a), c.y - kr * 0.82f * std::cos (a));
    g.setColour (juce::Colour (0xff1c1714).withAlpha (alpha)); g.strokePath (p, juce::PathStrokeType (juce::jmax (1.6f, r * 0.07f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// petite icone d'alimentation (bypass)
inline void drawPower (juce::Graphics& g, juce::Point<float> c, bool lit, juce::Colour acc)
{
    g.setColour (lit ? acc.withAlpha (0.22f) : juce::Colours::white.withAlpha (0.06f)); g.fillEllipse (c.x - 11.f, c.y - 11.f, 22.f, 22.f);
    g.setColour (lit ? acc : dim.withAlpha (0.7f)); g.drawEllipse (c.x - 11.f, c.y - 11.f, 22.f, 22.f, 1.2f);
    juce::Path pw; pw.addCentredArc (c.x, c.y + 0.5f, 5.f, 5.f, 0.f, 0.65f, 5.63f, true); pw.startNewSubPath (c.x, c.y - 6.f); pw.lineTo (c.x, c.y);
    g.strokePath (pw, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

inline void drawChevron (juce::Graphics& g, juce::Point<float> c, bool up, juce::Colour col)
{
    juce::Path p; const float d = up ? -1.f : 1.f;
    p.startNewSubPath (c.x - 5.f, c.y - 2.5f * d); p.lineTo (c.x, c.y + 2.5f * d); p.lineTo (c.x + 5.f, c.y - 2.5f * d);
    g.setColour (col); g.strokePath (p, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

inline void drawCross (juce::Graphics& g, juce::Point<float> c, juce::Colour col)
{
    g.setColour (col); g.drawLine (c.x - 4.f, c.y - 4.f, c.x + 4.f, c.y + 4.f, 1.6f); g.drawLine (c.x + 4.f, c.y - 4.f, c.x - 4.f, c.y + 4.f, 1.6f);
}
}
