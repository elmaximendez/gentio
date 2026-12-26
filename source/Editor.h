#pragma once

#include "Procesador.h"

/** Colores y letra de Gentío: rosa, naranja y tinta. */
class Pinta : public juce::LookAndFeel_V4
{
public:
    Pinta();
    juce::Font letra (float alto, bool gruesa) const;
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return letra (15.0f, true); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return letra (15.0f, true); }
    juce::Font getPopupMenuFont() override { return letra (16.0f, false); }
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    int getSliderThumbRadius (juce::Slider&) override { return 9; }
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

    static inline const juce::Colour rosa { 0xffffc4d3 }, naranja { 0xffff7a3d }, tinta { 0xff2a0a14 };

private:
    juce::Typeface::Ptr media, negra;
};

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Procesador&);
    ~Editor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (Pinta::naranja); }

private:
    struct Hoja : juce::Component { explicit Hoja (Editor& d) : e (d) {} void paint (juce::Graphics& g) override { e.pintar (g); } void resized() override {} Editor& e; };
    struct Gente : juce::Component { explicit Gente (Procesador& q) : p (q) { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics&) override; Procesador& p; float suave[gentio::maxClones] {}; };

    void timerCallback() override;
    void pintar (juce::Graphics&);
    void acomodar();
    void menuPresets();
    void pedirNombre();
    void saltar (int pasos);
    static juce::String texto (int control, float v);

    static constexpr int ancho = 1000, alto = 660, altoRosa = 330;
    Procesador& p; Pinta pinta; Hoja hoja { *this }; Gente gente { p };
    juce::TextButton preset, antes { "<" }, despues { ">" }, guardar { "Guardar" }, original { "Solo la voz original" }, detectar;
    std::unique_ptr<juce::Slider> deslizar[gentio::kTotal]; std::unique_ptr<juce::ComboBox> elegir[gentio::kTotal]; juce::Rectangle<int> lugar[gentio::kTotal];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> unirS[gentio::kTotal]; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> unirC[gentio::kTotal];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> unirOriginal; std::unique_ptr<juce::AlertWindow> dialogo; juce::TooltipWindow ayuda { this, 600 }; float vistos[gentio::kTotal] {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};
