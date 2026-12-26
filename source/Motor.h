#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "Datos.h"

/*  Motor de Gentío. Una voz entra, sale una multitud.

    1. Oído:   sigue la nota de la voz (autocorrelación normalizada + Viterbi corto).
    2. Marcas: ubica cada ciclo de la voz comparándolo con el anterior.
    3. Clones: cada uno vuelve a cantar esos ciclos (PSOLA) con su propia nota, garganta, atraso,
               vibrato, color y lugar.
    4. Sala:   reverb de ocho líneas con difusión. Los clones lejanos mandan más.

    Todo corre en tiempo real, sin pedir memoria en process(). No depende de JUCE. */
namespace gentio
{
inline constexpr int maxClones = 60;
inline constexpr double tau = 6.283185307179586;

struct Azar
{
    uint32_t s;
    explicit Azar (uint32_t semilla) : s (semilla * 2654435761u + 0x9e3779b9u) { sig(); sig(); }
    uint32_t sig() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; if (s == 0) s = 1; return s; }
    float uno() { return (float) (sig() >> 8) * (1.0f / 16777216.0f); }
    float dos() { return uno() * 2.0f - 1.0f; }
};

/** Deriva suave entre -1 y 1. No se repite, a diferencia de un LFO. */
inline float deriva (uint32_t semilla, double t)
{
    const double f = std::floor (t);
    const auto i = (uint32_t) (int64_t) f;
    auto h = [semilla] (uint32_t k) { uint32_t x = k * 374761393u + semilla * 668265263u; x = (x ^ (x >> 13)) * 1274126177u; x ^= x >> 16; return (float) (x & 0xffffff) / 8388608.0f - 1.0f; };
    const float u = (float) (t - f), a = h (i), b = h (i + 1);
    return a + (b - a) * u * u * (3.0f - 2.0f * u);
}

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void campana (double sr, double f, double q, double db)
    {
        const double A = std::pow (10.0, db / 40.0), w = tau * std::min (f, sr * 0.45) / sr, al = std::sin (w) / (2 * q), c = std::cos (w), a0 = 1 + al / A;
        b0 = (float) ((1 + al * A) / a0); b1 = a1 = (float) (-2 * c / a0); b2 = (float) ((1 - al * A) / a0); a2 = (float) ((1 - al / A) / a0);
    }
    float operator() (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void limpiar() { z1 = z2 = 0; }
};

