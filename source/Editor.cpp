#include "Editor.h"
#include "PanelLicencia.h"

#include <BinaryData.h>

using namespace gentio;

// ---------------------------------------------------------------- Pinta
Pinta::Pinta()
{
    media = juce::Typeface::createSystemTypefaceFor (BinaryData::SpaceGroteskMedium_ttf, BinaryData::SpaceGroteskMedium_ttfSize);
    negra = juce::Typeface::createSystemTypefaceFor (BinaryData::SpaceGroteskBold_ttf, BinaryData::SpaceGroteskBold_ttfSize);
    for (int id : { (int) juce::PopupMenu::backgroundColourId, (int) juce::PopupMenu::highlightedTextColourId, (int) juce::TextButton::buttonOnColourId }) setColour (id, rosa);
    for (int id : { (int) juce::PopupMenu::textColourId, (int) juce::PopupMenu::headerTextColourId, (int) juce::PopupMenu::highlightedBackgroundColourId, (int) juce::TextEditor::textColourId, (int) juce::TextEditor::highlightColourId, (int) juce::ComboBox::textColourId, (int) juce::ComboBox::arrowColourId, (int) juce::CaretComponent::caretColourId,
                    (int) juce::Label::textColourId, (int) juce::Label::textWhenEditingColourId, (int) juce::TextButton::buttonColourId }) setColour (id, tinta);
    setColour (juce::TextEditor::highlightedTextColourId, rosa); setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack); setColour (juce::Label::outlineWhenEditingColourId, juce::Colours::transparentBlack);
}

juce::Font Pinta::letra (float a, bool gruesa) const { return juce::Font (juce::FontOptions (gruesa ? negra : media).withHeight (a)); }
juce::Typeface::Ptr Pinta::getTypefaceForFont (const juce::Font& f) { return f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName() ? (f.isBold() ? negra : media) : LookAndFeel_V4::getTypefaceForFont (f); }

// buttonColourId es el color del trazo y la letra; buttonOnColourId, el de la letra cuando está elegido.
void Pinta::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool sobre, bool apretado)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f); const float e = r.getHeight() / 2; const auto c = b.findColour (juce::TextButton::buttonColourId).withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.4f);
    if (b.getProperties()["liso"]) { if (sobre && ! b.getToggleState()) { g.setColour (c.withMultipliedAlpha (0.16f)); g.fillRoundedRectangle (r, e); } if (b.getToggleState()) { g.setColour (c); g.fillRoundedRectangle (r.getX() + 10, r.getBottom() - 3, r.getWidth() - 20, 3, 1.5f); } return; }
    g.setColour (c); if (b.getToggleState() || apretado) { g.fillRoundedRectangle (r, e); return; }
    if (sobre) { g.setColour (c.withMultipliedAlpha (0.16f)); g.fillRoundedRectangle (r, e); g.setColour (c); } g.drawRoundedRectangle (r, e, 2.0f);
}

void Pinta::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool apretado)
{
    const bool lleno = (b.getToggleState() || apretado) && ! b.getProperties()["liso"]; g.setFont (letra (15.0f, true));
    g.setColour (b.findColour (lleno ? juce::TextButton::buttonOnColourId : juce::TextButton::buttonColourId).withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.55f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (8, 2), juce::Justification::centred, 1, 0.8f);
}

void Pinta::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    const float cy = (float) y + (float) h / 2, x0 = (float) x - 8, largo = (float) w + 16; g.setColour (tinta.withAlpha (0.28f)); g.fillRoundedRectangle (x0, cy - 2.5f, largo, 5, 2.5f);
    // Los que tienen un cero en el medio se llenan desde ahí.
    const float cero = s.getMinimum() < 0 ? (float) x + (float) w * (float) s.valueToProportionOfLength (0) : x0, a = juce::jmin (cero, pos), b = juce::jmax (cero, pos);
    g.setColour (tinta); g.fillRoundedRectangle (a, cy - 2.5f, b - a, 5, 2.5f); const bool activo = s.isMouseOverOrDragging() || s.hasKeyboardFocus (true); const float r = activo ? 9.0f : 7.5f; g.fillEllipse (pos - r, cy - r, 2 * r, 2 * r);
    if (activo) { g.setColour (rosa); g.fillEllipse (pos - 3, cy - 3, 6, 6); }
}

void Pinta::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& c)
{
    const juce::Rectangle<float> r (1, 1, (float) w - 2, (float) h - 2); if (c.isMouseOver (true)) { g.setColour (tinta.withAlpha (0.16f)); g.fillRoundedRectangle (r, r.getHeight() / 2); }
    g.setColour (tinta); g.drawRoundedRectangle (r, r.getHeight() / 2, 2.0f);
    juce::Path f; const float x = (float) w - 18, y = (float) h / 2; f.startNewSubPath (x - 5, y - 2.5f); f.lineTo (x, y + 2.5f); f.lineTo (x + 5, y - 2.5f); g.strokePath (f, juce::PathStrokeType (2.0f));
}
void Pinta::positionComboBoxText (juce::ComboBox& c, juce::Label& l) { l.setBounds (7, 1, c.getWidth() - 33, c.getHeight() - 2); l.setFont (letra (15.0f, true)); l.setMinimumHorizontalScale (0.8f); }
void Pinta::drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor& t) { if (dynamic_cast<juce::Label*> (t.getParentComponent())) { g.setColour (tinta); g.fillRect (0, h - 2, w, 2); } else { g.setColour (tinta); g.drawRoundedRectangle (1, 1, (float) w - 2, (float) h - 2, (float) h / 2 - 1, 2.0f); } }

