#pragma once

#include <juce_cryptography/juce_cryptography.h>
#include <juce_events/juce_events.h>

/** Activación de Gentío con la clave que entrega Gumroad.

    Se conecta una sola vez por equipo; después alcanza con el archivo guardado. Todo lo que hay acá es
    público (el código del producto también): no lleva ninguna clave secreta.
    Hay una sola por proceso (SharedResourcePointer), así activar una instancia activa todas. */
class Licencia : public juce::ChangeBroadcaster, private juce::Thread
{
public:
    // Código del producto en Gumroad. Mientras esté vacío no hay demo ni activación: el plugin funciona completo.
    static constexpr const char* productoGumroad = "fgrHi4veGRInnRZXzf32ow==";
    static constexpr const char* paginaCompra = "https://melodist4284.gumroad.com/l/gentio";
    static constexpr int equiposPorClave = 3;

    struct Respuesta { int estado = 0; juce::String texto; }; // estado 0: no hubo conexión
    using Consulta = std::function<Respuesta (const juce::URL&)>;

    Licencia();
    Licencia (const juce::File& archivo, const juce::String& producto, Consulta); // para las pruebas
    ~Licencia() override;

    bool exigida() const { return producto.isNotEmpty(); }
    bool activada() const { return activa.load(); }
    bool completo() const { return ! exigida() || activada(); } // se puede llamar desde el hilo de audio
    bool consultando() const { return ocupada.load(); }

    /** Verifica la clave en segundo plano y avisa con un ChangeMessage al terminar. */
    void activar (const juce::String& clave);
    /** Lee la activación guardada, por si se activó desde otro DAW. */
    void recargar();

    juce::String mensaje() const; // último error, o vacío
    juce::String clave() const;   // la guardada en este equipo, aunque ya no valga
    static juce::String ocultar (const juce::String& clave);

private:
    void run() override;
    juce::String verificar (const juce::String& clave); // devuelve el error, o vacío si quedó activada
    Respuesta porInternet (const juce::URL&);
    static juce::String firma (const juce::String& clave);

    const juce::File archivo; const juce::String producto; Consulta consulta;
    juce::CriticalSection llave; juce::String pedida, guardada, error; juce::WebInputStream* conexion = nullptr;
    std::atomic<bool> activa { false }, ocupada { false };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Licencia)
};
