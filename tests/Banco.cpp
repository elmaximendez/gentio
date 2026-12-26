// Abre el plugin sin DAW: procesa audio, prueba la sesión y saca una captura de la ventana.
#include "../source/Editor.h"
#include <iostream>

static int fallas = 0;
static void ver (bool ok, const juce::String& q) { std::cout << (ok ? "ok    " : "FALLA ") << q << std::endl; fallas += ! ok; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "capturas"); dir.createDirectory();
    Procesador p; juce::MidiBuffer midi; juce::AudioBuffer<float> b (2, 512); p.setPlayConfigDetails (2, 2, 48000, 512);
    auto correr = [&] (int bloques) { double e = 0, f = 0; for (int k = 0; k < bloques; ++k) { for (int i = 0; i < 512; ++i) { f += 220.0 / 48000; if (f >= 1) f -= 1; const float v = (float) (0.35 * (1 - 2 * f)); b.setSample (0, i, v); b.setSample (1, i, v); } p.processBlock (b, midi); if (k > bloques / 2) e += b.getRMSLevel (0, 0, 512); } return e / (bloques / 2); };
    for (int i : { 0, 3, 7 })
    {
        const auto& q = gentio::presets[i]; p.ponerValores (q.v, u8 (q.nombre)); p.prepareToPlay (48000, 512); ver (correr (200) > 0.01, "suena " + u8 (q.nombre));
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); const auto foto = e->createComponentSnapshot (e->getLocalBounds(), true, 1.5f); const auto f = dir.getChildFile ("gentio-" + juce::String (i) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (foto, o);
    }
    ver (p.getLatencySamples() == 4800, "latencia declarada: " + juce::String (p.getLatencySamples()));
    juce::MemoryBlock m; p.ponerControl (gentio::kClones, 33); p.ponerControl (gentio::kTonica, 7); p.getStateInformation (m); Procesador r; r.setStateInformation (m.getData(), (int) m.getSize()); bool igual = true; for (int i = 0; i < gentio::kTotal; ++i) igual &= std::abs (p.valor (i) - r.valor (i)) < 1e-4f; ver (igual && r.valor (gentio::kClones) == 33, "la sesión se guarda y se abre igual");
    const juce::String nombre = "Prueba del banco"; ver (p.guardarPreset (nombre) && p.presetsPropios().contains (nombre), "guarda un preset propio"); p.ponerControl (gentio::kClones, 5); ver (p.abrirPreset (nombre) && p.valor (gentio::kClones) == 33, "abre un preset propio"); Procesador::carpeta().getChildFile (nombre + ".gentio").deleteFile();
    std::cout << fallas << " fallas" << std::endl; return fallas;
}