// ---------------------------------------------------------------- Escenario
static constexpr float horizonte = 128;

void Escenario::persona (juce::Graphics& g, float x, float pie, float r, float lejos, float boca, int quien, float giro, bool adelante) const
{
    // Caras de colores planos, que no son tonos de piel, siempre con ojos y boca en tinta.
    static const juce::Colour caras[] { juce::Colour (0xffffcf4a), juce::Colour (0xfffff4ee), Pinta::naranja, juce::Colour (0xffb7a2ff), juce::Colour (0xff7fd6c2) };
    static const juce::Colour ropas[] { Pinta::tinta, juce::Colour (0xffd9376a), juce::Colour (0xfffff4ee), Pinta::naranja, juce::Colour (0xff7a1c3a) };
    static const juce::Colour pelajes[] { Pinta::tinta, juce::Colour (0xffd9376a), juce::Colour (0xff7a1c3a) };
    Azar a ((uint32_t) quien + 77); const int ic = (int) (a.sig() % 5), pelo = (int) (a.sig() % 5); int ir = (int) (a.sig() % 5); if (caras[ic] == ropas[ir]) ir = 0;
    auto velo = [&] (juce::Colour c) { return c.interpolatedWith (Pinta::rosa, juce::jlimit (0.0f, 0.8f, lejos)); };
    const auto cara = velo (adelante ? Pinta::rosa : caras[ic]), ropa = velo (adelante ? Pinta::tinta : ropas[ir]), pelos = velo (pelajes[a.sig() % 3]), rasgo = velo (Pinta::tinta);
    const float y = pie - 3.0f * r;
    g.setColour (Pinta::tinta.withAlpha (0.13f * (1 - 0.6f * lejos))); g.fillEllipse (x - r * 1.15f, pie - r * 0.22f, r * 2.3f, r * 0.44f);
    g.setColour (ropa); juce::Path cuerpo; cuerpo.addRoundedRectangle (x - r * 0.95f, y + r * 0.72f, r * 1.9f, r * 2.28f, r * 0.9f, r * 0.9f, true, true, false, false); g.fillPath (cuerpo);
    const juce::Graphics::ScopedSaveState guarda (g); g.addTransform (juce::AffineTransform::rotation (giro, x, y + r));
    const bool detalle = r > 8 && ! adelante; if (detalle && pelo == 1) { g.setColour (pelos); g.fillEllipse (x - r * 0.42f, y - r * 1.55f, r * 0.84f, r * 0.84f); } // rodete
    if (detalle && pelo == 2) { g.setColour (pelos); g.fillRoundedRectangle (x - r * 1.14f, y - r * 1.06f, r * 2.28f, r * 2.0f, r * 1.0f); }                          // pelo largo
    g.setColour (cara); g.fillEllipse (x - r, y - r, 2 * r, 2 * r); if (adelante) { g.setColour (ropa); g.drawEllipse (x - r, y - r, 2 * r, 2 * r, 3.0f); }
    if (detalle && pelo >= 2) { juce::Path f; const float alto = pelo == 3 ? 0.15f : 0.42f; f.addCentredArc (x, y, r * 1.03f, r * 1.03f, 0, -1.25f, 1.25f, true); f.quadraticTo (x, y - r * (0.35f + alto), x - r * 1.03f * std::sin (1.25f), y - r * 1.03f * std::cos (1.25f)); f.closeSubPath(); g.setColour (pelos); g.fillPath (f); }
    if (detalle && pelo == 4) { g.setColour (pelos); g.fillRoundedRectangle (x - r * 0.1f, y - r * 0.72f, r * 1.45f, r * 0.2f, r * 0.1f); }                       // gorra
    const float grito = p.valor (kGrito) / 100, aire = p.valor (kAire) / 100, ojo = r * 0.13f, oy = y - r * 0.12f; g.setColour (rasgo);
    if (r > 7)
        for (float lado : { -1.0f, 1.0f })
        {
            const float ox = x + lado * r * 0.38f; const bool parpadea = (cuadro + quien * 37) % 131 < 4;
            if (parpadea || (boca > 0.6f && grito > 0.3f)) g.fillRoundedRectangle (ox - ojo * 1.2f, oy - ojo * 0.25f, ojo * 2.4f, ojo * 0.5f, ojo * 0.25f); else g.fillEllipse (ox - ojo, oy - ojo, 2 * ojo, 2 * ojo);
            if (grito > 0.3f) g.drawLine (ox - lado * r * 0.2f, oy - r * 0.2f, ox + lado * r * 0.2f, oy - r * 0.36f, r * 0.09f);
        }
    // Boca: ancha al gritar, chiquita al susurrar.
    const float bw = r * (0.36f + 0.16f * grito - 0.17f * aire), bh = r * (0.05f + boca * (0.36f + 0.12f * grito - 0.2f * aire)); g.fillEllipse (x - bw, y + r * 0.42f - bh, 2 * bw, 2 * bh);
}

