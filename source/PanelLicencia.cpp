#include "PanelLicencia.h"

PanelLicencia::PanelLicencia (std::function<void()> alCerrar)
{
    for (auto* c : std::initializer_list<juce::Component*> { &clave, &pegar, &aceptar, &comprar, &cerrar }) addChildComponent (*c);
    clave.setTitle ("Clave de Gumroad"); clave.setInputRestrictions (64); clave.setSelectAllWhenFocused (true); clave.setIndents (12, 0); clave.setJustification (juce::Justification::centredLeft);
    clave.onReturnKey = [this] { activar(); }; aceptar.onClick = [this] { activar(); };
    // Algunos DAW se quedan con Ctrl+V: el botón pega igual.
    pegar.onClick = [this] { clave.setText (juce::SystemClipboard::getTextFromClipboard().trim(), false); };
    comprar.onClick = [] { juce::URL (Licencia::paginaCompra).launchInDefaultBrowser(); };
    cerrar.onClick = alCerrar; clave.onEscapeKey = std::move (alCerrar);
    licencia->recargar(); if (! licencia->activada()) clave.setText (licencia->clave(), false);
    licencia->addChangeListener (this); setFocusContainerType (FocusContainerType::keyboardFocusContainer); setSize (460, 300); mostrar();
}

PanelLicencia::~PanelLicencia() { licencia->removeChangeListener (this); }

void PanelLicencia::activar() { if (clave.getText().trim().isNotEmpty()) licencia->activar (clave.getText()); }

void PanelLicencia::mostrar()
{
    const bool lista = licencia->activada(), espera = licencia->consultando();
    for (auto* c : std::initializer_list<juce::Component*> { &clave, &pegar, &aceptar }) { c->setVisible (! lista); c->setEnabled (! espera); }
    comprar.setVisible (! lista && *Licencia::paginaCompra != 0); cerrar.setVisible (true);
    aceptar.setButtonText (espera ? "Verificando..." : "Activar"); repaint();
}

void PanelLicencia::resized()
{
    clave.setBounds (28, 132, 304, 40); pegar.setBounds (342, 132, 90, 40);
    aceptar.setBounds (28, 236, 150, 40); comprar.setBounds (188, 236, 110, 40); cerrar.setBounds (342, 236, 90, 40);
}

void PanelLicencia::paint (juce::Graphics& g)
{
    g.fillAll (Pinta::rosa); g.setColour (Pinta::tinta);
    const auto* pinta = dynamic_cast<Pinta*> (&getLookAndFeel()); const auto letra = [&] (float a, bool gruesa) { return pinta != nullptr ? pinta->letra (a, gruesa) : juce::Font (juce::FontOptions (a)); };
    const bool lista = licencia->activada(); const auto aviso = licencia->mensaje();
    g.setFont (letra (28, true)); g.drawText (lista ? u8 ("Gentío está activado") : u8 ("Activar Gentío"), 28, 22, 404, 36, juce::Justification::centredLeft);
    g.setFont (letra (15.5f, false));
    g.drawFittedText (lista ? u8 ("Clave ") + Licencia::ocultar (licencia->clave()) + u8 (". Funciona sin internet en este equipo.")
                            : u8 ("En la demo, el coro se calla 5 segundos cada 45 y queda tu voz sola. Pegá la clave que te llegó con la compra para sacar el límite."),
                      28, 64, 404, 58, juce::Justification::topLeft, 3, 1.0f);
    g.setFont (letra (15.5f, aviso.isNotEmpty()));
    g.drawFittedText (aviso.isNotEmpty() ? aviso : lista ? juce::String() : u8 ("Se conecta a internet una sola vez. Una clave sirve para ") + juce::String (Licencia::equiposPorClave) + " equipos.",
                      28, 182, 404, 44, juce::Justification::topLeft, 2, 1.0f);
}
