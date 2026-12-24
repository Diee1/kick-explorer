/* ============================================================================================
   Kick Explorer: el sintetizador (namespace kx). Todo se calcula, no hay samples: la misma receta da siempre el
   mismo kick. Está escrito dos veces y las dos copias tienen que dar lo mismo (tests/check_js.js las compara):
   acá, para el plugin, y en JavaScript (KX_SYNTH, en ui/kick-explorer.html), para la página.

   En el orden en que suena:
     - TRANSIENTE. El golpe (madera): de 1 a 4 resonancias que suenan y se apagan (síntesis modal: senos amortiguados,
       mezclados con ruido filtrado en cada resonancia), con caída de tono al golpear. Va después de la saturación del
       cuerpo (o antes, si se elige), así pega sin aplastarse. Además: click de ruido, tick afinado y punch (un empujón
       de volumen al arranque), que pasan por la saturación junto con el cuerpo.
     - CUERPO: un seno con barrido de tono en dos etapas hacia la nota final, con su volumen, saturación, filtros y room.
     - COLA: el mismo seno del cuerpo (misma fase y mismo barrido, siempre en fase) con su propia envolvente.
   Al final: clipper opcional, corte, normalizado a -0,3 dBFS y recortado hasta el silencio.

   Con key, nada de lo que genera una nota desafina: el cuerpo va a la tónica (o a la quinta), el tick a la tónica, y el
   golpe, el click y el room a notas de la escala.

   Synth::prepare() es lo único que reserva memoria; render() no reserva.
   ============================================================================================ */
#pragma once
#include "lab/Dsp.h"
#include <vector>

namespace kx {

/* Los IDs (la columna "id" de SPECS) son fijos: no se renombran, no se borran ni se reordenan. Los parámetros nuevos
   van siempre al final y con un valor neutro, así las recetas y los proyectos viejos suenan igual. */
enum Id {
  /* cuerpo, click, tick, punch, saturación, filtros, room y key */
  END, START, T1, T2, MIX, TRANS, PHASE, ATT, HOLD, DEC, CURVE, CLICK, CDUR, CTONE, CQ, DRIVE, DTYPE, ASYM, HP, LP,
  CFLT, NHP, NLP, PLEV, PDUR, TLEV, TFREQ, TDUR, TSQ, TSW, GRIT, GDRIVE, ROOM, RTIME, RSIZE, RTONE, CUT,
  TON, KEY, KMODE, KOCT, KTGT, RTUNE,
  /* golpe (madera) */
  G_LEV, G_F, G_N, G_SPR, G_TILT, G_DEC, G_DAMP, G_NOISE, G_Q, G_BEND, G_BT, G_ATT, G_SAT, G_TUNE, G_PRE,
  /* cola */
  CL_LEV, CL_FROM, CL_XF, CL_HOLD, CL_DEC, CL_CURVE, CL_HP, CL_SAT,
  /* salida */
  M_CLIP, M_CTYPE, MON,
  /* interruptores de cada bloque (el del tick es TON): apagan sin perder el nivel */
  G_ON, C_ON, P_ON, S_ON, F_ON, R_ON, CL_ON, M_ON,
  NP
};

/* name y group: como los muestra el host (en inglés). def: el valor neutro, con el que se completa una receta a la que
   le falta algo (no es el de fábrica). */
struct Spec { const char* id; const char* name; const char* group; double min, max, step, def; const char* unit; bool log; };
extern const Spec SPECS[NP];

/* el kick de fábrica */
extern const double FABRICA[NP];
extern const char* const FABRICA_NAME;
void fabrica(double* p);
void defaults(double* p);

double ratio(const double* p);     /* cuánto se corre el tono de todo el kick (key o Transponer) */
double maxSeconds();               /* el golpe más largo posible */

struct Synth {
  void prepare(double sr);
  /* renderiza la receta. L/R: lo que suena (según "Escuchar"). layer[0..2]: golpe, cuerpo y cola por separado (mono, con
     la misma ganancia que en la mezcla, antes del room y del clipper). */
  int render(const double* recipe);
  const double* L = nullptr; const double* R = nullptr;
  const double* layer[3] = {};
  int length = 0; bool stereo = false;
  double sr = 0;
  int capacity() const { return cap; }
private:
  int cap = 0;
  std::vector<double> yb, yg, yc, ysum, l, r, send, sum, comb, v, out;
  void roomChannel(const double* x, int N, const double* p, int extra, double* res);
};

} // namespace kx
