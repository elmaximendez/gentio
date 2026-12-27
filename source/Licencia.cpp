#include "Licencia.h"

static juce::String t8 (const char* s) { return juce::String (juce::CharPointer_UTF8 (s)); }

static juce::File archivoDeSiempre()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Gentio").getChildFile ("licencia.xml");
}

Licencia::Licencia() : Licencia (archivoDeSiempre(), productoGumroad, {}) {}

Licencia::Licencia (const juce::File& f, const juce::String& p, Consulta c) : Thread ("Licencia de Gentio"), archivo (f), producto (p), consulta (std::move (c))
{
    if (! consulta) consulta = [this] (const juce::URL& u) { return porInternet (u); };
    if (exigida()) recargar();
}

Licencia::~Licencia()
{
    signalThreadShouldExit();
    { const juce::ScopedLock l (llave); if (conexion != nullptr) conexion->cancel(); }
    stopThread (15000);
}

juce::String Licencia::mensaje() const { const juce::ScopedLock l (llave); return error; }
juce::String Licencia::clave() const { const juce::ScopedLock l (llave); return guardada; }
juce::String Licencia::ocultar (const juce::String& c) { return c.length() < 12 ? c : c.substring (0, 4) + t8 ("…") + c.getLastCharacters (4); }

// Ata el archivo a este equipo: copiado a otro no sirve.
juce::String Licencia::firma (const juce::String& c) { return juce::SHA256 ((c + "|" + juce::SystemStats::getUniqueDeviceID() + "|gentio").toUTF8()).toHexString(); }

void Licencia::recargar()
{
    const auto x = juce::parseXML (archivo); if (x == nullptr || ! x->hasTagName ("GentioLicencia")) return;
    const auto c = x->getStringAttribute ("clave");
    { const juce::ScopedLock l (llave); guardada = c; }
    if (! activa && c.isNotEmpty() && x->getStringAttribute ("equipo") == firma (c)) { activa = true; sendChangeMessage(); }
}

void Licencia::activar (const juce::String& c)
{
    if (! exigida() || ocupada.exchange (true)) return;
    stopThread (1000); // el anterior ya terminó: solo lo recoge
    { const juce::ScopedLock l (llave); pedida = c.trim().toUpperCase(); error.clear(); }
    if (! startThread()) { { const juce::ScopedLock l (llave); error = t8 ("No se pudo iniciar la activación. Probá de nuevo."); } ocupada = false; }
    sendChangeMessage();
}

void Licencia::run()
{
    juce::String c; { const juce::ScopedLock l (llave); c = pedida; }
    const auto e = verificar (c); if (threadShouldExit()) return;
    { const juce::ScopedLock l (llave); error = e; } ocupada = false; sendChangeMessage();
}

juce::String Licencia::verificar (const juce::String& c)
{
    if (c.length() < 8 || ! c.containsOnly ("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-")) return t8 ("Esa no parece una clave. Copiala entera del mail de Gumroad.");

    juce::String falla; int usos = 0, limite = equiposPorClave;
    const auto preguntar = [&] (bool sumar)
    {
        const auto r = consulta (juce::URL ("https://api.gumroad.com/v2/licenses/verify").withParameter ("product_id", producto).withParameter ("license_key", c).withParameter ("increment_uses_count", sumar ? "true" : "false"));
        const auto j = juce::JSON::parse (r.texto); const auto compra = j["purchase"];
        if (r.estado == 0) falla = t8 ("No hay conexión con Gumroad. Revisá internet y probá de nuevo.");
        else if (r.estado == 404) falla = t8 ("Gumroad no reconoce esa clave para Gentío. Revisá que esté completa.");
        else if (r.estado != 200 || ! (bool) j["success"] || ! compra.isObject()) falla = t8 ("Gumroad no pudo responder. Probá de nuevo en unos minutos.");
        else if ((bool) compra["refunded"] || (bool) compra["chargebacked"] || ((bool) compra["disputed"] && ! (bool) compra["dispute_won"])) falla = t8 ("Esa compra fue devuelta, así que la clave ya no vale.");
        usos = (int) j["uses"]; limite = equiposPorClave * juce::jmax (1, (int) compra["quantity"]);
        return falla.isEmpty();
    };
    const auto llena = [&] { return t8 ("Esta clave ya se usó en ") + juce::String (limite) + t8 (" equipos. Escribinos para liberar uno."); };

    // Primero sin sumar, para no gastar un equipo si la clave no sirve.
    if (! preguntar (false)) return falla;
    if (usos >= limite) return llena();
    if (threadShouldExit()) return {};
    if (! preguntar (true)) return falla;
    if (usos > limite) return llena(); // otro equipo se activó en el medio

    juce::XmlElement x ("GentioLicencia"); x.setAttribute ("clave", c); x.setAttribute ("equipo", firma (c));
    const bool guardo = archivo.getParentDirectory().createDirectory() && x.writeTo (archivo);
    { const juce::ScopedLock l (llave); guardada = c; } activa = true;
    return guardo ? juce::String() : t8 ("Quedó activado, pero no se pudo guardar: al reabrir el DAW lo va a pedir otra vez.");
}

Licencia::Respuesta Licencia::porInternet (const juce::URL& u)
{
    juce::WebInputStream w (u, true); w.withConnectionTimeout (12000);
    { const juce::ScopedLock l (llave); if (threadShouldExit()) return {}; conexion = &w; }
    Respuesta r; if (w.connect (nullptr)) { r.texto = w.readEntireStreamAsString(); r.estado = w.getStatusCode(); }
    { const juce::ScopedLock l (llave); conexion = nullptr; }
    return r;
}