void Escenario::paint (juce::Graphics& g)
{
    float v[kTotal]; for (int i = 0; i < kTotal; ++i) v[i] = p.valor (i);
    const float w = (float) getWidth(), h = (float) getHeight(); const bool solo = p.original->getValue() > 0.5f; const int n = (int) v[kClones]; g.fillAll (Pinta::rosa);
    // El lugar: arcos que se multiplican con la duración y se marcan con la cantidad de reverb.
    const int arcos = 1 + (int) std::lround (v[kLugar]); for (int i = arcos; i >= 1; --i) { const float rx = 70.0f + 62.0f * (float) i, ry = juce::jmin (horizonte - 8.0f, 30.0f + 14.0f * (float) i); juce::Path a; a.startNewSubPath (w / 2 - rx, horizonte); a.addCentredArc (w / 2, horizonte, rx, ry, 0, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi); g.setColour (Pinta::rosaPiso.withAlpha (solo ? 0.0f : 0.15f + 0.85f * v[kReverb] / 100)); g.strokePath (a, juce::PathStrokeType (3.0f)); }
    g.setColour (Pinta::rosaPiso); g.fillRect (0.0f, horizonte, w, h - horizonte);
    g.setColour (Pinta::tinta); g.setFont (dynamic_cast<Pinta&> (getLookAndFeel()).letra (50, true)); g.drawText (u8 ("Gentío"), 30, 12, 300, 60, juce::Justification::centredLeft);
    struct Uno { float x, pie, r, d; int i; }; std::vector<Uno> todos; todos.reserve ((size_t) n);
    const float r0 = juce::jlimit (15.0f, 40.0f, 40.0f * std::pow (10.0f / (float) juce::jmax (8, n), 0.45f)) * std::exp2 (-v[kGarganta] / 16);
    for (int i = 0; i < n; ++i)
    {
        const auto c = rasgos (i, v); const float d = juce::jmin (1.0f, c.dist * 0.85f + (float) ((i * 7) % 5) * 0.055f), r = r0 * std::exp2 (-c.form / 9) * (1 - 0.6f * d), lado = w / 2 - r0 * 1.3f;
        todos.push_back ({ w / 2 + c.pan * lado * (1 - 0.18f * d), horizonte + 14 + (h + r0 * 0.9f - horizonte - 14) * std::pow (1 - d, 1.25f), r, d, i });
    }
    std::sort (todos.begin(), todos.end(), [] (const Uno& a, const Uno& b) { return a.pie < b.pie; });
    const float ebrio = juce::jlimit (0.0f, 1.0f, (v[kDesafinacion] - 20) / 130), t = (float) cuadro / 30;
    for (const auto& u : todos) { const float lv = solo ? 0.0f : juce::jmin (1.0f, suave[u.i] * 2.4f), giro = (0.05f + 0.22f * ebrio) * std::sin (t * (1.1f + 0.07f * (float) (u.i % 7)) + (float) u.i * 1.7f) * juce::jmin (1.0f, lv * 3); persona (g, u.x, u.pie - lv * u.r * 0.22f, u.r, solo ? 0.8f : 0.75f * u.d, lv, u.i, giro, false); }
    // Tu voz, al frente. Crece con "Tu voz adelante".
    if (const float yo = solo ? 1.0f : v[kVozAdelante] / 100; yo > 0.01f) { float lv = 0; for (float s : suave) lv = juce::jmax (lv, s); persona (g, w / 2, h + 62 - 24 * yo, 34 + 20 * yo, 0.55f * (1 - yo), juce::jmin (1.0f, lv * 2), 0, 0, true); }
}

bool Escenario::avanzar()
{
    bool mueve = false; for (int i = 0; i < maxClones; ++i) { const float n = p.niveles[i].load(), a = suave[i]; suave[i] = n > a ? a + (n - a) * 0.7f : a * 0.8f; if (suave[i] < 0.0005f) suave[i] = 0; mueve |= std::abs (suave[i] - a) > 0.0008f; }
    ++cuadro; return mueve || cuadro % 4 == 0; // quietos, igual parpadean
}

