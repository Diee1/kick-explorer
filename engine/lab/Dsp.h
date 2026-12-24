/* Los bloques de DSP que usa el sintetizador: ruido con semilla, filtro biquad y redondeo. Hacen las mismas cuentas, en
   el mismo orden, que el sintetizador en JavaScript de ui/kick-explorer.html (KX_SYNTH), porque las dos copias tienen
   que dar el mismo kick:
     - todo en double (como los números de JS);
     - Math.round de JS no es std::round: usar jsRound();
     - nada de reordenar expresiones ni de FMA: se compila con /fp:precise o -ffp-contract=off;
     - ninguna función reserva memoria. */
#pragma once
#include <cmath>
#include <cstdint>

namespace lab {

constexpr double PI = 3.141592653589793;
constexpr double TAU = PI * 2;

/* Math.round de JS: redondea ,5 hacia +infinito */
inline double jsRound(double x) { double r = std::floor(x); return x - r >= 0.5 ? r + 1 : r; }

/* xorshift32 (George Marsaglia, "Xorshift RNGs", 2003) */
struct Rng {
  uint32_t s;
  explicit Rng(uint32_t seed = 0) : s(seed ? seed : 0x9e3779b9u) {}
  double next() { uint32_t x = s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; s = x; return s / 4294967296.0; }
};

/* biquad del "Audio EQ Cookbook" (Robert Bristow-Johnson), Q lineal, forma directa I */
enum FType { LP = 0, HP = 1, BP = 2 };
struct BQLin {
  double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
  void set(int type, double f, double Q, double sr) {
    double w0 = TAU * (f < sr * .49 ? f : sr * .49) / sr, cs = std::cos(w0), al = std::sin(w0) / (2 * Q), B0, B1, B2;
    if (type == LP) { B0 = (1 - cs) / 2; B1 = 1 - cs; B2 = B0; }
    else if (type == HP) { B0 = (1 + cs) / 2; B1 = -(1 + cs); B2 = B0; }
    else { B0 = al; B1 = 0; B2 = -al; }                    /* pasabanda, ganancia 1 en el centro */
    double A0 = 1 + al, A1 = -2 * cs, A2 = 1 - al;
    b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    x1 = x2 = y1 = y2 = 0;
  }
  double run(double x) {
    double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
    x2 = x1; x1 = x; y2 = y1; y1 = y;
    return y;
  }
};

} // namespace lab
