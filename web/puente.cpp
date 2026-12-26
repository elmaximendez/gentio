// Puente entre el motor y la página (WebAssembly).
#include "../source/Motor.h"
static gentio::Motor motor;
static float ent[4096], sal[2][4096];
extern "C" {
__attribute__ ((export_name ("preparar"))) int preparar (double sr) { motor.preparar (sr); return motor.latencia(); }
__attribute__ ((export_name ("control"))) void control (int i, float v) { motor.p[i] = v; }
__attribute__ ((export_name ("solo"))) void solo (int s) { motor.solo = s != 0; }
__attribute__ ((export_name ("entrada"))) float* entrada() { return ent; }
__attribute__ ((export_name ("salida"))) float* salida (int c) { return sal[c]; }
__attribute__ ((export_name ("procesar"))) void procesar (int n) { motor.procesar (ent, sal[0], sal[1], n); }
__attribute__ ((export_name ("tonalidad"))) int tonalidad() { return motor.tonalidad(); }
__attribute__ ((export_name ("niveles"))) float* niveles() { return motor.nivel; }
__attribute__ ((export_name ("rasgo"))) float rasgo (int i, int q) { const auto r = gentio::rasgos (i, motor.p); return q == 0 ? r.pan : q == 1 ? r.dist : r.form; }
}
