#include "../source/Motor.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
using namespace gentio;
static int fallas = 0;
static void ver (bool ok, const char* que, double v = 0) { std::printf ("%s  %s (%.3f)\n", ok ? "ok   " : "FALLA", que, v); fallas += ! ok; }
using V = std::vector<float>;
// Voz de prueba: pulsos con dos formantes; la nota puede cambiar en el tiempo.
template <class F> V voz (double sr, double seg, F hz)
{
    V y ((size_t) (sr * seg)); double ph = 0, z[3][2] = {}; const double fr[3] = { 700, 1150, 2600 }, bw[3] = { 90, 110, 160 };
    for (size_t i = 0; i < y.size(); ++i)
    {
        const double f = hz ((double) i / sr); double s = 0; if (f > 0) { ph += f / sr; if (ph >= 1) { ph -= 1; s = 1; } } double o = 0;
        for (int k = 0; k < 3; ++k) { const double R = std::exp (-tau / 2 * bw[k] / sr), v = s + 2 * R * std::cos (tau * fr[k] / sr) * z[k][0] - R * R * z[k][1]; z[k][1] = z[k][0]; z[k][0] = v; o += v / (k + 1); }
        y[i] = (float) (o * 0.12);
    }
    return y;
}
static double rms (const V& x, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b; ++i) s += x[i] * x[i]; return std::sqrt (s / (double) (b - a)); }
static double tono (const V& x, double sr, double f, size_t a, size_t n) { double re = 0, im = 0; for (size_t i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos (tau * i / n), t = tau * f * i / sr; re += w * x[a + i] * std::cos (t); im += w * x[a + i] * std::sin (t); } return std::sqrt (re * re + im * im); }
// Nota dominante cerca de f, en cents. Más allá de 300 el 5.º armónico se confunde con el 4.º.
static double cents (const V& x, double sr, double f, size_t a, size_t n) { double top = -1, b = 0; for (double c = -300; c <= 300; c += 4) { double s = 0; for (int h = 1; h <= 4; ++h) s += tono (x, sr, f * h * std::exp2 (c / 1200), a, n); if (s > top) { top = s; b = c; } } return b; }
struct Sal { V L, R; };
static Sal pasar (Motor& m, const V& x, int bl = 512) { Sal s { V (x.size()), V (x.size()) }; for (size_t i = 0; i < x.size(); i += (size_t) bl) m.procesar (&x[i], &s.L[i], &s.R[i], (int) std::min ((size_t) bl, x.size() - i)); return s; }
static void neutro (Motor& m) { for (int i : { kDesafinacion, kDesorden, kVibrato, kVariedad, kGarganta, kGrito, kAire, kNotas, kDistancia, kAncho, kReverb, kVozAdelante }) m.p[i] = 0; m.p[kEses] = 100; m.p[kClones] = 2; }
static void preset (Motor& m, int i) { for (int j = 0; j < 15; ++j) m.p[controlesDePreset[j]] = presets[i].v[j]; }