void Escenario::mouseDown (const juce::MouseEvent&) { arrastra = true; desde[0] = p.valor (kAncho); desde[1] = p.valor (kDistancia); par (kAncho)->beginChangeGesture(); par (kDistancia)->beginChangeGesture(); setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
void Escenario::mouseDrag (const juce::MouseEvent& e)
{
    const auto d = e.getOffsetFromDragStart(); const float lado = e.getMouseDownX() < getWidth() / 2 ? -1.0f : 1.0f; auto pone = [this] (int c, float v) { par (c)->setValueNotifyingHost (par (c)->convertTo0to1 (juce::jlimit (0.0f, 100.0f, v))); };
    pone (kAncho, desde[0] + lado * (float) d.x * 0.25f); pone (kDistancia, desde[1] - (float) d.y * 0.5f);
}
void Escenario::mouseUp (const juce::MouseEvent&) { if (! arrastra) return; arrastra = false; par (kAncho)->endChangeGesture(); par (kDistancia)->endChangeGesture(); setMouseCursor (juce::MouseCursor::NormalCursor); }
void Escenario::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& d) { rueda += d.deltaY * (d.isReversed ? -1.0f : 1.0f) * 8; const int pasos = (int) rueda; if (pasos == 0) return; rueda -= (float) pasos; p.ponerControl (kClones, juce::jlimit (2.0f, 60.0f, p.valor (kClones) + (float) pasos)); }

// ---------------------------------------------------------------- Teclado y medidor
const char* Teclado::nombre (int t) { static const char* n[] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" }; return n[t]; }
static bool esNegra (int t) { return t == 1 || t == 3 || t == 6 || t == 8 || t == 10; }
juce::Rectangle<float> Teclado::zona (int t) const { static constexpr float x[] = { 0, 0.68f, 1, 1.68f, 2, 3, 3.68f, 4, 4.68f, 5, 5.68f, 6 }; const float w = (float) getWidth() / 7, h = (float) getHeight(); return esNegra (t) ? juce::Rectangle<float> (x[t] * w, 0, w * 0.64f, h * 0.58f) : juce::Rectangle<float> (x[t] * w + 1, 0, w - 2, h); }
int Teclado::tecla (juce::Point<float> q) const { for (bool negras : { true, false }) for (int t = 0; t < 12; ++t) if (esNegra (t) == negras && zona (t).contains (q)) return t; return -1; }
bool Teclado::keyPressed (const juce::KeyPress& k) { const int d = k == juce::KeyPress::rightKey ? 1 : k == juce::KeyPress::leftKey ? 11 : 0; if (! d || ! isEnabled()) return false; p.ponerControl (kTonica, (float) (((int) p.valor (kTonica) + d) % 12)); return true; }

void Teclado::paint (juce::Graphics& g)
{
    const float a = isEnabled() ? 1.0f : 0.35f; auto suave = [a] (juce::Colour c) { return Pinta::naranja.interpolatedWith (c, a); }; const int elegida = (int) p.valor (kTonica); const auto& f = dynamic_cast<Pinta&> (getLookAndFeel());
    for (bool negras : { false, true }) for (int t = 0; t < 12; ++t) if (esNegra (t) == negras)
    {
        const auto r = zona (t); const bool es = t == elegida && isEnabled(); juce::Path q; q.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 5, 5, false, false, true, true);
        if (negras) { g.setColour (Pinta::naranja); g.strokePath (q, juce::PathStrokeType (3.0f)); }
        g.setColour (suave (es ? juce::Colour (0xffd9376a) : negras ? Pinta::tinta : juce::Colour (0xfffff4ee))); g.fillPath (q);
        if (es && ! negras) { g.setColour (juce::Colour (0xfffff4ee)); g.setFont (f.letra (12.5f, true)); g.drawText (nombre (t), r.withTop (r.getBottom() - 19), juce::Justification::centred); }
    }
    if (hasKeyboardFocus (true)) { g.setColour (Pinta::tinta); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1), 5, 2); }
}

bool Medidor::avanzar()
{
    bool mueve = false;
    for (int c = 0; c < 2; ++c) { const float db = juce::Decibels::gainToDecibels (p.salida[c].load(), -60.0f), n = juce::jlimit (0.0f, 1.0f, (db + 48) / 48), a = nivel[c], b = pico[c]; nivel[c] = n > a ? n : juce::jmax (n, a - 0.03f); if (n >= pico[c]) { pico[c] = n; espera[c] = 30; } else if (--espera[c] < 0) pico[c] = juce::jmax (nivel[c], pico[c] - 0.02f); mueve |= a != nivel[c] || b != pico[c]; }
    return mueve;
}
void Medidor::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(); for (int c = 0; c < 2; ++c) { const float y = (float) c * 11; g.setColour (Pinta::tinta.withAlpha (0.28f)); g.fillRoundedRectangle (0, y, w, 7, 3.5f); if (nivel[c] > 0.03f) { g.setColour (Pinta::tinta); g.fillRoundedRectangle (0, y, w * nivel[c], 7, 3.5f); } if (pico[c] > 0.03f) { g.setColour (pico[c] > 0.985f ? juce::Colour (0xffd4002a) : juce::Colour (0xfffff4ee)); g.fillRoundedRectangle (juce::jmin (w - 4, w * pico[c] - 2), y - 1, 4, 9, 2); } }
}