/** Reverb de ocho líneas realimentadas. */
class Sala
{
public:
    void preparar (double srNuevo)
    {
        sr = srNuevo; for (auto& l : lin) { l.assign (potencia ((int) (sr * 0.13)), 0.0f); }
        for (int c = 0; c < 2; ++c) for (int k = 0; k < 4; ++k) { dif[c][k].assign ((size_t) (sr * 0.001 * difMs[k] * (c ? 1.07 : 1.0)) + 1, 0.0f); difPos[c][k] = 0; }
        for (int i = 0; i < 8; ++i) { largo[i] = destino (i); bajo[i] = 0; } pos = 0; hpL = hpR = 0; reloj = 0;
    }
    void setLugar (float segundos) { rt = segundos; }
    void procesar (const float* inL, const float* inR, float* outL, float* outR, int n)
    {
        float g[8], obj[8]; const float amort = 1.0f - std::exp ((float) (-tau * (8500.0 - 550.0 * rt) / sr));
        for (int i = 0; i < 8; ++i) { obj[i] = destino (i) + (float) (sr * 0.00025) * deriva ((uint32_t) (900 + i), reloj * 0.7); g[i] = std::pow (10.0f, -3.0f * obj[i] / (float) sr / rt); }
        const float hp = 1.0f - std::exp ((float) (-tau * 160.0 / sr)), nivel = 0.42f / std::sqrt (0.35f + 0.3f * rt); reloj += n / sr;
        for (int s = 0; s < n; ++s)
        {
            float x[2] = { inL[s], inR[s] };
            for (int c = 0; c < 2; ++c) for (int k = 0; k < 4; ++k)
            { auto& b = dif[c][k]; int& p = difPos[c][k]; const float d = b[(size_t) p], v = x[c] - 0.62f * d; b[(size_t) p] = v; x[c] = d + 0.62f * v; if (++p >= (int) b.size()) p = 0; }
            float y[8], suma = 0; const int m = (int) lin[0].size() - 1;
            for (int i = 0; i < 8; ++i)
            {
                largo[i] += (obj[i] - largo[i]) * 0.0004f; const int li = (int) largo[i]; const float fr = largo[i] - (float) li;
                const float a = lin[i][(size_t) ((pos - li) & m)], b = lin[i][(size_t) ((pos - li - 1) & m)];
                bajo[i] += amort * (a + (b - a) * fr - bajo[i]); y[i] = bajo[i] * g[i]; suma += y[i];
            }
            suma *= 0.25f; for (int i = 0; i < 8; ++i) lin[i][(size_t) pos] = y[i] - suma + (i & 1 ? x[1] : x[0]) + 1e-20f;
            pos = (pos + 1) & m;
            const float l = y[0] - y[2] + y[4] - y[6] + 0.5f * (y[1] - y[5]), r = y[1] - y[3] + y[5] - y[7] + 0.5f * (y[0] - y[4]);
            hpL += hp * (l - hpL); hpR += hp * (r - hpR); outL[s] = (l - hpL) * nivel; outR[s] = (r - hpR) * nivel;
        }
    }
    static size_t potencia (int n) { size_t p = 1; while ((int) p < n + 4) p <<= 1; return p; }

private:
    float destino (int i) const { static constexpr float ms[8] = { 31.7f, 37.9f, 43.3f, 49.1f, 57.7f, 67.3f, 79.9f, 91.1f }; return (float) (sr * 0.001 * ms[i] * (0.4 + 0.6 * std::min (1.0f, rt / 4.0f))); }
    static constexpr double difMs[4] = { 4.7, 7.3, 11.9, 17.1 };
    double sr = 48000, reloj = 0; float rt = 2, largo[8] {}, bajo[8] {}, hpL = 0, hpR = 0; int pos = 0, difPos[2][4] {};
    std::vector<float> lin[8], dif[2][4];
};

/** Lo que hace único a cada clon. Sale siempre igual para el mismo número. */
struct Rasgos { float det, late, form, pan, dist, gain, scoop, tau, vibCents, vibHz, fase, eses, col1, col2, f1, f2; };

inline Rasgos rasgos (int i, const float* p)
{
    Azar r ((uint32_t) i + 1); float v[14]; for (auto& x : v) x = r.uno(); auto s = [] (float a) { return a * 2 - 1; };
    const float var = p[kVariedad] / 100.0f, orden = p[kDesorden] / 1000.0f, vueltas = (float) i * 0.618034f; Rasgos c {};
    // Pocos clones se reparten parejos a los costados; muchos llenan todo el ancho.
    const int n = (int) p[kClones]; const float lado = (i & 1 ? 1.0f : -1.0f);
    const float pan = n <= 4 ? lado * (i < 2 ? 1.0f : 0.55f) : (vueltas - std::floor (vueltas)) * 2 - 1;
    c.pan = pan * p[kAncho] / 100.0f; c.det = s (v[0]) * 0.65f; c.late = std::pow (v[1], 1.3f) * orden; c.form = s (v[2]) * var * 2.4f;
    if (n <= 4) { c.det = lado * (0.35f + 0.3f * v[0]); c.late = (0.25f + 0.75f * v[1]) * orden; }
    c.dist = p[kDistancia] / 100.0f * (0.35f + 0.65f * v[3]); c.gain = 1 + s (v[4]) * 0.3f * (0.4f + var * 0.6f); c.scoop = v[5]; c.tau = 0.006f + 0.09f * v[6] * std::min (1.0f, orden * 8);
    c.vibCents = p[kVibrato] / 100.0f * (25 + 55 * v[7]); c.vibHz = 4.6f + 1.6f * v[8]; c.fase = v[9]; c.eses = ((float) ((i * 7) % 20) + 0.5f) / 20.0f;
    c.f1 = 450 * std::pow (3.2f, v[10]); c.f2 = 1900 * std::pow (2.3f, v[11]); c.col1 = s (v[12]) * 6 * var; c.col2 = s (v[13]) * 7 * var; return c;
}

