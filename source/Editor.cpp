#include "Editor.h"

#include <BinaryData.h>

using namespace gentio;

// ---------------------------------------------------------------- Pinta
Pinta::Pinta()
{
    media = juce::Typeface::createSystemTypefaceFor (BinaryData::SpaceGroteskMedium_ttf, BinaryData::SpaceGroteskMedium_ttfSize);
    negra = juce::Typeface::createSystemTypefaceFor (BinaryData::SpaceGroteskBold_ttf, BinaryData::SpaceGroteskBold_ttfSize);
    for (int id : { (int) juce::PopupMenu::backgroundColourId, (int) juce::AlertWindow::backgroundColourId, (int) juce::TooltipWindow::backgroundColourId, (int) juce::TextEditor::backgroundColourId, (int) juce::PopupMenu::highlightedTextColourId }) setColour (id, rosa);
    for (int id : { (int) juce::PopupMenu::textColourId, (int) juce::PopupMenu::headerTextColourId, (int) juce::PopupMenu::highlightedBackgroundColourId, (int) juce::AlertWindow::textColourId, (int) juce::AlertWindow::outlineColourId, (int) juce::TooltipWindow::textColourId, (int) juce::TextEditor::textColourId, (int) juce::TextEditor::outlineColourId, (int) juce::TextEditor::focusedOutlineColourId, (int) juce::ComboBox::textColourId, (int) juce::ComboBox::arrowColourId, (int) juce::CaretComponent::caretColourId }) setColour (id, tinta);
}

juce::Font Pinta::letra (float a, bool gruesa) const { return juce::Font (juce::FontOptions (gruesa ? negra : media).withHeight (a)); }
juce::Typeface::Ptr Pinta::getTypefaceForFont (const juce::Font& f) { return f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName() ? (f.isBold() ? negra : media) : LookAndFeel_V4::getTypefaceForFont (f); }

void Pinta::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool sobre, bool apretado)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f); const float a = b.isEnabled() ? 1.0f : 0.45f; g.setColour (tinta.withAlpha (a));
    if (b.getToggleState() || apretado) g.fillRoundedRectangle (r, r.getHeight() / 2);
    else { if (sobre) { g.setColour (tinta.withAlpha (0.12f)); g.fillRoundedRectangle (r, r.getHeight() / 2); g.setColour (tinta.withAlpha (a)); } g.drawRoundedRectangle (r, r.getHeight() / 2, 2.0f); }
}

void Pinta::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool apretado)
{
    g.setFont (letra (15.0f, true)); g.setColour (b.getToggleState() || apretado ? rosa : tinta.withAlpha (b.isEnabled() ? 1.0f : 0.6f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (10, 2), juce::Justification::centred, 2, 0.9f);
}

void Pinta::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    const float cy = (float) y + (float) h / 2; g.setColour (tinta); g.fillRoundedRectangle ((float) x - 9, cy - 1.5f, (float) w + 18, 3.0f, 1.5f);
    const float r = s.isMouseOverOrDragging() ? 10.0f : 9.0f; g.fillEllipse (pos - r, cy - r, 2 * r, 2 * r);
}

void Pinta::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    g.setColour (tinta); g.drawRoundedRectangle (1, 1, (float) w - 2, (float) h - 2, (float) h / 2 - 1, 2.0f);
    juce::Path f; const float x = (float) w - 20, y = (float) h / 2; f.startNewSubPath (x - 5, y - 2.5f); f.lineTo (x, y + 2.5f); f.lineTo (x + 5, y - 2.5f); g.strokePath (f, juce::PathStrokeType (2.0f));
}
void Pinta::positionComboBoxText (juce::ComboBox& c, juce::Label& l) { l.setBounds (8, 1, c.getWidth() - 36, c.getHeight() - 2); l.setFont (letra (15.0f, true)); }

