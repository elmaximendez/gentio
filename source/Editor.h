#pragma once

#include "Procesador.h"

/** Colores, letra y formas de Gentío. */
class Pinta : public juce::LookAndFeel_V4
{
public:
    Pinta();
    juce::Font letra (float alto, bool gruesa) const;
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return letra (15.0f, true); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return letra (15.0f, true); }
    juce::Font getPopupMenuFont() override { return letra (16.0f, false); }
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    int getSliderThumbRadius (juce::Slider&) override { return 8; }
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawTextEditorOutline (juce::Graphics&, int, int, juce::TextEditor&) override;

    static inline const juce::Colour rosa { 0xffffc4d3 }, rosaPiso { 0xffff9fb8 }, naranja { 0xffff7a3d }, tinta { 0xff2a0a14 };

private:
    juce::Typeface::Ptr media, negra;
};

/** Los clones, de pie en el lugar. Arrastrar cambia el ancho y la distancia; la rueda, cuántos son. */
class Escenario : public juce::Component
{
public:
    explicit Escenario (Procesador& q) : p (q) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool avanzar();                 // un cuadro; devuelve si algo se movió

private:
    void persona (juce::Graphics&, float x, float pie, float r, float lejos, float boca, int quien, float giro, bool adelante) const;
    juce::RangedAudioParameter* par (int c) const { return p.estado.getParameter (gentio::controles[c].id); }
    Procesador& p; float suave[gentio::maxClones] {}, desde[2] {}, rueda = 0; int cuadro = 0; bool arrastra = false;
};

/** Una octava de piano para elegir la tónica. */
class Teclado : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Teclado (Procesador& q) : p (q) { setTitle (u8 ("Tónica")); setWantsKeyboardFocus (true); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { if (const int t = tecla (e.position); isEnabled() && t >= 0) p.ponerControl (gentio::kTonica, (float) t); }
    bool keyPressed (const juce::KeyPress&) override;
    static const char* nombre (int t);

private:
    juce::Rectangle<float> zona (int t) const;
    int tecla (juce::Point<float>) const;
    Procesador& p;
};

class Medidor : public juce::Component
{
public:
    explicit Medidor (Procesador& q) : p (q) {}
    void paint (juce::Graphics&) override;
    bool avanzar();

private:
    Procesador& p; float nivel[2] {}, pico[2] {}; int espera[2] {};
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Procesador&);
    ~Editor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (Pinta::tinta); }
    bool keyPressed (const juce::KeyPress&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    /** Muestra un componente centrado sobre la ventana oscurecida. Se cierra con Esc o tocando afuera. */
    void abrirHoja (std::unique_ptr<juce::Component> contenido);
    void cerrarHoja();

    juce::TextButton licencia;      // pie de la ventana, a la derecha; oculto hasta que se use
    Pinta pinta;

    static constexpr int ancho = 1060, alto = 720, yPresets = 344, yControles = 434, yPie = 690;

private:
    struct Fondo : juce::Component { explicit Fondo (Editor& d) : e (d) {} void paint (juce::Graphics& g) override { e.pintar (g); } Editor& e; };
    struct Velo : juce::Component
    {
        explicit Velo (Editor& d) : e (d) { setAlwaysOnTop (true); }
        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override { e.cerrarHoja(); }
        Editor& e; std::unique_ptr<juce::Component> dentro;
    };

    void timerCallback() override;
    void pintar (juce::Graphics&);
    void armarControles();
    void armarPresets();
    void menuPropio (const juce::String& nombre);
    void pedirNombre();
    void saltar (int pasos);
    void refrescar();
    void refrescarLicencia();
    juce::String actual() const { return p.estado.state.getProperty ("preset").toString(); }
    static juce::String texto (int control, float v);

    Procesador& p; Fondo fondo { *this }; Escenario escenario { p }; Teclado teclado { p }; Medidor medidor { p }; Velo velo { *this };
    juce::TextButton original { "Solo la voz original" }, guardar { "Guardar" }, antes { "<" }, despues { ">" }, detectada, mayor { "Mayor" }, menor { "Menor" };
    juce::OwnedArray<juce::TextButton> grupos, fichas; juce::StringArray propios; int grupo = 0;
    std::unique_ptr<juce::Slider> deslizar[gentio::kTotal]; std::unique_ptr<juce::Label> valores[gentio::kTotal]; juce::ComboBox notas; juce::Rectangle<int> lugar[gentio::kTotal];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> unirS[gentio::kTotal]; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> unirNotas;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> unirOriginal;
    float vistos[gentio::kTotal] {}; juce::String pista, vistoPreset; bool vistoTocado = false; int vistaTonalidad = -2;
    juce::SharedResourcePointer<Licencia> estadoLicencia;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};
