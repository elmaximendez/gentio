// Activación con un Gumroad de mentira: no usa internet ni toca la licencia de este equipo.
#include "../source/Licencia.h"
#include "../source/Procesador.h"
#include <iostream>

static int fallas = 0;
static void ver (bool ok, const juce::String& q) { std::cout << (ok ? "ok    " : "FALLA ") << q << std::endl; fallas += ! ok; }

namespace
{
struct Gumroad
{
    int usos = 0, estado = 200, consultas = 0; juce::String extra; bool otroEnElMedio = false;
    Licencia::Respuesta operator() (const juce::URL& u)
    {
        ++consultas; if (estado != 200) return { estado, R"({"success":false})" };
        const auto i = u.getParameterNames().indexOf ("increment_uses_count"); const bool sumar = u.getParameterValues()[i] == "true";
        if (sumar) usos += otroEnElMedio ? 2 : 1;
        return { 200, "{\"success\":true,\"uses\":" + juce::String (usos) + ",\"purchase\":{\"refunded\":false" + extra + "}}" };
    }
};
void esperar (Licencia& l) { for (int i = 0; i < 500 && l.consultando(); ++i) juce::Thread::sleep (10); }
}

int pruebasDeLicencia()
{
    const juce::TemporaryFile temporal (".xml"); const auto archivo = temporal.getFile(); const juce::String clave = "0A1B2C3D-4E5F6071-8293A4B5-C6D7E8F9";
    const auto probar = [&] (Gumroad& g, const juce::String& c) { Licencia l (archivo, "producto", std::ref (g)); l.activar (c); esperar (l); return std::pair (l.activada(), l.mensaje()); };
    const auto rechaza = [&] (Gumroad g, const juce::String& c, const juce::String& dice, int consultas, const juce::String& caso) { archivo.deleteFile(); const auto r = probar (g, c); ver (! r.first && r.second.contains (dice) && g.consultas == consultas && ! archivo.existsAsFile(), caso); };

    { Licencia l (archivo, "", {}); ver (l.completo() && ! l.exigida(), "sin producto configurado funciona completo"); }
    { Licencia l (archivo, "producto", {}); ver (! l.completo(), "con producto y sin clave es demo"); }
    rechaza ({}, "hola que tal", "no parece", 0, "un texto cualquiera no llega a Gumroad");
    { Gumroad g; g.estado = 404; rechaza (g, clave, "no reconoce", 1, "rechaza una clave inexistente"); }
    { Gumroad g; g.estado = 0; rechaza (g, clave, "internet", 1, "avisa si no hay internet"); }
    { Gumroad g; g.estado = 503; rechaza (g, clave, "minutos", 1, "avisa si Gumroad falla"); }
    { Gumroad g; g.extra = ",\"refunded\":true"; rechaza (g, clave, "devuelta", 1, "rechaza una compra devuelta"); }
    { Gumroad g; g.extra = ",\"disputed\":true,\"dispute_won\":false"; rechaza (g, clave, "devuelta", 1, "rechaza una compra en disputa"); }
    { Gumroad g; g.usos = 3; rechaza (g, clave, "3 equipos", 1, "rechaza el cuarto equipo sin sumarlo"); }
    { Gumroad g; g.usos = 2; g.otroEnElMedio = true; rechaza (g, clave, "3 equipos", 2, "rechaza si otro equipo ocupó el último lugar"); }
    { Gumroad g; g.usos = 3; g.extra = ",\"quantity\":2"; ver (probar (g, clave).first, "dos licencias compradas valen por seis equipos"); archivo.deleteFile(); }

    Gumroad g; const auto r = probar (g, "  " + clave.toLowerCase() + "\n"); ver (r.first && r.second.isEmpty() && g.usos == 1, "activa con una clave buena y suma un equipo");
    { Gumroad nadie; nadie.estado = 0; Licencia l (archivo, "producto", std::ref (nadie)); ver (l.completo() && l.clave() == clave && nadie.consultas == 0, "al reabrir sigue activado sin internet"); }
    { auto x = juce::parseXML (archivo); x->setAttribute ("equipo", juce::SHA256 (juce::String ("otro").toUTF8()).toHexString()); x->writeTo (archivo); Licencia l (archivo, "producto", {}); ver (! l.completo() && l.clave() == clave, "el archivo copiado de otro equipo no activa"); }

    { // La demo calla el coro 5 segundos cada 45.
        Procesador p; p.setPlayConfigDetails (2, 2, 48000, 480); p.prepareToPlay (48000, 480); p.licenciaDePrueba (false); juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer m; int pausa = 0, primera = -1;
        for (int i = 0; i < 10000; ++i) { b.clear(); p.processBlock (b, m); if (p.enPausa) { ++pausa; if (primera < 0) primera = i; } }
        ver (primera == 4500 && pausa == 1000, "la demo suena 45 s y calla 5"); p.licenciaDePrueba (true); p.processBlock (b, m); ver (! p.enPausa, "activado no se calla nunca"); }
    return fallas;
}