int main (int argc, char** argv)
{
    if (argc > 1 && ! std::strcmp (argv[1], "json"))
    {
        std::printf ("// Generado desde source/Datos.h con: Pruebas json\nconst DATOS = {\n controles: ["); for (auto& c : controles) std::printf ("['%s','%s','%s',%g,%g,%g,%g],", c.id, c.nombre, c.unidad, c.min, c.max, c.paso, c.inicial);
        std::printf ("],\n notas: ["); for (auto& n : notas) std::printf ("['%s',%d],", n.nombre, n.usaEscala); std::printf ("],\n dePreset: ["); for (int i : controlesDePreset) std::printf ("%d,", i);
        std::printf ("],\n presets: ["); for (auto& q : presets) { std::printf ("\n  ['%s','%s',[", q.grupo, q.nombre); for (float v : q.v) std::printf ("%g,", v); std::printf ("]],"); } std::printf ("]\n};\n"); return 0;
    }
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        std::printf ("--- %.0f Hz\n", sr); auto M = std::make_unique<Motor>(); const auto n = (size_t) (sr * 0.5), a = (size_t) (sr * 1.2);
        for (double f : { 98.0, 220.0, 523.25 })
        {
            auto x = voz (sr, 2, [f] (double) { return f; }); neutro (*M); M->preparar (sr); auto s = pasar (*M, x); double c = cents (s.L, sr, f, a, n); ver (std::abs (c) <= 8, "unisono afinado", c);
            for (auto [no, k] : { std::pair { 3, 2.0 }, { 4, 0.5 } }) { neutro (*M); M->p[kNotas] = (float) no; M->preparar (sr); s = pasar (*M, x); c = cents (s.L, sr, f * k, a, n); ver (std::abs (c) <= 8, "octava afinada", c); }
        }
        // Tercera diatónica: en do mayor, sobre la va do (+3) y sobre do va mi (+4).
        for (auto [nota, sem] : { std::pair { 57, 3 }, { 60, 4 } }) { const double f = 440 * std::exp2 ((nota - 69) / 12.0); auto x = voz (sr, 2, [f] (double) { return f; }); neutro (*M); M->p[kNotas] = 6; M->p[kAncho] = 100; M->preparar (sr); auto s = pasar (*M, x); const double c = cents (s.R, sr, f * std::exp2 (sem / 12.0), a, n); ver (std::abs (c) <= 8, "tercera de la escala", c); }
        // Garganta: cambia los formantes, no la nota.
        { auto x = voz (sr, 2, [] (double) { return 150.0; }); neutro (*M); M->p[kGarganta] = 5; M->preparar (sr); auto s = pasar (*M, x); const double c = cents (s.L, sr, 150, a, n); ver (std::abs (c) <= 8, "garganta no mueve la nota", c); }
    }
    const double sr = 48000; auto M = std::make_unique<Motor>();
    { // La voz original sale idéntica, solo atrasada lo que el plugin declara.
        auto x = voz (sr, 1, [] (double) { return 200.0; }); M->solo = true; M->preparar (sr); auto s = pasar (*M, x); double e = 0; const auto l = (size_t) M->latencia(); for (size_t i = l; i < x.size(); ++i) e = std::max (e, (double) std::abs (s.L[i] - x[i - l])); ver (e < 1e-4, "voz original intacta con latencia exacta", e); M->solo = false; }
    { // Alineación: sin desorden, el coro cae junto con la voz.
        auto x = voz (sr, 2, [] (double t) { return t > 1 ? 200.0 : 0.0; }); neutro (*M); M->preparar (sr); auto s = pasar (*M, x); size_t i = 0; while (i < s.L.size() && std::abs (s.L[i]) < 0.02f) ++i; const double ms = ((double) i - M->latencia()) / sr * 1000 - 1000; ver (std::abs (ms) < 12, "ataque alineado, ms", ms); }
    { // El resultado no depende del tamaño de bloque del DAW.
        auto x = voz (sr, 2, [] (double t) { return 180 + 60 * std::sin (t * 4); }); double e = 0; for (int b : { 32, 441, 2048 }) { preset (*M, 7); M->preparar (sr); auto s = pasar (*M, x, 64); M->preparar (sr); auto z = pasar (*M, x, b); e = std::max (e, std::abs (20 * std::log10 (rms (z.L, 48000, 96000) / rms (s.L, 48000, 96000)))); } ver (e < 0.7, "mismo nivel con cualquier bloque, dB", e); }
    { // Do mayor cantado en escala.
        const int es[] = { 60, 64, 67, 65, 62, 59, 60, 60 }; auto x = voz (sr, 8, [&] (double t) { return 440 * std::exp2 ((es[std::min (7, (int) t)] - 69) / 12.0); }); M->preparar (sr); pasar (*M, x); ver (M->tonalidad() == 0, "detecta do mayor", M->tonalidad()); }
    auto x = voz (sr, 4, [] (double t) { const double q = t - std::floor (t); return q > .85 ? 0.0 : 220 * std::exp2 (std::floor (t) * 2 / 12) * (1 + .006 * std::sin (t * 34)); }); { double pk = 0; for (float v : x) pk = std::max (pk, (double) std::abs (v)); for (auto& v : x) v *= (float) (0.5 / pk); }
    const double base = rms (x, 48000, 4 * 48000);
    for (int i = 0; i < numPresets; ++i)
    {
        preset (*M, i); M->preparar (sr); const auto t0 = std::chrono::steady_clock::now(); auto s = pasar (*M, x); const double cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 4 * 100; double pk = 0, ll = 0, rr = 0, lr = 0; bool fin = true;
        for (size_t j = 0; j < s.L.size(); ++j) { fin &= std::isfinite (s.L[j]); pk = std::max ({ pk, (double) std::abs (s.L[j]), (double) std::abs (s.R[j]) }); ll += s.L[j] * s.L[j]; rr += s.R[j] * s.R[j]; lr += s.L[j] * s.R[j]; }
        const double db = 20 * std::log10 (std::sqrt ((rms (s.L, 48000, 4 * 48000) * rms (s.L, 48000, 4 * 48000) + rms (s.R, 48000, 4 * 48000) * rms (s.R, 48000, 4 * 48000)) / 2) / base);
        char t[200]; std::snprintf (t, sizeof t, "%-20s nivel %+5.1f dB  pico %.2f  L/R %+.1f dB  correlacion %+.2f  CPU %%", presets[i].nombre, db, pk, 10 * std::log10 (ll / rr), lr / std::sqrt (ll * rr)); ver (fin && pk < 1 && std::abs (db) < 6, t, cpu);
    }
    { V z ((size_t) sr * 14, 0.0f); std::copy (x.begin(), x.end(), z.begin()); preset (*M, 23); M->preparar (sr); auto s = pasar (*M, z); ver (rms (s.L, z.size() - 4800, z.size()) < 1e-3, "la cola se apaga", rms (s.L, z.size() - 4800, z.size())); }
    std::printf ("%d fallas\n", fallas); return fallas;
}