// ---------------------------------------------------------------- Gente
void Editor::Gente::paint (juce::Graphics& g)
{
    float v[kTotal]; for (int i = 0; i < kTotal; ++i) v[i] = p.valor (i);
    const int n = (int) v[kClones]; const bool solo = p.original->getValue() > 0.5f;
    const float w = (float) getWidth(), h = (float) getHeight(), r0 = juce::jmax (6.0f, 40.0f * std::pow (12.0f / (float) juce::jmax (8, n), 0.42f)) * std::exp2 (-v[kGarganta] / 14);
    struct Uno { float x, y, r, d; int i; }; std::vector<Uno> todos;
    for (int i = 0; i < n; ++i) { const auto c = rasgos (i, v); todos.push_back ({ w / 2 + c.pan * (w / 2 - r0 - 4), h - r0 * 1.5f - juce::jmin (1.0f, c.dist + (float) ((i * 7) % 5) * 0.07f) * (h - r0 * 3), r0 * std::exp2 (-c.form / 9) * (1 - 0.45f * c.dist), c.dist, i }); }
    std::sort (todos.begin(), todos.end(), [] (const Uno& a, const Uno& b) { return a.y < b.y; });
    for (const auto& u : todos)
    {
        const float lv = solo ? 0.0f : juce::jmin (1.0f, suave[u.i] * 2.2f), y = u.y - lv * u.r * 0.35f, a = lv * 0.42f + 0.07f;
        g.setColour (Pinta::tinta.withAlpha (solo ? 0.2f : 1 - 0.55f * u.d)); g.fillEllipse (u.x - u.r, y - u.r, 2 * u.r, 2 * u.r);
        g.setColour (Pinta::naranja.withAlpha (solo ? 0.3f : 1.0f)); g.fillEllipse (u.x - u.r * 0.42f, y + u.r * (0.25f - a), u.r * 0.84f, 2 * a * u.r);
    }
}

// ---------------------------------------------------------------- Editor
struct Grupo { const char* titulo; std::vector<int> cs; };
static const std::vector<Grupo>& grupos()
{
    static const std::vector<Grupo> g { { "La gente", { kClones, kDesafinacion, kDesorden, kVibrato, kVariedad } }, { "La garganta", { kGarganta, kGrito, kAire, kEses } },
                                        { "Las notas", { kNotas, kTonica, kEscala } }, { "El lugar", { kDistancia, kAncho, kLugar, kReverb, kVozAdelante, kSalida } } };
    return g;
}

static const char* ayudas[kTotal] = { "Cuántas voces cantan", "Qué tan lejos de la nota se va cada clon", "Cuánto se atrasa cada clon", "Cada clon vibra a su propia velocidad", "Qué tan distintas son las voces entre sí",
    "Achica o agranda a los cantantes sin cambiar la nota", "Cuánto fuerzan la voz", "Pasa de cantar a susurrar", "Cuántos clones pronuncian las eses y consonantes", "Qué notas canta el coro", "Tónica de la canción", "Escala de la canción",
    "Qué tan lejos están", "Cuánto se abren a los costados", "Duración de la reverb", "Cantidad de reverb", "Tu voz original, al frente", "Volumen de salida" };

Editor::Editor (Procesador& q) : AudioProcessorEditor (q), p (q)
{
    setLookAndFeel (&pinta); addAndMakeVisible (hoja); hoja.addAndMakeVisible (gente);
    for (int i = 0; i < kTotal; ++i)
    {
        if (i == kNotas || i == kTonica || i == kEscala)
        {
            auto& c = elegir[i]; c = std::make_unique<juce::ComboBox>(); c->addItemList (dynamic_cast<juce::AudioParameterChoice*> (p.estado.getParameter (controles[i].id))->choices, 1); hoja.addAndMakeVisible (*c); c->setTooltip (u8 (ayudas[i])); c->setTitle (u8 (controles[i].nombre));
            unirC[i] = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.estado, controles[i].id, *c);
        }
        else
        {
            auto& s = deslizar[i]; s = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox); hoja.addAndMakeVisible (*s); s->setTooltip (u8 (ayudas[i])); s->setTitle (u8 (controles[i].nombre)); s->setScrollWheelEnabled (false);
            unirS[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.estado, controles[i].id, *s); s->setDoubleClickReturnValue (true, controles[i].inicial);
        }
        vistos[i] = p.valor (i);
    }
    for (auto* b : { &preset, &antes, &despues, &guardar, &original, &detectar }) hoja.addAndMakeVisible (*b);
    original.setClickingTogglesState (true); unirOriginal = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.estado, "original", original);
    preset.onClick = [this] { menuPresets(); }; antes.onClick = [this] { saltar (-1); }; despues.onClick = [this] { saltar (1); }; guardar.onClick = [this] { pedirNombre(); };
    antes.setTitle ("Preset anterior"); despues.setTitle ("Preset siguiente");
    detectar.onClick = [this] { const int t = p.tonalidad; if (t >= 0) { p.ponerControl (kTonica, (float) (t % 12)); p.ponerControl (kEscala, t < 12 ? 0.0f : 1.0f); } };
    acomodar(); setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) ancho / alto); setResizeLimits (ancho * 7 / 10, alto * 7 / 10, ancho * 2, alto * 2); setSize (ancho, alto); timerCallback(); startTimerHz (30);
}

