#pragma once

#include "Editor.h"
#include "Licencia.h"

/** Pantalla de activación. La ventana del plugin la muestra encima de todo; usa su Pinta. */
class PanelLicencia : public juce::Component, private juce::ChangeListener
{
public:
    explicit PanelLicencia (std::function<void()> cerrar);
    ~PanelLicencia() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void focusGained (FocusChangeType) override { if (clave.isVisible()) clave.grabKeyboardFocus(); }

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { mostrar(); }
    void mostrar();
    void activar();

    juce::SharedResourcePointer<Licencia> licencia;
    juce::TextEditor clave; juce::TextButton pegar { "Pegar" }, aceptar { "Activar" }, comprar { "Comprar" }, cerrar { "Cerrar" };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanelLicencia)
};