class Motor
{
public:
    float p[kTotal];
    float nivel[maxClones] {};      // para dibujar
    std::vector<float> cromas = std::vector<float> (12, 0.0f);

    Motor() { for (int i = 0; i < kTotal; ++i) p[i] = controles[i].inicial; }

    int latencia() const { return lat; }

    void preparar (double srNuevo)
    {
        sr = srNuevo; lat = (int) std::ceil (sr * 0.1); maxH = (float) (sr * 0.02);
        in.assign (Sala::potencia ((int) (sr * 0.9)), 0.0f); mIn = (int64_t) in.size() - 1;
        q = std::max (1, (int) std::lround (sr / 11025.0)); r = sr / q; hop = 0.005 * r;
        dec.assign (4096, 0.0f); W = (int) std::lround (r * 0.026); lo = (int) std::floor (r / 900.0); hi = (int) std::ceil (r / 75.0); c.assign ((size_t) hi + 3, 0.0f);
        ola.assign (Sala::potencia ((int) maxH * 2 + bloque * 2), 0.0f); mOla = (int64_t) ola.size() - 1; olas.assign (ola.size() * maxClones, 0.0f);
        const size_t tb = Sala::potencia ((int) (sr * 0.04) + bloque * 2); busL.assign (tb, 0.0f); busR.assign (tb, 0.0f); mBus = (int64_t) tb - 1;
        for (int i = 0; i <= 1024; ++i) hann[i] = (float) (0.5 + 0.5 * std::cos (tau * 0.5 * i / 1024.0));
        hann[1025] = 0;
        sala.preparar (sr); reiniciar();
    }

    void reiniciar()
    {
        for (auto* v : { &in, &dec, &olas, &busL, &busR }) std::fill (v->begin(), v->end(), 0.0f);
        std::fill (cromas.begin(), cromas.end(), 0.0f);
        T = 0; nDec = 0; nCuadro = 0; pico = 0; marcas = 0; sesgo = 0; polaridad = 1; notaActual = -1;
        for (int k = 0; k < 5; ++k) costo[k] = k ? 1e9f : 0; candFrec[0] = 0; for (auto& f : hist) f = {}; for (auto& f : cuadros) f = {};
        for (int i = 0; i < maxClones; ++i) { auto& k = clon[i]; k = Clon {}; k.prox = i * 37 % 240; k.azar = Azar ((uint32_t) (i + 501)); k.g = 0; }
        sYo = p[kVozAdelante] / 100; sSeco = 1; sRev = 0; sSal = 1; sSolo = solo ? 1.0f : 0.0f;
    }

    void procesar (const float* entrada, float* L, float* R, int n)
    {
        while (n > 0) { const int m = std::min (n, bloque); bloquecito (entrada, L, R, m); entrada += m; L += m; R += m; n -= m; }
    }

    bool solo = false;              // solo la voz original, con el mismo retraso

