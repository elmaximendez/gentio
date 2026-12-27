// Abre el plugin sin DAW: procesa audio, prueba la sesión y saca una captura de la ventana.
#include "../source/Editor.h"
#include <iostream>

int pruebasDeLicencia();
static int fallas = 0;
static void ver (bool ok, const juce::String& q) { std::cout << (ok ? "ok    " : "FALLA ") << q << std::endl; fallas += ! ok; }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "capturas"); dir.createDirectory();
    Procesador p; juce::MidiBuffer midi; juce::AudioBuffer<float> b (2, 512); p.setPlayConfigDetails (2, 2, 48000, 512);
    auto correr = [&] (int bloques) { double e = 0, f = 0; for (int k = 0; k < bloques; ++k) { for (int i = 0; i < 512; ++i) { f += 220.0 / 48000; if (f >= 1) f -= 1; const float v = (float) (0.35 * (1 - 2 * f)); b.setSample (0, i, v); b.setSample (1, i, v); } p.processBlock (b, midi); if (k > bloques / 2) e += b.getRMSLevel (0, 0, 512); } return e / (bloques / 2); };
    for (int i : { 0, 3, 7, 12, 17, 21, 23 })
    {
        const auto& q = gentio::presets[i]; p.ponerValores (q.v, u8 (q.nombre)); p.prepareToPlay (48000, 512); ver (correr (200) > 0.01, "suena " + u8 (q.nombre));
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); for (int k = 0; k < 12; ++k) { correr (2); juce::MessageManager::getInstance()->runDispatchLoopUntil (36); }
        const auto foto = e->createComponentSnapshot (e->getLocalBounds(), true, 1.5f); const auto f = dir.getChildFile ("gentio-" + juce::String (i) + ".png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (foto, o);
    }
    {   // La hoja de guardar, abierta desde su botón y con la ventana agrandada.
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); e->setSize (Editor::ancho * 3 / 2, Editor::alto * 3 / 2); static_cast<Editor*> (e.get())->licencia.setButtonText ("Licencia"); static_cast<Editor*> (e.get())->licencia.setVisible (true);
        for (auto* c : e->getChildComponent (0)->getChildren()) if (auto* b = dynamic_cast<juce::TextButton*> (c)) if (b->getButtonText() == "Guardar") b->onClick();
        juce::MessageManager::getInstance()->runDispatchLoopUntil (100); const auto foto = e->createComponentSnapshot (e->getLocalBounds(), true, 0.7f); const auto f = dir.getChildFile ("gentio-hoja.png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (foto, o);
        static_cast<Editor*> (e.get())->cerrarHoja(); e.reset(); Procesador q; q.setPlayConfigDetails (2, 2, 48000, 512); juce::MemoryBlock m; p.getStateInformation (m); q.setStateInformation (m.getData(), (int) m.getSize()); std::unique_ptr<juce::AudioProcessorEditor> e2 (q.createEditor()); ver (e2->getWidth() == Editor::ancho * 3 / 2, "recuerda el tamaño de la ventana");
    }
    {   // La hoja de activación, abierta desde su botón.
        std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); static_cast<Editor*> (e.get())->licencia.onClick(); juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
        const auto foto = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); const auto f = dir.getChildFile ("gentio-licencia.png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (foto, o);
    }
    {   // Con 60 clones, dibujar la ventana no puede trabar al DAW.
        p.ponerValores (gentio::presets[8].v, "Estadio lleno"); std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); juce::Image im (juce::Image::ARGB, e->getWidth(), e->getHeight(), true); const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int k = 0; k < 20; ++k) { juce::Graphics g (im); e->paintEntireComponent (g, false); } const double ms = (juce::Time::getMillisecondCounterHiRes() - t0) / 20; ver (ms < 25, "dibuja la ventana entera en " + juce::String (ms, 1) + " ms");
    }
    ver (p.getLatencySamples() == 4800, "latencia declarada: " + juce::String (p.getLatencySamples()));
    juce::MemoryBlock m; p.ponerControl (gentio::kClones, 33); p.ponerControl (gentio::kTonica, 7); p.getStateInformation (m); Procesador r; r.setStateInformation (m.getData(), (int) m.getSize()); bool igual = true; for (int i = 0; i < gentio::kTotal; ++i) igual &= std::abs (p.valor (i) - r.valor (i)) < 1e-4f; ver (igual && r.valor (gentio::kClones) == 33, "la sesión se guarda y se abre igual");
    const juce::String nombre = "Prueba del banco"; ver (p.guardarPreset (nombre) && p.presetsPropios().contains (nombre), "guarda un preset propio"); p.ponerControl (gentio::kClones, 5); ver (p.abrirPreset (nombre) && p.valor (gentio::kClones) == 33, "abre un preset propio"); Procesador::carpeta().getChildFile (nombre + ".gentio").deleteFile();
    fallas += pruebasDeLicencia();
    std::cout << fallas << " fallas" << std::endl; return fallas;
}
