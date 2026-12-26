#pragma once

// Controles, modos de armonía y presets de Gentío. Es la única fuente: el plugin y la página salen de acá.
namespace gentio
{
enum Control { kClones, kDesafinacion, kDesorden, kVibrato, kVariedad, kGarganta, kGrito, kAire, kEses,
               kNotas, kTonica, kEscala, kDistancia, kAncho, kLugar, kReverb, kVozAdelante, kSalida, kTotal };

struct InfoControl { const char* id; const char* nombre; const char* unidad; float min, max, paso, inicial; };

inline constexpr InfoControl controles[kTotal] = {
    { "clones", "Clones", "", 2, 60, 1, 24 },
    { "desafinacion", "Desafinación", "cents", 0, 200, 1, 22 },
    { "desorden", "Desorden", "ms", 0, 300, 1, 55 },
    { "vibrato", "Vibrato", "%", 0, 100, 1, 25 },
    { "variedad", "Variedad", "%", 0, 100, 1, 50 },
    { "garganta", "Garganta", "st", -8, 8, 0.5f, 0 },
    { "grito", "Grito", "%", 0, 100, 1, 0 },
    { "aire", "Aire", "%", 0, 100, 1, 0 },
    { "eses", "Eses", "%", 0, 100, 1, 40 },
    { "notas", "Notas", "", 0, 9, 1, 1 },
    { "tonica", "Tónica", "", 0, 11, 1, 0 },
    { "escala", "Escala", "", 0, 1, 1, 0 },
    { "distancia", "Distancia", "%", 0, 100, 1, 55 },
    { "ancho", "Ancho", "%", 0, 100, 1, 90 },
    { "lugar", "Lugar", "s", 0.3f, 8, 0.1f, 4.5f },
    { "reverb", "Reverb", "%", 0, 100, 1, 60 },
    { "voz", "Tu voz adelante", "%", 0, 100, 1, 0 },
    { "salida", "Salida", "dB", -24, 12, 0.5f, 0 },
};

// Cada clon toma una voz de la lista, en orden. De 100 en adelante son grados de la escala (102 = dos grados arriba).
struct Notas { const char* nombre; int cuantas; int voces[8]; bool usaEscala; };
inline constexpr int numNotas = 10;
inline constexpr Notas notas[numNotas] = {
    { "Todos la misma nota", 1, { 0 }, false },
    { "Con octavas", 4, { 0, 0, -12, 12 }, false },
    { "Con octava abajo", 2, { 0, -12 }, false },
    { "Una octava arriba", 1, { 12 }, false },
    { "Una octava abajo", 1, { -12 }, false },
    { "Quintas y cuartas", 6, { 0, 7, -5, 0, -12, 12 }, false },
    { "Terceras", 4, { 0, 102, 0, 102 }, true },
    { "Acorde", 5, { 0, 102, 104, 0, -12 }, true },
    { "Acorde abierto", 6, { 0, 104, 109, -12, 102, 0 }, true },
    { "Segunda voz abajo", 3, { 0, 98, 95 }, true },
};

// Orden: clones, desafinación, desorden, vibrato, variedad, garganta, grito, aire, eses, notas,
//        distancia, ancho, lugar, reverb, voz adelante. La tonalidad y la salida no se tocan.
struct Preset { const char* grupo; const char* nombre; float v[15]; };
inline constexpr int numPresets = 24;
inline constexpr int controlesDePreset[15] = { kClones, kDesafinacion, kDesorden, kVibrato, kVariedad, kGarganta, kGrito, kAire,
                                               kEses, kNotas, kDistancia, kAncho, kLugar, kReverb, kVozAdelante };
inline constexpr Preset presets[numPresets] = {
    //                                   cl  des  dsr vib var  gar  gri air ese no dis anc  lug rev voz
    { "Coros", "Iglesia",              { 24,  20,  55, 25, 50,  0,    0,  5, 30, 1, 55,  90, 4.5f, 60,  0 } },
    { "Coros", "Catedral",             { 40,  24,  85, 30, 55,  0,    0,  8, 20, 1, 80, 100, 7.5f, 80,  0 } },
    { "Coros", "Monasterio",           { 14,  14,  70,  5, 45, -2.5f, 0,  4, 25, 4, 45,  70, 6.0f, 65,  0 } },
    { "Coros", "Góspel",               { 22,  28,  38, 55, 70, -0.5f,22,  0, 40, 7, 25, 100, 1.6f, 28, 35 } },
    { "Coros", "Coro de cámara",       {  8,  10,  26, 35, 45,  0,    0,  3, 35, 8, 30,  80, 2.4f, 35,  0 } },
    { "Coros", "Ópera",                { 30,  26,  45, 90, 65, -1.5f,14,  0, 35, 1, 45, 100, 2.8f, 45,  0 } },
    { "Coros", "Angelical",            { 18,  14, 110, 20, 40,  2,    0, 35, 15, 3, 60, 100, 6.5f, 75, 20 } },
    { "Multitudes", "Hinchada",        { 50,  70, 115,  5, 80, -1.5f,55,  5, 45, 2, 50, 100, 2.4f, 32,  0 } },
    { "Multitudes", "Estadio lleno",   { 60,  85, 190,  8, 90, -1,   45, 10, 30, 1, 90, 100, 5.0f, 65,  0 } },
    { "Multitudes", "Recital",         { 60,  60, 140, 10, 85,  0.5f,25, 10, 30, 1, 70, 100, 3.2f, 45, 60 } },
    { "Multitudes", "Marcha",          { 45,  95, 150,  0, 90, -1,   70,  5, 50, 2, 40, 100, 0.8f, 15,  0 } },
    { "Multitudes", "Chicos",          { 20,  42,  80,  5, 70,  5,    0,  8, 45, 3, 30,  85, 1.2f, 25,  0 } },
    { "Multitudes", "Borrachos",       {  9, 130, 210, 15, 75, -2,   35, 10, 70, 2, 25,  75, 0.8f, 22,  0 } },
    { "Multitudes", "Fogón",           {  7,  35,  75, 10, 80,  0,    0, 10, 60, 0, 20,  80, 0.4f, 10, 50 } },
    { "Producción", "Doblaje pop",     {  4,  14,  26,  8, 25,  0,    0,  5, 35, 0,  0, 100, 1.0f,  6, 90 } },
    { "Producción", "Dobles anchos",   {  2,  10,  18,  5, 20,  0,    0,  0, 50, 0,  0, 100, 0.6f,  0,100 } },
    { "Producción", "Estribillo gigante",{16, 20,  34, 15, 50,  0,   12,  5, 20, 1, 12, 100, 1.8f, 20, 85 } },
    { "Producción", "Armonías R&B",    {  8,  12,  24, 30, 35,  0,    0, 18, 20, 7,  8, 100, 1.4f, 18, 80 } },
    { "Producción", "Segunda voz",     {  4,   9,  20, 15, 25,  0,    0,  5, 25, 6,  5,  70, 1.0f, 10, 90 } },
    { "Producción", "Susurro doble",   {  6,  10,  30,  0, 45,  0,    0, 90, 60, 0,  0, 100, 0.8f, 10, 85 } },
    { "Producción", "Sombra grave",    {  4,   8,  16,  0, 30, -3,   18,  5, 15, 4,  5,  60, 0.7f,  6, 90 } },
    { "Raros", "Gigantes",             { 12,  45, 130, 10, 60, -8,   30, 10, 20, 4, 40,  90, 5.0f, 45,  0 } },
    { "Raros", "Duendes",              { 14,  60,  60, 35, 80,  8,    8,  5, 50, 3, 10, 100, 0.6f, 14,  0 } },
    { "Raros", "Fantasmas",            { 16,  90, 280, 45, 70,  1.5f, 0, 80, 10, 5, 80, 100, 8.0f, 90,  0 } },
};
} // namespace gentio