    /** Tonalidad más probable de lo que se cantó: 0..11 mayor, 12..23 menor, -1 si todavía no alcanza. */
    int tonalidad() const
    {
        static constexpr float ma[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f }, me[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };
        float tot = 0; for (float x : cromas) tot += x; if (tot < 200) return -1;
        int mejor = -1; float top = -9; auto corr = [&] (const float* q0, int k) { float mx = tot / 12, mq = 0; for (int i = 0; i < 12; ++i) mq += q0[i] / 12; float a = 0, b = 0, d = 0; for (int i = 0; i < 12; ++i) { const float x = cromas[(size_t) ((i + k) % 12)] - mx, y = q0[i] - mq; a += x * y; b += x * x; d += y * y; } return a / std::sqrt (b * d + 1e-9f); };
        for (int k = 0; k < 12; ++k) { const float a = corr (ma, k), b = corr (me, k); if (a > top) { top = a; mejor = k; } if (b > top) { top = b; mejor = k + 12; } }
        return mejor;
    }

private:
    static constexpr int bloque = 64, retro = 6, nMarcas = 8192, nCuadros = 1024;
    struct Marca { double en = 0; float per = 0, semi = 0; int nota = 0; bool voz = false, suena = false; };
    struct Cuadro { float semi = 0; int nota = -1; bool suena = false; };
    struct Paso { float semi[5] {}; int8_t de[5] {}; bool suena = false; };
    struct Clon
    {
        double prox = 0; int64_t k = 0; float semi = 0, g = 0, lp = 0, u = 0, U = 0, env = 0; bool voz = false; double dl = 0, dr = 0; int id = -1, dL = 0, dR = 0;
        Azar azar { 1 }; Biquad e1, e2, e3; float firma[4] { -99, 0, 0, 0 }; int quieto = 1 << 20;
    };

    float leer (int64_t i) const { return i < 0 ? 0.0f : in[(size_t) (i & mIn)]; }

    // ---------- 1. Oído ----------
    void escuchar()
    {
        while ((nDec + 1) * q + q <= T)
        {
            const int64_t cen = nDec * q; float s = 0; for (int j = 1 - q; j < q; ++j) s += leer (cen + j) * (float) (q - std::abs (j)); dec[(size_t) (nDec & 4095)] = s / (float) (q * q); ++nDec;
        }
        for (;;) { const auto a = (int64_t) std::lround (nCuadro * hop) - (W + hi) / 2; if (a + W + hi + 3 >= nDec) break; cuadro (a); ++nCuadro; }
    }

    void cuadro (int64_t a)
    {
        auto y = [this] (int64_t i) { return i < 0 ? 0.0f : dec[(size_t) (i & 4095)]; };
        for (int i = 0; i < W + hi + 3; ++i) tmp[i] = y (a + i);
        float e0 = 1e-12f, e1 = 0; for (int i = 0; i < W; ++i) { e0 += tmp[i] * tmp[i]; e1 += tmp[lo - 1 + i] * tmp[lo - 1 + i]; }
        const float rms = std::sqrt (e0 / (float) W); pico = std::max (pico * 0.9995f, rms); const bool suena = rms > std::max (0.02f * pico, 1e-4f);
        float sem[5] = { 0 }, em[5] = { suena ? 0.42f : 0.0f, 9, 9, 9, 9 }; int nc = 0;
        if (suena)
        {
            for (int L = lo - 1; L <= hi + 1; ++L) { float s = 0; for (int i = 0; i < W; ++i) s += tmp[i] * tmp[i + L]; c[(size_t) L] = 2 * s / (e0 + e1 + 1e-12f); e1 += tmp[L + W] * tmp[L + W] - tmp[L] * tmp[L]; }
            for (int L = lo; L <= hi; ++L)
            {
                const float m = c[(size_t) L], l = c[(size_t) L - 1], d = c[(size_t) L + 1]; if (m < 0.45f || m < l || m <= d) continue;
                const float cu = l - 2 * m + d, x = cu < 0 ? 0.5f * (l - d) / cu : 0, v = std::min (1.0f, m - 0.25f * (l - d) * x), e = 1 - v + 0.035f * std::log2 ((float) L / (float) lo);
                int k = nc < 4 ? ++nc : 0; if (! k) { k = 1; for (int j = 2; j <= 4; ++j) if (em[j] > em[k]) k = j; if (em[k] <= e) continue; }
                em[k] = e; sem[k] = 69 + 12 * std::log2 ((float) r / ((float) L + x) / 440.0f);
            }
        }
        Paso& P = hist[nCuadro % 16]; const Paso& A = hist[(nCuadro + 15) % 16]; float nuevo[5]; P.suena = suena;
        for (int k = 0; k < 5; ++k)
        {
            P.semi[k] = sem[k]; float b = 1e9f; int de = 0;
            for (int j = 0; j < 5; ++j) { const float t = costo[j] + (k && j ? std::min (0.5f, 0.03f * std::abs (sem[k] - A.semi[j])) : (k || j) ? 0.12f : 0.0f); if (t < b) { b = t; de = j; } }
            nuevo[k] = b + em[k]; P.de[k] = (int8_t) de;
        }
        float mn = nuevo[0]; int k = 0; for (int j = 1; j < 5; ++j) if (nuevo[j] < mn) { mn = nuevo[j]; k = j; }
        for (int j = 0; j < 5; ++j) costo[j] = nuevo[j] - mn;
        if (nCuadro < retro) return;
        for (int d = 0; d < retro; ++d) k = hist[(nCuadro - d) % 16].de[k];
        const Paso& D = hist[(nCuadro - retro) % 16]; Cuadro& o = cuadros[(nCuadro - retro) % nCuadros]; o.semi = k ? D.semi[k] : 0; o.suena = D.suena;
        if (k) { if (notaActual < 0 || std::abs (o.semi - (float) notaActual) > 0.65f) notaActual = (int) std::lround (o.semi); const auto h = (size_t) (((int) std::lround (o.semi) % 12 + 12) % 12); for (auto& x : cromas) x *= 0.99995f; cromas[h] += 1; } else notaActual = -1;
        o.nota = notaActual;
    }

