/* La tabla de parámetros que ve el host (FL, Ableton...), sin JUCE. Los nombres y los textos del host van en inglés; la
   interfaz (ui/kick-explorer.html) tiene los suyos en cada idioma.

   REGLA: los IDs son fijos. Nunca se renombran, se borran ni se reordenan: un proyecto guardado depende de eso. Los
   parámetros nuevos van siempre al final. tests/param_ids.txt guarda la lista y una prueba avisa si cambió.

   Orden: "aud" (tocar) y "level" (volumen de salida, no es parte del sonido) y después las perillas del sintetizador,
   en el orden de kx::Id. Así las que se agreguen quedan siempre al final. */
#pragma once
#include "KXSynth.h"
#include <string>
#include <vector>

namespace kx {

enum class PType { Float, Int, Bool, Choice, Trigger };        /* Trigger: botón, dispara al pasar a On */

struct Param {
  std::string id, name, group, groupName;                      /* name: "Knock · Pitch" */
  PType type;
  double min, max, step, def;
  bool log;                                                    /* perilla logarítmica: min·(max/min)^x */
  std::vector<std::string> choices;
};

constexpr int AUD = 0, LEVEL = 1, FIRST = 2;                   /* FIRST: donde empiezan las del sintetizador */
inline int hostIndex(int synthId) { return FIRST + synthId; }

int numParams();
const Param& param(int i);
int paramIndex(const std::string& id);                         /* -1 si no existe */
/* lleva un valor al paso de su perilla, en double: 0,06 queda exactamente 0,06 aunque el host lo guarde como float */
double snapValue(int i, double v);
/* all: los valores de toda la tabla (la key cambia lo que suena, y el texto muestra lo que suena); nullptr: de fábrica */
std::string formatValue(int i, double v, const double* all);
double parseValue(int i, const std::string& text, const double* all);
void defaultValues(double* out);

} // namespace kx