Editor::~Editor() { stopTimer(); dialogo.reset(); setLookAndFeel (nullptr); }

void Editor::resized() { hoja.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) ancho)); hoja.setBounds (0, 0, ancho, alto); }

void Editor::acomodar()
{
    antes.setBounds (356, 26, 40, 40); preset.setBounds (402, 26, 220, 40); despues.setBounds (628, 26, 40, 40); guardar.setBounds (676, 26, 98, 40); original.setBounds (782, 26, 186, 40);
    gente.setBounds (32, 80, ancho - 64, altoRosa - 88);
    for (int c = 0; c < 4; ++c)
    {
        int y = altoRosa + 50; const int x = 32 + c * 238, w = 222;
        for (int i : grupos()[(size_t) c].cs) { lugar[i] = { x, y, w, 20 }; if (elegir[i]) { elegir[i]->setBounds (x, y + 22, w, 36); y += 66; } else { deslizar[i]->setBounds (x, y + 18, w, 24); y += 44; } }
        if (c == 2) detectar.setBounds (x, y + 2, w, 44);
    }
}

juce::String Editor::texto (int i, float v)
{
    if (i == kGarganta) return v == 0 ? u8 ("como la tuya") : v > 0 ? u8 ("más chica ") + juce::String (v, 1) : u8 ("más grande ") + juce::String (-v, 1);
    if (i == kLugar || i == kSalida) return juce::String (v, 1) + " " + controles[i].unidad;
    return juce::String (juce::roundToInt (v)) + (*controles[i].unidad ? " " + juce::String (controles[i].unidad) : juce::String());
}

void Editor::pintar (juce::Graphics& g)
{
    g.fillAll (Pinta::naranja); g.setColour (Pinta::rosa); g.fillRect (0, 0, ancho, altoRosa); g.setColour (Pinta::tinta);
    g.setFont (pinta.letra (52, true)); g.drawText (u8 ("Gentío"), 30, 16, 300, 58, juce::Justification::centredLeft);
    for (int c = 0; c < 4; ++c)
    {
        const auto& q = grupos()[(size_t) c]; g.setFont (pinta.letra (22, true)); g.drawText (q.titulo, 32 + c * 238, altoRosa + 16, 222, 26, juce::Justification::centredLeft);
        for (int i : q.cs) if (! elegir[i] || elegir[i]->isVisible()) { g.setFont (pinta.letra (15.5f, true)); g.drawText (u8 (controles[i].nombre), lugar[i], juce::Justification::centredLeft); if (deslizar[i]) { g.setFont (pinta.letra (15.5f, false)); g.drawText (texto (i, p.valor (i)), lugar[i], juce::Justification::centredRight); } }
    }
}