    // ---------- 2. Marcas ----------
    void marcar()
    {
        for (;;)
        {
            const bool hay = marcas > 0; const Marca ult = hay ? marca[(marcas - 1) % nMarcas] : Marca {}; const double en = hay ? ult.en + ult.per : 0;
            const auto fr = (int64_t) std::lround (en / q / hop); if (fr + 4 >= nCuadro - retro || en + sr * 0.034 > (double) T) return;
            const Cuadro& f = cuadros[fr % nCuadros]; Marca m; m.suena = f.suena; m.en = en;
            if (f.semi > 0)
            {
                m.voz = true; m.semi = f.semi; m.nota = f.nota; m.per = (float) (sr / (440.0 * std::exp2 ((f.semi - 69) / 12.0)));
                const float P = m.per; if (! ult.voz) polaridad = sesgo < 0 ? -1.0f : 1.0f;
                if (! ult.voz || ! hay)
                {
                    const auto c0 = (int64_t) std::lround (en); int64_t b = c0; float top = -9; for (int64_t i = c0 - (int64_t) (P * 0.35f); i <= c0 + (int64_t) (P * 0.6f); ++i) if (leer (i) * polaridad > top) { top = leer (i) * polaridad; b = i; }
                    m.en = (double) b;
                }
                else m.en = seguir (ult.en, P);
                if (hay && m.en <= ult.en) m.en = ult.en + P * 0.5;
            }
            else m.per = (float) (sr * 0.006);
            marca[marcas++ % nMarcas] = m;
        }
    }

    /** Busca el próximo ciclo: el pedazo que más se parece al anterior, con una leve atracción por el pico. */
    double seguir (double antes, float P)
    {
        const auto a = (int64_t) std::lround (antes); const int paso = std::max (1, (int) (P / 72)), H = (int) (P * 0.5f); float e0 = 1e-9f, mx = 1e-6f;
        for (int j = -H; j <= H; j += paso) { const float v = leer (a + j); e0 += v * v; mx = std::max (mx, std::abs (v)); }
        auto igual = [&] (int64_t b) { float s = 0, e = 1e-9f; for (int j = -H; j <= H; j += paso) { const float v = leer (b + j); s += v * leer (a + j); e += v * v; } return s / std::sqrt (e0 * e) + 0.12f * leer (b) * polaridad / mx; };
        const int64_t d0 = a + (int64_t) (P * 0.87f), d1 = a + (int64_t) (P * 1.13f) + 1; int64_t b = d0; float top = -9;
        for (int64_t i = d0; i <= d1; i += paso) { const float s = igual (i); if (s > top) { top = s; b = i; } }
        for (int64_t i = b - paso + 1; i < b + paso; ++i) { const float s = igual (i); if (s > top) { top = s; b = i; } }
        const float l = igual (b - 1), d = igual (b + 1), cu = l - 2 * top + d; return (double) b + (cu < -1e-7f ? std::clamp (0.5f * (l - d) / cu, -0.5f, 0.5f) : 0.0f);
    }