// ---------------------------------------------------------------- Hojas
void Editor::Velo::paint (juce::Graphics& g)
{
    g.fillAll (Pinta::tinta.withAlpha (0.72f)); if (dentro != nullptr) { g.setColour (Pinta::rosa); g.fillRoundedRectangle (dentro->getBounds().expanded (14).toFloat(), 22); }
}
void Editor::abrirHoja (std::unique_ptr<juce::Component> c)
{
    velo.dentro = std::move (c); velo.addAndMakeVisible (*velo.dentro); velo.dentro->setCentrePosition (ancho / 2, alto / 2); velo.setVisible (true); velo.toFront (false); velo.repaint(); velo.dentro->grabKeyboardFocus();
}
void Editor::cerrarHoja()
{
    velo.setVisible (false); // Se destruye después: quien llama puede ser un botón de la propia hoja.
    juce::MessageManager::callAsync ([yo = juce::Component::SafePointer<Editor> (this)] { if (yo != nullptr && ! yo->velo.isVisible()) yo->velo.dentro.reset(); });
}

/** Pide un nombre y guarda el preset. */
struct HojaGuardar : juce::Component
{
    HojaGuardar (Pinta& f, std::function<juce::String (const juce::String&)> g, std::function<void()> c) : pinta (f), guardar (std::move (g)), cerrar (std::move (c))
    {
        setSize (380, 176); addAndMakeVisible (nombre); nombre.setTitle ("Nombre del preset"); nombre.setFont (f.letra (17, false)); nombre.setIndents (16, 10); nombre.setInputRestrictions (30); nombre.setBounds (12, 52, 356, 42);
        for (auto* b : { &si, &no }) addAndMakeVisible (*b); si.setBounds (12, 126, 120, 40); no.setBounds (142, 126, 120, 40); no.onClick = [this] { cerrar(); }; nombre.onEscapeKey = [this] { cerrar(); }; si.onClick = nombre.onReturnKey = [this] { error = guardar (nombre.getText().trim()); if (error.isEmpty()) cerrar(); else repaint(); };
        setFocusContainerType (FocusContainerType::keyboardFocusContainer);
    }
    void focusGained (FocusChangeType) override { nombre.grabKeyboardFocus(); }
    void paint (juce::Graphics& g) override { g.setColour (Pinta::tinta); g.setFont (pinta.letra (24, true)); g.drawText ("Guardar preset", 12, 8, 356, 34, juce::Justification::centredLeft); g.setFont (pinta.letra (14, false)); g.drawFittedText (error, 14, 96, 352, 28, juce::Justification::centredLeft, 2); }
    Pinta& pinta; std::function<juce::String (const juce::String&)> guardar; std::function<void()> cerrar; juce::TextEditor nombre; juce::TextButton si { "Guardar" }, no { "Cancelar" }; juce::String error;
};

// ---------------------------------------------------------------- Editor
struct Columna { const char* titulo; std::vector<int> cs; };
static const std::vector<Columna>& columnas()
{
    static const std::vector<Columna> c { { "La gente", { kClones, kDesafinacion, kDesorden, kVibrato, kVariedad } }, { "La garganta", { kGarganta, kGrito, kAire, kEses } }, { "Las notas", {} },
                                          { "El lugar", { kDistancia, kAncho, kLugar, kReverb } }, { "La mezcla", { kVozAdelante, kSalida } } };
    return c;
}
static constexpr int xColumna = 32, anchoColumna = 182, pasoColumna = 203;

static const char* ayudas[kTotal] = { "Cuántas voces cantan.", "Qué tan lejos de la nota se va cada clon.", "Cuánto se atrasa cada clon.", "Cada clon vibra a su propia velocidad.", "Qué tan distintas son las voces entre sí.",
    "Agranda o achica a los cantantes sin cambiar la nota.", "Cuánto fuerzan la voz.", "Pasa de cantar a susurrar.", "Cuántos clones pronuncian las eses y las consonantes.", "Qué notas canta el coro.", "", "",
    "Qué tan lejos están.", "Cuánto se abren a los costados.", "Cuánto dura la reverb.", "Cuánta reverb hay.", "Tu voz original, delante del coro.", "Volumen de salida." };
static const char* ayudaGeneral = "Arrastrá a la gente para abrirla o alejarla. Con la rueda sumás o sacás clones.";

