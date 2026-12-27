#include "Procesador.h"

#include "Editor.h"

using namespace gentio;

juce::AudioProcessorValueTreeState::ParameterLayout Procesador::parametros()
{
    static const char* tonos[] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < kTotal; ++i)
    {
        const auto& c = controles[i]; const juce::ParameterID id (c.id, 1); const auto nombre = u8 (c.nombre);
        juce::StringArray op;
        if (i == kNotas) for (const auto& n : notas) op.add (u8 (n.nombre));
        if (i == kTonica) op = juce::StringArray (tonos, 12);
        if (i == kEscala) op = { "Mayor", "Menor" };
        if (! op.isEmpty()) l.add (std::make_unique<juce::AudioParameterChoice> (id, nombre, op, (int) c.inicial));
        else l.add (std::make_unique<juce::AudioParameterFloat> (id, nombre, juce::NormalisableRange<float> (c.min, c.max, c.paso), c.inicial, juce::AudioParameterFloatAttributes().withLabel (c.unidad)));
    }
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID ("original", 1), "Solo la voz original", false));
    return l;
}

Procesador::Procesador()
    : AudioProcessor (BusesProperties().withInput ("Voz", juce::AudioChannelSet::stereo()).withOutput ("Coro", juce::AudioChannelSet::stereo())),
      estado (*this, nullptr, "Gentio", parametros())
{
    for (int i = 0; i < kTotal; ++i) crudo[i] = estado.getRawParameterValue (controles[i].id);
    original = estado.getParameter ("original");
    ponerValores (presets[0].v, u8 (presets[0].nombre));
}

bool Procesador::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto e = b.getMainInputChannelSet();
    return b.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && (e == juce::AudioChannelSet::mono() || e == juce::AudioChannelSet::stereo());
}

void Procesador::prepareToPlay (double sr, int bloque)
{
    mono.assign ((size_t) juce::jmax (64, bloque), 0.0f);
    for (int i = 0; i < kTotal; ++i) motor->p[i] = crudo[i]->load();
    motor->solo = original->getValue() > 0.5f;
    motor->preparar (sr);
    setLatencySamples (motor->latencia());
}

void Procesador::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals sinDenormales;
    if (pideReinicio.exchange (false)) motor->reiniciar();
    for (int i = 0; i < kTotal; ++i) motor->p[i] = crudo[i]->load();
    const int entradas = getMainBusNumInputChannels(), n = b.getNumSamples();
    const bool completo = forzada < 0 ? licencia->completo() : forzada == 1;
    if (! completo) { const double s = std::fmod ((double) tocadas / getSampleRate(), demoSuena + demoCalla); enPausa = s >= demoSuena; tocadas += n; } else enPausa = false;
    motor->solo = original->getValue() > 0.5f || enPausa;
    for (int a = 0; a < n;)
    {
        const int m = juce::jmin (n - a, (int) mono.size());
        juce::FloatVectorOperations::copy (mono.data(), b.getReadPointer (0, a), m);
        if (entradas > 1) { juce::FloatVectorOperations::add (mono.data(), b.getReadPointer (1, a), m); juce::FloatVectorOperations::multiply (mono.data(), 0.5f, m); }
        motor->procesar (mono.data(), b.getWritePointer (0, a), b.getWritePointer (1, a), m); a += m;
    }
    for (int c = 0; c < 2; ++c) salida[c].store (b.getMagnitude (c, 0, n), std::memory_order_relaxed);
    for (int i = 0; i < maxClones; ++i) niveles[i].store (motor->nivel[i], std::memory_order_relaxed);
    if (++cuenta % 40 == 0) tonalidad = motor->tonalidad();
}

void Procesador::ponerControl (int i, float v)
{
    auto* q = estado.getParameter (controles[i].id); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture();
}

void Procesador::ponerValores (const float* v, const juce::String& nombre)
{
    for (int j = 0; j < 15; ++j) ponerControl (controlesDePreset[j], v[j]);
    estado.state.setProperty ("preset", nombre, nullptr);
}

juce::File Procesador::carpeta() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Gentio").getChildFile ("Presets"); }

juce::StringArray Procesador::presetsPropios() const
{
    juce::StringArray l; for (const auto& f : carpeta().findChildFiles (juce::File::findFiles, false, "*.gentio")) l.add (f.getFileNameWithoutExtension()); l.sortNatural(); return l;
}

bool Procesador::guardarPreset (const juce::String& pedido)
{
    const auto nombre = juce::File::createLegalFileName (pedido.trim()); if (nombre.isEmpty() || ! carpeta().createDirectory()) return false;
    juce::XmlElement x ("GentioPreset"); for (int c : controlesDePreset) x.setAttribute (controles[c].id, valor (c));
    if (! x.writeTo (carpeta().getChildFile (nombre + ".gentio"))) return false;
    estado.state.setProperty ("preset", nombre, nullptr); return true;
}

bool Procesador::abrirPreset (const juce::String& nombre)
{
    const auto x = juce::parseXML (carpeta().getChildFile (nombre + ".gentio")); if (x == nullptr || ! x->hasTagName ("GentioPreset")) return false;
    float v[15]; for (int j = 0; j < 15; ++j) { const auto& c = controles[controlesDePreset[j]]; v[j] = juce::jlimit (c.min, c.max, (float) x->getDoubleAttribute (c.id, c.inicial)); }
    ponerValores (v, nombre); return true;
}

void Procesador::getStateInformation (juce::MemoryBlock& m) { if (auto x = estado.copyState().createXml()) copyXmlToBinary (*x, m); }

void Procesador::setStateInformation (const void* d, int n)
{
    if (auto x = getXmlFromBinary (d, n)) if (x->hasTagName (estado.state.getType())) estado.replaceState (juce::ValueTree::fromXml (*x));
}

juce::AudioProcessorEditor* Procesador::createEditor() { return new Editor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Procesador(); }
