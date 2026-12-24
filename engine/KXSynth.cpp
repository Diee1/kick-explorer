/* Kick Explorer. Copyright (C) 2026 Diee_1. SPDX-License-Identifier: AGPL-3.0-only */
#include "KXSynth.h"
#include <algorithm>
#include <cmath>

using lab::TAU; using lab::PI; using lab::jsRound;

namespace kx {

/* id, name, group, min, max, step, neutral, unit, logarithmic */
const Spec SPECS[NP] = {
  { "end",   "End note",          "tone",   30,   120,   .01,  50,    "Hz", true },
  { "start", "Start pitch",       "tone",   40,   2000,  1,    300,   "Hz", true },
  { "t1",    "Fast drop",         "tone",   .5,   100,   .1,   8,     "ms", true },
  { "t2",    "Slow drop",         "tone",   5,    600,   1,    60,    "ms", true },
  { "mix",   "Fast drop amount",  "tone",   0,    100,   1,    40,    "%",  false },
  { "trans", "Transpose",         "tone",   -12,  12,    .01,  0,     "st", false },
  { "phase", "Start phase",       "tone",   0,    180,   1,    0,     "°",  false },
  { "att",   "Attack",            "vol",    0,    80,    .1,   .5,    "ms", false },
  { "hold",  "Hold",              "vol",    0,    1000,  1,    100,   "ms", false },
  { "dec",   "Decay",             "vol",    10,   2000,  1,    400,   "ms", true },
  { "curve", "Decay curve",       "vol",    .2,   8,     .01,  1,     "×",  true },
  { "click", "Level",             "click",  -60,  30,    .1,   -24,   "dB", false },
  { "cdur",  "Length",            "click",  .2,   150,   .1,   3,     "ms", true },
  { "ctone", "Tone",              "click",  100,  16000, 1,    4000,  "Hz", true },
  { "cq",    "Focus",             "click",  .3,   30,    .01,  .7,    "",   true },
  { "drive", "Amount",            "sat",    0,    36,    .1,   6,     "dB", false },
  { "dtype", "Type",              "sat",    0,    2,     1,    0,     "",   false },
  { "asym",  "Asymmetry",         "sat",    -100, 100,   1,    0,     "%",  false },
  { "hp",    "High-pass",         "filt",   10,   300,   1,    20,    "Hz", true },
  { "lp",    "Low-pass",          "filt",   200,  20000, 1,    16000, "Hz", true },
  { "cflt",  "Filter",            "click",  0,    1,     1,    0,     "",   false },
  { "nhp",   "From",              "click",  50,   16000, 1,    1000,  "Hz", true },
  { "nlp",   "Up to",             "click",  200,  20000, 1,    16000, "Hz", true },
  { "plev",  "Amount",            "punch",  0,    36,    .1,   0,     "dB", false },
  { "pdur",  "Length",            "punch",  .2,   80,    .1,   3,     "ms", true },
  { "tlev",  "Level",             "tick",   -60,  24,    .1,   -60,   "dB", false },
  { "tfreq", "Tone",              "tick",   200,  8000,  1,    2500,  "Hz", true },
  { "tdur",  "Length",            "tick",   .3,   40,    .1,   2,     "ms", true },
  { "tsq",   "Shape",             "tick",   0,    100,   1,    0,     "%",  false },
  { "tsw",   "Sweep",             "tick",   1,    4,     .01,  1,     "×",  false },
  { "grit",  "Texture",           "sat",    0,    100,   1,    0,     "%",  false },
  { "gdrive","Texture hardness",  "sat",    0,    36,    .1,   12,    "dB", false },
  { "room",  "Amount",            "room",   0,    100,   1,    0,     "%",  false },
  { "rtime", "Time",              "room",   50,   2000,  1,    400,   "ms", true },
  { "rsize", "Size",              "room",   30,   150,   1,    70,    "%",  false },
  { "rtone", "Brightness",        "room",   500,  16000, 1,    5000,  "Hz", true },
  { "cut",   "Cut",               "vol",    0,    2000,  1,    0,     "ms", false },
  { "ton",   "On",                "tick",   0,    1,     1,    1,     "",   false },
  { "key",   "Key",               "key",    0,    12,    1,    0,     "",   false },
  { "kmode", "Mode",              "key",    0,    1,     1,    0,     "",   false },
  { "koct",  "Octave",            "key",    -1,   1,     1,    0,     "",   false },
  { "ktgt",  "Tune to",           "key",    0,    1,     1,    0,     "",   false },
  { "rtune", "Resonances",        "room",   0,    1,     1,    0,     "",   false },
  /* knock (wood) */
  { "g_lev",   "Level",           "knock",  -60,  30,    .1,   -60,   "dB", false },
  { "g_f",     "Pitch",           "knock",  150,  5000,  1,    1000,  "Hz", true },
  { "g_n",     "Resonances",      "knock",  1,    4,     1,    3,     "",   false },
  { "g_spr",   "Spread",          "knock",  1.05, 3,     .01,  1.6,   "×",  false },
  { "g_tilt",  "Low / high",      "knock",  -100, 100,   1,    -30,   "%",  false },
  { "g_dec",   "Length",          "knock",  1,    80,    .1,   10,    "ms", true },
  { "g_damp",  "Highs fade first","knock",  0,    2,     .01,  1,     "",   false },
  { "g_noise", "Noise",           "knock",  0,    100,   1,    30,    "%",  false },
  { "g_q",     "Noise focus",     "knock",  1,    40,    .1,   8,     "",   true },
  { "g_bend",  "Pitch drop",      "knock",  0,    24,    .1,   4,     "st", false },
  { "g_bt",    "Drop time",       "knock",  .2,   30,    .1,   2,     "ms", true },
  { "g_att",   "Attack",          "knock",  0,    5,     .01,  .1,    "ms", false },
  { "g_sat",   "Hardness",        "knock",  0,    30,    .1,   0,     "dB", false },
  { "g_tune",  "Tuning",          "knock",  0,    1,     1,    1,     "",   false },
  { "g_pre",   "Position",        "knock",  0,    1,     1,    0,     "",   false },
  /* tail */
  { "cl_lev",   "Level",          "tail",   -60,  12,    .1,   -60,   "dB", false },
  { "cl_from",  "Starts at",      "tail",   0,    400,   1,    60,    "ms", false },
  { "cl_xf",    "Fade in",        "tail",   1,    200,   .1,   30,    "ms", true },
  { "cl_hold",  "Hold",           "tail",   0,    1000,  1,    120,   "ms", false },
  { "cl_dec",   "Decay",          "tail",   10,   2000,  1,    300,   "ms", true },
  { "cl_curve", "Decay curve",    "tail",   .2,   8,     .01,  2,     "×",  true },
  { "cl_hp",    "High-pass",      "tail",   10,   150,   1,    10,    "Hz", true },
  { "cl_sat",   "Saturation",     "tail",   0,    24,    .1,   0,     "dB", false },
  /* output */
  { "m_clip",  "Clipper",         "out",    0,    24,    .1,   0,     "dB", false },
  { "m_ctype", "Clipper type",    "out",    0,    1,     1,    0,     "",   false },
  { "mon",     "Listen to",       "out",    0,    3,     1,    0,     "",   false },
  /* switches */
  { "g_on",    "On",              "knock",  0,    1,     1,    1,     "",   false },
  { "c_on",    "On",              "click",  0,    1,     1,    1,     "",   false },
  { "p_on",    "On",              "punch",  0,    1,     1,    1,     "",   false },
  { "s_on",    "On",              "sat",    0,    1,     1,    1,     "",   false },
  { "f_on",    "On",              "filt",   0,    1,     1,    1,     "",   false },
  { "r_on",    "On",              "room",   0,    1,     1,    1,     "",   false },
  { "cl_on",   "On",              "tail",   0,    1,     1,    1,     "",   false },
  { "m_on",    "Clipper on",      "out",    0,    1,     1,    1,     "",   false },
};

const char* const FACTORY_NAME = "Diee Kick";
const double FACTORY[NP] = {
  49, 268, 31.9, 47, 34, 0, 19, 20, 0, 604, 3.02, 5.4, 50, 523, 1.46, 2.1, 1, 0, 10, 20000,
  0, 200, 1000, 14.2, 18.8, -60, 500, 8, 100, 1, 100, 0, 2, 2000, 150, 16000, 776,
  0, 6, 0, 0, 0, 0,
  /* knock */
  -1.1, 1007, 4, 1.6, -30, 10, 1, 30, 8, 4, 2, .1, 0, 1, 0,
  /* tail: off (the other values are a good place to start) */
  -60, 60, 30, 120, 300, 2, 10, 0,
  /* output */
  1.6, 1, 0,
  /* switches */
  1, 1, 1, 1, 1, 1, 1, 1,
};

void defaults(double* p) { for (int i = 0; i < NP; i++) p[i] = SPECS[i].def; }
void factory(double* p) { for (int i = 0; i < NP; i++) p[i] = FACTORY[i]; }

static const double PEAK = std::pow(10.0, -.3 / 20), FLOOR_ = std::pow(10.0, -90.0 / 20);
static constexpr double SQRT1_2 = 0.7071067811865476;
/* room: Freeverb's combs and allpasses (Jezar at Dreampoint, 2000, public domain), in samples at 44.1 kHz; the right channel
   is 23 samples longer (Freeverb's "stereo spread") */
static const int COMBS[4] = { 1116, 1277, 1422, 1557 }, APS[2] = { 556, 341 };
static constexpr int SPREAD = 23; static constexpr double ROOM_HP = 120;
static const int SCALES[2][7] = { { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 4, 5, 7, 9, 11 } };   /* natural minor and major */
static int I(double v) { return (int)v; }
static double shape(double x, int type) {
  if (type == 1) return x > 1 ? 1 : (x < -1 ? -1 : x);     /* hard: clipping */
  if (type == 2) return std::sin(x * PI / 2);              /* fold */
  return std::tanh(x);                                     /* soft */
}
static double hzOf(double n) { return 440 * std::pow(2.0, (n - 69) / 12); }
static int scalePcs(const double* p, int* out) {
  int r = I(p[KEY]) - 1; const int* s = SCALES[I(p[KMODE])];
  for (int i = 0; i < 7; i++) out[i] = (r + s[i]) % 12;
  return 7;
}
/* the note closest to f among the pitch classes pcs (0 C … 11 B) */
static double nearest(double f, const int* pcs, int n) {
  double m = 12 * std::log2(f / 440) + 69, best = 0, bd = 1e9;
  for (int i = 0; i < n; i++) {
    double nn = pcs[i] + 12 * jsRound((m - pcs[i]) / 12), dd = std::fabs(m - nn);
    if (dd < bd) { bd = dd; best = nn; }
  }
  return hzOf(best);
}
/* Without a key, whatever Transpose says. With a key, the kick's own note (the one closest to the end note) takes the
   shortest way (-6 to +5 semitones) to the root (or the fifth), plus the octave, and the end note lands exactly on it. */
double ratio(const double* p) {
  int key = I(p[KEY]);
  if (key < 1) return std::pow(2.0, p[TRANS] / 12);
  int tg = (key - 1 + (I(p[KTGT]) ? 7 : 0)) % 12;
  double n0 = std::floor(12 * std::log2(p[END] / 440) + 69 + .5);
  int d = (int)std::fmod(std::fmod(tg - n0, 12) + 12, 12);
  if (d > 5) d -= 12;
  return hzOf(n0 + d + 12 * I(p[KOCT])) / p[END];
}
static double tickHz(const double* p) { int pc = I(p[KEY]) - 1; return I(p[KEY]) > 0 ? nearest(p[TFREQ], &pc, 1) : p[TFREQ]; }
static double clickHz(const double* p) {
  if (I(p[KEY]) <= 0) return p[CTONE];
  int pcs[7]; int n = scalePcs(p, pcs); return nearest(p[CTONE], pcs, n);
}

double maxSeconds() {
  double body = SPECS[ATT].max + SPECS[HOLD].max + SPECS[DEC].max;
  double tail = SPECS[CL_FROM].max + SPECS[CL_XF].max + SPECS[CL_HOLD].max + SPECS[CL_DEC].max;
  return std::fmax(body, tail) / 1000 + .05 + SPECS[RTIME].max / 1000;
}

/* ---------- the wooden knock: up to 4 resonances (modal synthesis) ---------- */
struct Knock {
  int n = 0; bool on = false;
  double f[4] = {}, a[4] = {}, tau[4] = {}, ng[4] = {}, ph[4] = {};
  double lev = 0, nz = 0, bend = 0, bt = 1, att = 0, gs = 0, gsn = 1, sr = 1, len = 0;
  lab::BQLin bp[4]; lab::Rng rng;
  void init(const double* p, double sampleRate) {
    sr = sampleRate; on = p[G_LEV] > -59.95; n = I(p[G_N]); if (n < 1) n = 1; if (n > 4) n = 4;
    lev = std::pow(10.0, p[G_LEV] / 20); nz = p[G_NOISE] / 100;
    bend = p[G_BEND] / 12; bt = p[G_BT] / 1000; att = p[G_ATT] / 1000;
    gs = std::pow(10.0, p[G_SAT] / 20); gsn = std::tanh(gs);
    bool tune = I(p[KEY]) > 0 && I(p[G_TUNE]) == 1;
    int pcs[7]; int np = tune ? scalePcs(p, pcs) : 0;
    double f0 = p[G_F], dec = p[G_DEC] / 1000, asum = 0, tmax = 0;
    for (int k = 0; k < n; k++) {
      double fk = f0 * std::pow(p[G_SPR], k);
      if (np) fk = nearest(fk, pcs, np);                     /* with a key, no resonance is out of tune */
      fk = std::fmin(fk, sr * .45);
      f[k] = fk;
      a[k] = std::pow(10.0, (p[G_TILT] / 100) * k * 6 / 20); /* ±6 dB per resonance with the knob at either end */
      asum += a[k];
      tau[k] = dec * std::pow(f0 / fk, p[G_DAMP]);
      tmax = std::fmax(tmax, tau[k]);
      bp[k].set(lab::BP, fk, p[G_Q], sr);
      /* the filtered noise, at roughly the same level as the sine (uniform white noise: RMS 0.577; a band-pass lets
         through about (pi/2)·(f/Q) of the full width sr/2) */
      double frac = std::fmin(1.0, (PI / 2) * (fk / p[G_Q]) / (sr / 2));
      ng[k] = SQRT1_2 / (0.5773502691896258 * std::sqrt(frac));
      ph[k] = 0;
    }
    for (int k = 0; k < n; k++) a[k] /= asum;
    rng = lab::Rng(777);
    len = att + tmax * 12;                                  /* down to about -100 dB */
  }
  double next(double t) {
    double b = std::pow(2.0, bend * std::exp(-t / bt)), w = rng.next() * 2 - 1, s = 0;
    double env0 = att > 0 && t < att ? t / att : 1;
    for (int k = 0; k < n; k++) {
      double sn = std::sin(TAU * ph[k]);
      ph[k] += f[k] * b / sr; if (ph[k] >= 1) ph[k] -= 1;
      double ns = bp[k].run(w) * ng[k];
      s += a[k] * std::exp(-t / tau[k]) * ((1 - nz) * sn + nz * ns);
    }
    s *= env0;
    if (gs > 1.0000001) s = std::tanh(s * gs) / gsn;
    return s * lev;
  }
};

/* ---------- the tail: the body's own sine with a separate envelope ---------- */
struct Tail {
  bool on = false; double lev = 0, from = 0, xf = 1, hold = 0, dec = 1, cv = 1, gs = 1, gsn = 1, len = 0; bool hp = false;
  lab::BQLin f;
  void init(const double* p, double sr) {
    on = p[CL_LEV] > -59.95; lev = std::pow(10.0, p[CL_LEV] / 20);
    from = p[CL_FROM] / 1000; xf = p[CL_XF] / 1000; hold = p[CL_HOLD] / 1000; dec = p[CL_DEC] / 1000; cv = p[CL_CURVE];
    gs = std::pow(10.0, p[CL_SAT] / 20); gsn = std::tanh(gs);
    hp = p[CL_HP] > 10.5; if (hp) f.set(lab::HP, p[CL_HP], SQRT1_2, sr);
    len = from + xf / 2 + hold + dec;
  }
  double next(double t, double sine) {
    double u = (t - (from - xf / 2)) / xf, e;
    if (u <= 0) e = 0; else if (u >= 1) e = 1; else e = .5 - .5 * std::cos(PI * u);
    double tr = t - from;
    if (tr > hold) { double v = (tr - hold) / dec; e *= v >= 1 ? 0 : std::pow(1 - v, cv); }
    double s = sine;
    if (gs > 1.0000001) s = std::tanh(s * gs) / gsn;
    s *= e * lev;
    return hp ? f.run(s) : s;
  }
};

void Synth::prepare(double sampleRate) {
  sr = sampleRate;
  cap = (int)std::ceil(maxSeconds() * sr) + 2;
  for (auto* b : { &yb, &yg, &yc, &ysum, &l, &r, &send, &sum, &comb, &v, &out }) b->assign((size_t)cap, 0.0);
  L = R = ysum.data(); length = 0; stereo = false;
}

/* room: 4 parallel combs (y[n] = x[n-D] + g·y[n-D], with g set by the time), 2 allpasses in series and a low-pass.
   In key: each comb rings on the closest note of the scale, the same in both channels. */
void Synth::roomChannel(const double* x, int N, const double* p, int extra, double* res) {
  double sz = p[RSIZE] / 100 * sr / 44100, rt = p[RTIME] / 1000;
  int pcs[7]; int np = (p[RTUNE] >= .5 && I(p[KEY]) > 0) ? scalePcs(p, pcs) : 0;
  double* s = sum.data(); double* c = comb.data();
  for (int n = 0; n < N; n++) s[n] = 0;
  for (int i = 0; i < 4; i++) {
    int D = np ? (int)std::fmax(1, jsRound(sr / nearest(sr / std::fmax(1, jsRound(COMBS[i] * sz)), pcs, np)))
               : (int)std::fmax(1, jsRound((COMBS[i] + extra) * sz));
    double g = std::pow(10.0, -3 * D / (rt * sr));
    for (int n = 0; n < N; n++) c[n] = 0;
    for (int n = D; n < N; n++) c[n] = x[n - D] + g * c[n - D];
    for (int n = 0; n < N; n++) s[n] += c[n] * .25;
  }
  double* cur = s; double* vv = v.data();
  double* outs[2] = { out.data(), res };
  for (int i = 0; i < 2; i++) {
    int Da = (int)std::fmax(1, jsRound((APS[i] + extra) * sz));
    double* o = outs[i];
    for (int n = 0; n < N; n++) { vv[n] = cur[n] + (n >= Da ? .5 * vv[n - Da] : 0); o[n] = (n >= Da ? vv[n - Da] : 0) - cur[n]; }
    cur = o;
  }
  lab::BQLin lp; lp.set(lab::LP, p[RTONE], SQRT1_2, sr);
  for (int n = 0; n < N; n++) res[n] = lp.run(res[n]);
}

int Synth::render(const double* recipe) {
  /* ---- the switches: a block that is off does nothing, but keeps its values ---- */
  double p[NP]; for (int i = 0; i < NP; i++) p[i] = recipe[i];
  if (p[G_ON] < .5) p[G_LEV] = -60;
  if (p[P_ON] < .5) p[PLEV] = 0;
  if (p[S_ON] < .5) p[GRIT] = 0;
  if (p[R_ON] < .5) p[ROOM] = 0;
  if (p[CL_ON] < .5) p[CL_LEV] = -60;
  if (p[M_ON] < .5) p[M_CLIP] = 0;
  const bool clickOn = p[C_ON] >= .5, satOn = p[S_ON] >= .5, filtOn = p[F_ON] >= .5;

  /* ---- the hit, sample by sample ---- */
  double k = ratio(p), fEnd = p[END] * k, fSt = p[START] * k;
  double t1 = p[T1] / 1000, t2 = p[T2] / 1000, w = p[MIX] / 100;
  double att = p[ATT] / 1000, hold = p[HOLD] / 1000, dec = p[DEC] / 1000, cv = p[CURVE];
  double room = p[ROOM] / 100;
  Knock G; G.init(p, sr);
  Tail C; C.init(p, sr);
  double len = att + hold + dec;
  if (C.on) len = std::fmax(len, C.len);
  if (G.on) len = std::fmax(len, G.len);
  len = len + .05 + (room > 0 ? p[RTIME] / 1000 : 0);
  if (p[CUT] > 0) len = std::fmin(len, p[CUT] / 1000 + .003);
  int N = (int)std::ceil(len * sr);
  if (N > cap) N = cap;
  lab::Rng rng(12345); double cl = clickOn ? std::pow(10.0, p[CLICK] / 20) : 0, ctau = p[CDUR] / 1000;
  lab::BQLin bp, nhp, nlp, hp1, lp1;
  bp.set(lab::BP, clickHz(p), p[CQ], sr); nhp.set(lab::HP, p[NHP], SQRT1_2, sr); nlp.set(lab::LP, p[NLP], SQRT1_2, sr);
  int cf = I(p[CFLT]);
  double g = std::pow(10.0, p[DRIVE] / 20), bias = p[ASYM] / 200; int ty = I(p[DTYPE]); double off = shape(bias, ty);
  hp1.set(lab::HP, p[HP], SQRT1_2, sr); lp1.set(lab::LP, p[LP], SQRT1_2, sr);
  double gm = p[GRIT] / 100, gk = std::pow(10.0, p[GDRIVE] / 20), gn = std::tanh(gk);
  bool tick = p[TLEV] > -59.95 && p[TON] >= .5;
  double tl = std::pow(10.0, p[TLEV] / 20), td = p[TDUR] / 1000, tq = p[TSQ] / 100, tn = std::tanh(6.0), tph = 0, tfq = tickHz(p), tsw = p[TSW];
  double pk = std::pow(10.0, p[PLEV] / 20) - 1, pd = p[PDUR] / 1000;
  double ph = p[PHASE] / 360;
  bool pre = I(p[G_PRE]) == 1;
  double* B = yb.data(); double* Gb = yg.data(); double* Cb = yc.data(); double* Y = ysum.data();
  for (int n = 0; n < N; n++) {
    double t = n / sr;
    double f = fEnd + (fSt - fEnd) * (w * std::exp(-t / t1) + (1 - w) * std::exp(-t / t2));
    double sine = std::sin(TAU * ph), body = sine;
    ph += f / sr; if (ph >= 1) ph -= 1;
    if (gm > 0) body += gm * (std::tanh(body * gk) / gn - body);     /* texture: before the envelope */
    double a;
    if (t < att) a = t / att;
    else if (t < att + hold) a = 1;
    else { double u = (t - att - hold) / dec; a = u >= 1 ? 0 : std::pow(1 - u, cv); }
    double nz = rng.next() * 2 - 1;
    double c = (cf == 1 ? nlp.run(nhp.run(nz)) : bp.run(nz)) * cl * std::exp(-t / ctau);
    double x = body * a + c;
    if (tick) {
      double tf = tfq * (1 + (tsw - 1) * std::exp(-t / (td / 2))), s = std::sin(TAU * tph);
      tph += tf / sr;
      s = (1 - tq) * s + tq * std::tanh(6 * s) / tn;
      x += s * tl * std::exp(-t / td);
    }
    x *= 1 + pk * std::exp(-t / pd);                                 /* punch */
    double gv = G.on ? G.next(t) : 0;
    if (pre && G.on) x += gv;                                        /* the knock, through the body's saturation */
    if (satOn) x = shape(x * g + bias, ty) - off;
    double yb_ = filtOn ? lp1.run(hp1.run(x)) : x;
    double cv_ = C.on ? C.next(t, sine) : 0;
    B[n] = yb_; Gb[n] = gv; Cb[n] = cv_;
    double ysm = yb_;
    if (G.on && !pre) ysm += gv;
    if (C.on) ysm += cv_;
    Y[n] = ysm;
  }
  /* ---- room (leaves the sub alone: it stays mono) ---- */
  double* Lb = Y; double* Rb = Y;
  if (room > 0) {
    lab::BQLin hs; hs.set(lab::HP, ROOM_HP, SQRT1_2, sr);
    double* S = send.data();
    for (int n = 0; n < N; n++) S[n] = hs.run(Y[n]);
    Lb = l.data(); Rb = r.data();
    roomChannel(S, N, p, 0, Lb);
    for (int n = 0; n < N; n++) Lb[n] = Y[n] + room * Lb[n];
    roomChannel(S, N, p, SPREAD, Rb);
    for (int n = 0; n < N; n++) Rb[n] = Y[n] + room * Rb[n];
  }
  bool st = room > 0;
  /* ---- final clipper ---- */
  if (p[M_CLIP] > 0) {
    double gc = std::pow(10.0, p[M_CLIP] / 20); int ct = I(p[M_CTYPE]) == 1 ? 1 : 0;
    for (int n = 0; n < N; n++) { Lb[n] = shape(Lb[n] * gc, ct); if (st) Rb[n] = shape(Rb[n] * gc, ct); }
  }
  /* ---- cut (with a 3 ms fade), normalized to the mix, and trimmed at the silence ---- */
  if (p[CUT] > 0) {
    int c0 = (int)jsRound(p[CUT] / 1000 * sr), c1 = (int)jsRound(.003 * sr);
    for (int n = c0; n < N; n++) {
      double gg = n - c0 >= c1 ? 0 : 1 - (double)(n - c0) / c1;
      Lb[n] *= gg; if (Rb != Lb) Rb[n] *= gg; B[n] *= gg; Gb[n] *= gg; Cb[n] *= gg;
    }
  }
  double peak = 0;
  for (int n = 0; n < N; n++) { double al = std::fabs(Lb[n]), ar = std::fabs(Rb[n]); if (al > peak) peak = al; if (ar > peak) peak = ar; }
  double sc = peak > 0 ? PEAK / peak : 0; int last = 0;
  for (int n = 0; n < N; n++) {
    Lb[n] *= sc; if (Rb != Lb) Rb[n] *= sc;
    B[n] *= sc; Gb[n] *= sc; Cb[n] *= sc;
    if (std::fabs(Lb[n]) > FLOOR_ || std::fabs(Rb[n]) > FLOOR_) last = n;
  }
  length = N > 0 ? last + 1 : 0;
  layer[0] = Gb; layer[1] = B; layer[2] = Cb;
  /* ---- Listen to: one layer alone, with the same gain as in the mix ---- */
  int mon = I(p[MON]);
  if (mon >= 1 && mon <= 3) {
    const double* src = mon == 1 ? Gb : (mon == 2 ? B : Cb);
    int lastL = 0;
    for (int n = 0; n < N; n++) if (std::fabs(src[n]) > FLOOR_) lastL = n;
    L = R = src; stereo = false; length = N > 0 ? lastL + 1 : 0;
    return length;
  }
  L = Lb; R = Rb; stereo = st;
  return length;
}

} // namespace kx