Editor::Editor (Procesador& q) : AudioProcessorEditor (q), p (q)
{
    setLookAndFeel (&pinta); addAndMakeVisible (fondo); fondo.addAndMakeVisible (escenario); escenario.setBounds (0, 0, ancho, yPresets); escenario.setComponentID (u8 (ayudaGeneral)); escenario.setTitle ("Los clones");
    armarControles();
    fondo.addAndMakeVisible (original); original.setBounds (ancho - 32 - 190, 24, 190, 38); original.setClickingTogglesState (true); original.setComponentID ("Compara con la voz sin procesar."); unirOriginal = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.estado, "original", original);
    int x = 24; auto poneGrupo = [&] (const juce::String& t) { auto* b = grupos.add (new juce::TextButton (t)); const int i = grupos.size() - 1; b->getProperties().set ("liso", true); b->setColour (juce::TextButton::buttonColourId, Pinta::rosa); fondo.addAndMakeVisible (b); const int w = juce::GlyphArrangement::getStringWidthInt (pinta.letra (15, true), t) + 24; b->setBounds (x, yPresets + 8, w, 32); x += w + 4; b->onClick = [this, i] { grupo = i; armarPresets(); }; };
    for (int i = 0; i < numPresets; ++i) if (i == 0 || juce::String (u8 (presets[i].grupo)) != u8 (presets[i - 1].grupo)) poneGrupo (u8 (presets[i].grupo));
    poneGrupo ("Tuyos");
    for (auto* b : { &antes, &despues, &guardar, &licencia }) { fondo.addAndMakeVisible (*b); b->setColour (juce::TextButton::buttonColourId, Pinta::rosa); b->setColour (juce::TextButton::buttonOnColourId, Pinta::tinta); }
    antes.setBounds (ancho - 32 - 178, yPresets + 8, 34, 32); despues.setBounds (ancho - 32 - 140, yPresets + 8, 34, 32); guardar.setBounds (ancho - 32 - 98, yPresets + 8, 98, 32); licencia.setBounds (ancho - 40 - 190, yPie + 3, 190, 24); licencia.setComponentID (u8 ("Activa Gentío en este equipo.")); licencia.onClick = [this] { abrirHoja (std::make_unique<PanelLicencia> ([this] { cerrarHoja(); })); }; estadoLicencia->recargar(); refrescarLicencia();
    antes.setTitle ("Preset anterior"); antes.setComponentID ("Preset anterior."); despues.setTitle ("Preset siguiente"); despues.setComponentID ("Preset siguiente."); guardar.setComponentID ("Guarda estos controles como un preset tuyo.");
    antes.onClick = [this] { saltar (-1); }; despues.onClick = [this] { saltar (1); }; guardar.onClick = [this] { pedirNombre(); };
    fondo.addChildComponent (velo); velo.setBounds (0, 0, ancho, alto); fondo.addMouseListener (this, true); pista = u8 (ayudaGeneral); vistoPreset = "\n"; refrescar();
    const float escala = juce::jlimit (0.7f, 2.0f, (float) (double) p.estado.state.getProperty ("ventana", 1.0)); // antes de setResizeLimits, que ya cambia el tamaño
    setWantsKeyboardFocus (true); setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) ancho / alto); setResizeLimits (ancho * 7 / 10, alto * 7 / 10, ancho * 2, alto * 2);
    setSize (juce::roundToInt (ancho * escala), juce::roundToInt (alto * escala)); startTimerHz (30);
}

Editor::~Editor() { stopTimer(); fondo.removeMouseListener (this); velo.dentro.reset(); setLookAndFeel (nullptr); }

void Editor::resized() { const double e = (double) getWidth() / ancho; fondo.setTransform (juce::AffineTransform::scale ((float) e)); fondo.setBounds (0, 0, ancho, alto); p.estado.state.setProperty ("ventana", e, nullptr); }

void Editor::armarControles()
{
    for (int c = 0; c < 5; ++c)
    {
        int y = yControles + 46; const int x = xColumna + c * pasoColumna, w = anchoColumna;
        for (int i : columnas()[(size_t) c].cs)
        {
            const auto nombre = u8 (controles[i].nombre); lugar[i] = { x, y, w, 20 }; auto& s = deslizar[i]; s = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox); fondo.addAndMakeVisible (*s); s->setBounds (x - 1, y + 17, w + 2, 22); s->setTitle (nombre); s->setComponentID (u8 (ayudas[i])); s->setScrollWheelEnabled (false); s->setWantsKeyboardFocus (true);
            unirS[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.estado, controles[i].id, *s); s->setDoubleClickReturnValue (true, controles[i].inicial);
            auto& l = valores[i]; l = std::make_unique<juce::Label>(); fondo.addAndMakeVisible (*l); l->setBounds (x + w - 100, y, 100, 20); l->setFont (pinta.letra (15, false)); l->setBorderSize ({ 0, 0, 0, 0 }); l->setJustificationType (juce::Justification::centredRight); l->setEditable (true, true, false); l->setComponentID (u8 (ayudas[i]) + u8 (" Tocá el número para escribirlo.")); l->setTitle (nombre);
            l->onEditorShow = [this, i] { if (auto* e = valores[i]->getCurrentTextEditor()) { const float v = p.valor (i); e->setJustification (juce::Justification::centredRight); e->setText (juce::String (v, controles[i].paso < 1 ? 1 : 0), false); e->selectAll(); } };
            l->onTextChange = [this, i] { const auto t = valores[i]->getText().replaceCharacter (',', '.').retainCharacters ("0123456789.-"); if (t.containsAnyOf ("0123456789")) p.ponerControl (i, juce::jlimit (controles[i].min, controles[i].max, t.getFloatValue())); valores[i]->setText (texto (i, p.valor (i)), juce::dontSendNotification); };
            y += 41;
        }
        if (c == 2)
        {
            fondo.addAndMakeVisible (notas); notas.addItemList (dynamic_cast<juce::AudioParameterChoice*> (p.estado.getParameter ("notas"))->choices, 1); notas.setBounds (x, y - 2, w, 34); notas.setTitle ("Notas"); notas.setComponentID (u8 (ayudas[kNotas])); unirNotas = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.estado, "notas", notas);
            for (juce::Component* k : { (juce::Component*) &teclado, (juce::Component*) &mayor, (juce::Component*) &menor, (juce::Component*) &detectada }) fondo.addAndMakeVisible (k);
            teclado.setBounds (x, y + 42, w, 62); mayor.setBounds (x, y + 114, w / 2 - 4, 32); menor.setBounds (x + w / 2 + 4, y + 114, w / 2 - 4, 32); detectada.setBounds (x, y + 154, w, 32); teclado.setComponentID (u8 ("La tónica de tu canción.")); mayor.setComponentID (u8 ("La escala de tu canción.")); menor.setComponentID (u8 ("La escala de tu canción.")); detectada.setComponentID ("La tonalidad que se escucha en tu voz. Tocá para usarla.");
            mayor.onClick = [this] { p.ponerControl (kEscala, 0); }; menor.onClick = [this] { p.ponerControl (kEscala, 1); };
            detectada.onClick = [this] { if (const int t = p.tonalidad; t >= 0) { p.ponerControl (kTonica, (float) (t % 12)); p.ponerControl (kEscala, t < 12 ? 0.0f : 1.0f); } };
        }
        if (c == 4) { fondo.addAndMakeVisible (medidor); medidor.setBounds (x, y + 10, w, 20); medidor.setComponentID ("Nivel de salida, izquierda y derecha."); }
    }
}

