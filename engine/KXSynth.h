/* Kick Explorer. Copyright (C) 2026 Diee_1. SPDX-License-Identifier: AGPL-3.0-only */
/* ============================================================================================
   Kick Explorer: the synthesizer (namespace kx). Everything is computed, there are no samples: the same recipe always
   gives the same kick. It is written twice and both copies must give the same result (tests/check_js.js compares them):
   here, for the plugin, and in JavaScript (KX_SYNTH, in ui/kick-explorer.html), for the web page.

   In the order you hear it:
     - TRANSIENT. The knock (wood): 1 to 4 resonances that ring and die out (modal synthesis: decaying sines, mixed with
       noise filtered at each resonance), with a pitch drop on impact. It goes after the body's saturation (or before it,
       if you choose so): that way it hits without being squashed. Plus a noise click, a tuned tick and punch (a push of
       volume at the start), which go through the saturation together with the body.
     - BODY: a sine with a two-stage pitch sweep down to the end note, with its volume, saturation, filters and room.
     - TAIL: the body's own sine (same phase and same sweep, always in phase) with a separate envelope.
   At the end: optional clipper, cut, normalized to -0.3 dBFS and trimmed at the silence.

   With a key, nothing that makes a note is out of tune: the body goes to the root (or the fifth), the tick to the root,
   and the knock, the click and the room to notes of the scale.

   Synth::prepare() is the only thing that allocates memory; render() doesn't.
   ============================================================================================ */
#pragma once
#include "lab/Dsp.h"
#include <vector>

namespace kx {

/* The IDs (the "id" column in SPECS) are frozen: never rename, remove or reorder them. New parameters always go at the
   end and with a neutral value, so old recipes and projects sound the same. */
enum Id {
  /* body, click, tick, punch, saturation, filters, room and key */
  END, START, T1, T2, MIX, TRANS, PHASE, ATT, HOLD, DEC, CURVE, CLICK, CDUR, CTONE, CQ, DRIVE, DTYPE, ASYM, HP, LP,
  CFLT, NHP, NLP, PLEV, PDUR, TLEV, TFREQ, TDUR, TSQ, TSW, GRIT, GDRIVE, ROOM, RTIME, RSIZE, RTONE, CUT,
  TON, KEY, KMODE, KOCT, KTGT, RTUNE,
  /* knock (wood) */
  G_LEV, G_F, G_N, G_SPR, G_TILT, G_DEC, G_DAMP, G_NOISE, G_Q, G_BEND, G_BT, G_ATT, G_SAT, G_TUNE, G_PRE,
  /* tail */
  CL_LEV, CL_FROM, CL_XF, CL_HOLD, CL_DEC, CL_CURVE, CL_HP, CL_SAT,
  /* output */
  M_CLIP, M_CTYPE, MON,
  /* each block's switch (the tick's is TON): they turn it off without losing its level */
  G_ON, C_ON, P_ON, S_ON, F_ON, R_ON, CL_ON, M_ON,
  NP
};

/* name and group: as the host shows them. def: the neutral value, used to fill in whatever a recipe is missing (it is not
   the factory value). */
struct Spec { const char* id; const char* name; const char* group; double min, max, step, def; const char* unit; bool log; };
extern const Spec SPECS[NP];

/* the factory kick */
extern const double FACTORY[NP];
extern const char* const FACTORY_NAME;
void factory(double* p);
void defaults(double* p);

double ratio(const double* p);     /* how much the pitch of the whole kick is shifted (key or Transpose) */
double maxSeconds();               /* the longest possible hit */

struct Synth {
  void prepare(double sr);
  /* renders a recipe. L/R: what you hear (depending on "Listen to"). layer[0..2]: knock, body and tail on their own (mono,
     with the same gain as in the mix, before the room and the clipper). */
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
