#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "Licencia.h"
#include "Motor.h"

inline juce::String u8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

class Procesador : public juce::AudioProcessor
{
public:
    Procesador();

    void prepareToPlay (double sr, int) override;
    void releaseResources() override {}
    void reset() override { pideReinicio = true; }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Gentio"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.5; }
    // Los presets van en la ventana: algunos DAW pisan la sesión si se los declara como programas.
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Gentio"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return original; }

    void ponerValores (const float* quince, const juce::String& nombre);
    void ponerControl (int control, float valor);
    float valor (int control) const { return crudo[control]->load(); }
    juce::StringArray presetsPropios() const;
    bool guardarPreset (const juce::String& nombre);
    bool abrirPreset (const juce::String& nombre);
    static juce::File carpeta();

    juce::AudioProcessorValueTreeState estado;
    juce::RangedAudioParameter* original = nullptr;
    std::atomic<float> niveles[gentio::maxClones] {};
    std::atomic<int> tonalidad { -1 };
    std::atomic<float> salida[2] {};        // pico del último bloque, para el medidor
    std::atomic<bool> enPausa { false }; // la demo calló el coro
    static constexpr int demoSuena = 45, demoCalla = 5; // segundos
    void licenciaDePrueba (bool completa) { forzada = completa ? 1 : 0; } // solo para tests/

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout parametros();
    std::atomic<float>* crudo[gentio::kTotal] {};
    std::unique_ptr<gentio::Motor> motor = std::make_unique<gentio::Motor>();
    std::vector<float> mono;
    std::atomic<bool> pideReinicio { false };
    int cuenta = 0;
    juce::SharedResourcePointer<Licencia> licencia;
    std::atomic<int> forzada { -1 };
    juce::int64 tocadas = 0; // muestras procesadas en demo
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Procesador)
};