void Editor::timerCallback()
{
    bool cambio = false, tocado = false; for (int i = 0; i < kTotal; ++i) if (const float v = p.valor (i); v != vistos[i]) { vistos[i] = v; cambio = true; }
    // El nombre del preset vale mientras los controles sigan como él los dejó.
    auto nombre = p.estado.state.getProperty ("preset").toString();
    for (const auto& q : presets) if (u8 (q.nombre) == nombre) for (int j = 0; j < 15; ++j) tocado |= std::abs (p.valor (controlesDePreset[j]) - q.v[j]) > 0.01f;
    if (nombre.isEmpty()) nombre = "Presets"; else if (tocado) nombre << " *"; preset.setButtonText (nombre);
    const bool esc = notas[(int) p.valor (kNotas)].usaEscala; if (elegir[kTonica]->isVisible() != esc) { elegir[kTonica]->setVisible (esc); elegir[kEscala]->setVisible (esc); detectar.setVisible (esc); cambio = true; }
    const int t = p.tonalidad; detectar.setEnabled (t >= 0); detectar.setButtonText (t < 0 ? juce::String ("Detectar de la voz") : "Usar " + elegir[kTonica]->getItemText (t % 12) + (t < 12 ? " mayor" : " menor") + ", detectada en la voz");
    bool mueve = false; for (int i = 0; i < maxClones; ++i) { const float n = p.niveles[i].load(), a = gente.suave[i]; gente.suave[i] = n > a ? n : a * 0.8f; mueve |= std::abs (gente.suave[i] - a) > 0.001f; }
    if (cambio) hoja.repaint (0, altoRosa, ancho, alto - altoRosa); if (cambio || mueve || original.getToggleState() != gente.getProperties()["solo"].operator bool()) { gente.getProperties().set ("solo", original.getToggleState()); gente.repaint(); }
}

void Editor::menuPresets()
{
    juce::PopupMenu m; const auto actual = p.estado.state.getProperty ("preset").toString(); juce::String grupo; juce::PopupMenu sub;
    for (int i = 0; i < numPresets; ++i)
    {
        if (u8 (presets[i].grupo) != grupo) { if (grupo.isNotEmpty()) m.addSubMenu (grupo, sub); sub.clear(); grupo = u8 (presets[i].grupo); }
        const auto n = u8 (presets[i].nombre); sub.addItem (n, true, n == actual, [this, i, n] { p.ponerValores (presets[i].v, n); });
    }
    m.addSubMenu (grupo, sub); sub.clear();
    for (const auto& n : p.presetsPropios()) sub.addItem (n, true, n == actual, [this, n] { p.abrirPreset (n); });
    m.addSeparator(); m.addSubMenu ("Tuyos", sub, sub.getNumItems() > 0); m.addItem ("Abrir la carpeta de presets", [] { Procesador::carpeta().createDirectory(); Procesador::carpeta().revealToUser(); });
    m.setLookAndFeel (&pinta); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (preset).withParentComponent (this));
}

void Editor::saltar (int pasos)
{
    const auto actual = p.estado.state.getProperty ("preset").toString(); int k = pasos > 0 ? -1 : 0; for (int i = 0; i < numPresets; ++i) if (u8 (presets[i].nombre) == actual) k = i;
    k = (k + pasos + numPresets) % numPresets; p.ponerValores (presets[k].v, u8 (presets[k].nombre));
}

void Editor::pedirNombre()
{
    dialogo = std::make_unique<juce::AlertWindow> ("Guardar preset", juce::String(), juce::MessageBoxIconType::NoIcon, this); dialogo->setLookAndFeel (&pinta); dialogo->addTextEditor ("nombre", {}, "Nombre");
    dialogo->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey)); dialogo->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    dialogo->enterModalState (true, juce::ModalCallbackFunction::create ([yo = juce::Component::SafePointer<Editor> (this)] (int r)
    {
        if (yo == nullptr || yo->dialogo == nullptr) return; const auto n = yo->dialogo->getTextEditorContents ("nombre").trim(); yo->dialogo->setVisible (false); juce::String error;
        if (r == 1 && n.isNotEmpty())
        {
            for (const auto& q : presets) if (u8 (q.nombre).equalsIgnoreCase (n)) error = u8 ("Ese nombre ya es de un preset de fábrica. Elegí otro.");
            if (error.isEmpty() && ! yo->p.guardarPreset (n)) error = "No se pudo guardar el preset en " + Procesador::carpeta().getFullPathName();
        }
        if (error.isNotEmpty()) juce::AlertWindow::showAsync (juce::MessageBoxOptions().withTitle ("Guardar preset").withMessage (error).withButton ("Entendido", 0).withAssociatedComponent (yo.getComponent()), static_cast<juce::ModalComponentManager::Callback*> (nullptr));
    }), false);
}