juce::String Editor::texto (int i, float v)
{
    if (i == kGarganta) return std::abs (v) < 0.01f ? juce::String ("igual") : (v > 0 ? "chica " : "grande ") + juce::String (std::abs (v), 1);
    if (i == kLugar || i == kSalida) return (i == kSalida && v > 0 ? "+" : "") + juce::String (v, 1) + " " + controles[i].unidad;
    return juce::String (juce::roundToInt (v)) + (*controles[i].unidad ? " " + juce::String (controles[i].unidad) : juce::String());
}

void Editor::pintar (juce::Graphics& g)
{
    g.fillAll (Pinta::naranja); g.setColour (Pinta::tinta); g.fillRect (0, yPresets, ancho, yControles - yPresets); g.fillRect (0, yPie, ancho, alto - yPie);
    for (int c = 0; c < 5; ++c)
    {
        const auto& q = columnas()[(size_t) c]; g.setFont (pinta.letra (21, true)); g.drawText (q.titulo, xColumna + c * pasoColumna, yControles + 13, anchoColumna, 26, juce::Justification::centredLeft); g.setFont (pinta.letra (15, true));
        for (int i : q.cs) g.drawText (u8 (controles[i].nombre), lugar[i], juce::Justification::centredLeft);
    }
    g.setColour (Pinta::rosa); g.setFont (pinta.letra (14, false)); g.drawText (pista, 32, yPie, ancho - 270, alto - yPie, juce::Justification::centredLeft);
}

void Editor::armarPresets()
{
    fichas.clear(); int x = 32; const int tope = ancho - 32; const bool tuyos = grupo == grupos.size() - 1; const auto cual = actual();
    for (int i = 0; i < grupos.size(); ++i) grupos[i]->setToggleState (i == grupo, juce::dontSendNotification);
    auto ficha = [&] (const juce::String& n, bool tocado) { auto* b = fichas.add (new juce::TextButton (n + (tocado ? " *" : ""))); b->setColour (juce::TextButton::buttonColourId, Pinta::rosa); b->setColour (juce::TextButton::buttonOnColourId, Pinta::tinta); fondo.addAndMakeVisible (b); const int w = juce::GlyphArrangement::getStringWidthInt (pinta.letra (15, true), b->getButtonText()) + 32; b->setBounds (x, yPresets + 47, w, 32); x += w + 8; return b; };
    if (! tuyos) { for (int i = 0; i < numPresets; ++i) if (u8 (presets[i].grupo) == grupos[grupo]->getButtonText()) { const auto n = u8 (presets[i].nombre); const bool es = n == cual; auto* b = ficha (n, es && vistoTocado); b->setToggleState (es, juce::dontSendNotification); b->onClick = [this, i, n] { p.ponerValores (presets[i].v, n); }; } }
    else
    {
        propios = p.presetsPropios(); if (propios.isEmpty()) { auto* b = ficha (u8 ("Todavía no guardaste ninguno"), false); b->setEnabled (false); }
        for (int k = 0; k < propios.size(); ++k)
        {
            const auto n = propios[k]; auto* b = ficha (n, false); b->setToggleState (n == cual, juce::dontSendNotification); b->setComponentID (u8 ("Clic derecho para borrarlo.")); b->onClick = [this, n] { if (juce::ModifierKeys::currentModifiers.isPopupMenu()) menuPropio (n); else p.abrirPreset (n); };
            if (b->getRight() > tope - (k + 1 < propios.size() ? 76 : 0)) // no entran más: el resto va en un menú
            {
                fichas.removeLast(); b = ficha ("...", false); b->setBounds (tope - 64, yPresets + 47, 64, 32); b->setTitle (u8 ("Más presets tuyos"));
                b->onClick = [this, k] { juce::PopupMenu m; m.setLookAndFeel (&pinta); for (int j = k; j < propios.size(); ++j) m.addItem (propios[j], [this, n2 = propios[j]] { p.abrirPreset (n2); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (fichas.getLast()).withParentComponent (this)); }; break;
            }
        }
    }
    if (velo.isVisible()) velo.toFront (false);
}

void Editor::menuPropio (const juce::String& n)
{
    juce::PopupMenu m; m.setLookAndFeel (&pinta); m.addItem ("Borrar \"" + n + "\"", [this, n] { Procesador::carpeta().getChildFile (n + ".gentio").moveToTrash(); armarPresets(); });
    m.addItem ("Abrir la carpeta", [] { Procesador::carpeta().revealToUser(); }); m.showMenuAsync (juce::PopupMenu::Options().withParentComponent (this));
}

void Editor::saltar (int pasos)
{
    juce::StringArray todos; for (const auto& q : presets) todos.add (u8 (q.nombre)); todos.addArray (p.presetsPropios());
    int k = todos.indexOf (actual()); if (k < 0) k = pasos > 0 ? -1 : 0; k = (k + pasos + todos.size()) % todos.size(); if (k < numPresets) p.ponerValores (presets[k].v, todos[k]); else p.abrirPreset (todos[k]);
}

void Editor::pedirNombre()
{
    abrirHoja (std::make_unique<HojaGuardar> (pinta, [this] (const juce::String& n) -> juce::String
    {
        if (n.isEmpty()) return u8 ("Escribí un nombre."); for (const auto& q : presets) if (u8 (q.nombre).equalsIgnoreCase (n)) return u8 ("Ese nombre ya es de un preset de fábrica. Elegí otro.");
        if (! p.guardarPreset (n)) return "No se pudo guardar en " + Procesador::carpeta().getFullPathName(); vistoPreset = "\n"; return {};
    }, [this] { cerrarHoja(); }));
}

bool Editor::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey && velo.isVisible()) { cerrarHoja(); return true; } return false; }
void Editor::mouseEnter (const juce::MouseEvent& e) { for (auto* c = e.eventComponent; c != nullptr && c != &fondo; c = c->getParentComponent()) if (c->getComponentID().isNotEmpty()) { pista = c->getComponentID(); fondo.repaint (0, yPie, ancho, alto - yPie); return; } }
void Editor::mouseExit (const juce::MouseEvent&) { pista = u8 (ayudaGeneral); fondo.repaint (0, yPie, ancho, alto - yPie); }