    // ---------- 3. Clones ----------
    float intervalo (int voz, int nota) const
    {
        if (voz < 90) return (float) voz;
        static constexpr int esc[2][7] = { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 } }; const int* e = esc[(int) p[kEscala]]; const int rel = ((nota - (int) p[kTonica]) % 12 + 12) % 12;
        int g = 0; for (int i = 0; i < 7; ++i) if (e[i] <= rel) g = i; int d = g + voz - 100, oct = 0; while (d < 0) { d += 7; --oct; } while (d > 6) { d -= 7; ++oct; }
        // Si la nota está fuera de la escala, el clon igual cae en una nota de la escala.
        return (float) (e[d] + 12 * oct - rel);
    }

    void cantar (Clon& k, const Rasgos& ra, float* o, int voz, int id)
    {
        const float grito = p[kGrito] / 100, aire = p[kAire] / 100, desaf = p[kDesafinacion] / 100, base = std::exp2 ((p[kGarganta] + ra.form) / 12); const double hasta = (double) T + bloque + maxH;
        const float ese = p[kEses] / 100 >= ra.eses ? 1.0f : 0.12f, desorden = p[kDesorden] / 1000;
        while (k.prox < hasta)
        {
            const double t = k.prox, s = t / sr; const float vaga = deriva ((uint32_t) (id * 5 + 1), s * 0.45);
            const double src = t - lat - sr * std::max (0.0f, ra.late + desorden * 0.22f * vaga * std::min (1.0f, ra.late * 60)); if (src < 0 || marcas == 0) { k.prox += 64; continue; }
            if (k.k < marcas - nMarcas + 8) k.k = std::max<int64_t> (0, marcas - nMarcas + 8);
            while (k.k + 1 < marcas && marca[(k.k + 1) % nMarcas].en <= src) ++k.k; while (k.k > 0 && k.k > marcas - nMarcas + 8 && marca[k.k % nMarcas].en > src) --k.k;
            const Marca& a = marca[k.k % nMarcas]; const Marca& m = k.k + 1 < marcas && marca[(k.k + 1) % nMarcas].en - src < src - a.en ? marca[(k.k + 1) % nMarcas] : a;
            if (! m.suena && ! m.voz) { k.voz = false; k.prox += m.per; continue; }
            if (! m.voz) { grano (o, t, m.en, m.per, 1, ese); k.voz = false; k.prox += m.per; continue; }
            const float meta = m.semi + intervalo (voz, m.nota), dt = m.per / (float) sr;
            // Cada cantante llega a la nota a su tiempo, y al empezar se arrima desde abajo.
            if (! k.voz) { k.semi = meta - ra.scoop * std::min (1.2f, desorden * 7); k.voz = true; } else k.semi += (meta - k.semi) * (1 - std::exp (-dt / ra.tau));
            const float vaiven = desaf * (ra.det + 0.45f * deriva ((uint32_t) (id * 5 + 2), s * 0.6) + 0.22f * deriva ((uint32_t) (id * 5 + 3), s * 2.3));
            const float vib = ra.vibCents / 100 * (0.7f + 0.3f * deriva ((uint32_t) (id * 5 + 4), s * 0.8)) * (float) std::sin (tau * (s * ra.vibHz + ra.fase));
            const float ratio = std::clamp (std::exp2 ((k.semi - m.semi + vaiven + vib + grito * 0.35f * k.azar.dos()) / 12), 0.2f, 5.0f), sale = m.per / ratio;
            // Con el paso de los formantes se afina también la ventana, así la garganta cambia y la nota no.
            float fm = base; const float H = std::min (m.per / fm, maxH); const float g = std::sqrt (std::max (0.3f, fm / ratio)) * (1 + 0.25f * grito * k.azar.dos());
            grano (o, t, m.en, H, fm, g * (1 - aire));
            if (aire > 0) grano (o, t + sale * 0.45 * k.azar.dos(), m.en, H, fm, g * aire * 1.15f * (k.azar.sig() & 64 ? 1.0f : -1.0f));
            k.prox += sale;
        }
    }

    void grano (float* o, double t, double en, float H, float fm, float g)
    {
        auto i0 = std::max ((int64_t) std::ceil (t - H), T); const auto i1 = (int64_t) std::floor (t + H); const float ih = 1024.0f / H; double x = en + ((double) i0 - t) * fm;
        for (int64_t i = i0; i <= i1; ++i, x += fm)
        {
            const auto f = (int64_t) std::floor (x); const float u = (float) (x - (double) f), a = leer (f - 1), b = leer (f), c1 = leer (f + 1), d = leer (f + 2);
            const float v = b + 0.5f * u * (c1 - a + u * (2 * a - 5 * b + 4 * c1 - d + u * (3 * (b - c1) + d - a)));
            const float w = std::abs ((float) ((double) i - t)) * ih; const int wi = std::min (1024, (int) w); o[i & mOla] += v * g * (hann[wi] + (hann[wi + 1] - hann[wi]) * (w - (float) wi));
        }
    }

    static float lcosh (float x) { const float a = std::abs (x); return a + std::log1p (std::exp (-2 * a)) - 0.693147181f; }

    void bloquecito (const float* e, float* L, float* R, int n)
    {
        for (int i = 0; i < n; ++i) { const float v = std::isfinite (e[i]) ? e[i] : 0.0f; in[(size_t) ((T + i) & mIn)] = v; sesgo += 0.0001f * (v * v * v - sesgo); }
        const int64_t T0 = T; T += n; escuchar(); marcar(); T = T0;

        const int nc = std::clamp ((int) p[kClones], 2, maxClones); const Notas& no = notas[std::clamp ((int) p[kNotas], 0, numNotas - 1)];
        const float grito = p[kGrito] / 100, emp = 1 + 7 * grito, comp = std::pow (emp, -0.62f), gn = 1.5f / std::sqrt ((float) nc), far = p[kDistancia] / 100;
        float sl[bloque] = {}, sr2[bloque] = {}, wl[bloque], wr[bloque];
        for (int i = 0; i < maxClones; ++i)
        {
            Clon& k = clon[i]; const bool vivo = i < nc; if (! vivo && k.g < 1e-5f) { if (k.id >= 0) { k.id = -1; std::fill_n (&olas[(size_t) i * ola.size()], ola.size(), 0.0f); k.e1.limpiar(); k.e2.limpiar(); k.e3.limpiar(); k.lp = k.u = 0; k.U = 0; } k.prox = std::max (k.prox, (double) T); nivel[i] = 0; continue; }
            const Rasgos ra = rasgos (i, p); float* o = &olas[(size_t) i * ola.size()]; if (k.id < 0) { k.dL = 0; k.dR = 0; }
            k.prox = std::max (k.prox, (double) T - maxH); cantar (k, ra, o, no.voces[i % no.cuantas], i);
            if (k.firma[0] != ra.col1 || k.firma[1] != ra.col2 || k.firma[2] != grito) { k.firma[0] = ra.col1; k.firma[1] = ra.col2; k.firma[2] = grito; k.e1.campana (sr, ra.f1, 1.1, ra.col1); k.e2.campana (sr, ra.f2, 1.2, ra.col2); k.e3.campana (sr, 2700, 0.8, 8 * grito); }
            const float corte = 1 - std::exp ((float) (-tau * 16000 * std::pow (0.13f, ra.dist) / sr)), G = vivo ? ra.gain * gn / (1 + 1.2f * ra.dist) : 0.0f, manda = 0.35f + ra.dist;
            const float th = (ra.pan + 1) * 0.785398163f, pl = std::cos (th), pr = std::sin (th);
            // El oído más lejano recibe un poco después, y los de atrás llegan más tarde.
            const int lej = (int) (ra.dist * 0.018 * sr), iL = lej + (int) (std::max (0.0f, ra.pan) * 0.00045 * sr), iR = lej + (int) (std::max (0.0f, -ra.pan) * 0.00045 * sr);
            if (k.id < 0) { k.dL = iL; k.dR = iR; k.id = i; } else { k.dL += (iL > k.dL) - (iL < k.dL); k.dR += (iR > k.dR) - (iR < k.dR); }
            float env = 0;
            for (int j = 0; j < n; ++j)
            {
                float& c0 = o[(T + j) & mOla]; float x = k.e2 (k.e1 (c0 + 1e-20f)); c0 = 0;
                if (grito > 0)
                {   // tanh integrada (ADAA): satura sin ensuciar los agudos con aliasing.
                    x = k.e3 (x) * emp; const float U = lcosh (x), d = x - k.u; const float y = std::abs (d) > 1e-3f ? (U - k.U) / d : std::tanh (0.5f * (x + k.u)); k.u = x; k.U = U; x = y * comp;
                }
                k.lp += corte * (x - k.lp); k.g += (G - k.g) * 0.002f; const float v = k.lp * k.g; env = std::max (env, std::abs (k.lp));
                busL[(size_t) ((T + j + k.dL) & mBus)] += v * pl; busR[(size_t) ((T + j + k.dR) & mBus)] += v * pr; sl[j] += v * pl * manda; sr2[j] += v * pr * manda;
            }
            nivel[i] = std::max (env, nivel[i] * 0.97f);
        }
        sala.setLugar (std::clamp (p[kLugar], 0.3f, 8.0f)); sala.procesar (sl, sr2, wl, wr, n);
        const float rev = p[kReverb] / 100, oSeco = 1 - 0.5f * far * rev, oRev = rev * (1 + far), oYo = p[kVozAdelante] / 100, oSal = std::pow (10.0f, p[kSalida] / 20), oSolo = solo ? 1.0f : 0.0f, s = 1 - std::exp ((float) (-1 / (0.015 * sr)));
        for (int j = 0; j < n; ++j)
        {
            sSeco += s * (oSeco - sSeco); sRev += s * (oRev - sRev); sYo += s * (oYo - sYo); sSal += s * (oSal - sSal); sSolo += s * (oSolo - sSolo);
            float& bl = busL[(size_t) ((T + j) & mBus)]; float& br = busR[(size_t) ((T + j) & mBus)]; const float yo = leer (T + j - lat), co = 1 - sSolo;
            L[j] = techo (((bl * sSeco + wl[j] * sRev + yo * sYo) * co) * sSal) + yo * sSolo; R[j] = techo (((br * sSeco + wr[j] * sRev + yo * sYo) * co) * sSal) + yo * sSolo; bl = br = 0;
        }
        T += n;
    }

    /** Transparente hasta -2 dB; de ahí para arriba redondea en vez de recortar. */
    static float techo (float x) { const float a = std::abs (x); return a < 0.8f ? x : std::copysign (0.8f + 0.19f * std::tanh ((a - 0.8f) / 0.19f), x); }

    double sr = 48000, r = 11025, hop = 55; int lat = 4800, q = 4, W = 286, lo = 12, hi = 147; float maxH = 960;
    std::vector<float> in, dec, c, ola, olas, busL, busR; int64_t mIn = 0, mOla = 0, mBus = 0, T = 0, nDec = 0, nCuadro = 0, marcas = 0;
    float tmp[1024] {}, hann[1026] {}, costo[5] {}, candFrec[1] {}, pico = 0, sesgo = 0, polaridad = 1, sYo = 0, sSeco = 1, sRev = 0, sSal = 1, sSolo = 0; int notaActual = -1;
    Paso hist[16]; Cuadro cuadros[nCuadros]; Marca marca[nMarcas]; Clon clon[maxClones]; Sala sala;
};
} // namespace gentio