void Editor::refrescar()
{
    for (int i = 0; i < kTotal; ++i) if (valores[i] && ! valores[i]->isBeingEdited()) valores[i]->setText (texto (i, p.valor (i)), juce::dontSendNotification);
    const auto nombre = actual(); bool tocado = false, propio = true; // El asterisco avisa que moviste algo después de elegir el preset.
    for (int i = 0; i < numPresets; ++i) if (u8 (presets[i].nombre) == nombre) { propio = false; for (int j = 0; j < 15; ++j) tocado |= std::abs (p.valor (controlesDePreset[j]) - presets[i].v[j]) > 0.01f; }
    if (nombre != vistoPreset || tocado != vistoTocado)
    {
        const bool otro = nombre != vistoPreset; vistoPreset = nombre; vistoTocado = tocado;
        if (otro) { if (propio && p.presetsPropios().contains (nombre)) grupo = grupos.size() - 1; for (const auto& q : presets) if (u8 (q.nombre) == nombre) for (int k = 0; k < grupos.size(); ++k) if (grupos[k]->getButtonText() == u8 (q.grupo)) grupo = k; } armarPresets();
    }
    const bool esc = gentio::notas[(int) p.valor (kNotas)].usaEscala; for (juce::Component* k : { (juce::Component*) &teclado, (juce::Component*) &mayor, (juce::Component*) &menor }) k->setEnabled (esc);
    mayor.setToggleState (esc && p.valor (kEscala) < 0.5f, juce::dontSendNotification); menor.setToggleState (esc && p.valor (kEscala) > 0.5f, juce::dontSendNotification); teclado.repaint();
    const int t = p.tonalidad; vistaTonalidad = t; detectada.setEnabled (esc && t >= 0); detectada.setButtonText (t < 0 ? juce::String (u8 ("Cantá para detectarla")) : "Usar " + juce::String (Teclado::nombre (t % 12)) + (t < 12 ? " mayor" : " menor"));
}

void Editor::refrescarLicencia()
{
    licencia.setVisible (estadoLicencia->exigida());
    licencia.setButtonText (estadoLicencia->activada() ? juce::String ("Licencia") : p.enPausa ? u8 ("Pausa de la demo: activar") : juce::String ("Demo: activar")); // setButtonText no redibuja si no cambia
}

void Editor::timerCallback()
{
    refrescarLicencia();
    bool cambio = actual() != vistoPreset || vistaTonalidad != p.tonalidad; for (int i = 0; i < kTotal; ++i) if (const float v = p.valor (i); v != vistos[i]) { vistos[i] = v; cambio = true; }
    if (cambio) refrescar(); if (escenario.avanzar() || cambio) escenario.repaint(); if (medidor.avanzar()) medidor.repaint();
}
