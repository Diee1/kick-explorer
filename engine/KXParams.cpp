/* Kick Explorer. Copyright (C) 2026 Diee_1. SPDX-License-Identifier: AGPL-3.0-only */
#include "KXParams.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace kx {

namespace {

const char* const NOTES[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

std::string dec(double v, int n) {
  char b[64]; std::snprintf(b, sizeof b, "%.*f", n, v);
  std::string s = b;
  if (s[0] == '-' && s.find_first_of("123456789") == std::string::npos) s.erase(0, 1);     /* "-0.0" -> "0.0" */
  return s;
}
int decimals(double st) { return st >= 1 ? 0 : (int)std::fmax(0, std::ceil(-std::log10(st) - 1e-9)); }
std::string noteOf(double f) {
  int k = (int)lab::jsRound(12 * std::log2(f / 440) + 69);
  return std::string(NOTES[((k % 12) + 12) % 12]) + std::to_string((int)std::floor(k / 12.0) - 1);
}
std::string hz(double v) { return v >= 1000 ? dec(v / 1000, 2) + " kHz" : dec(v, 0) + " Hz"; }

const char* groupLabel(const char* g) {
  static const char* const N[][2] = { { "tone", "Tone" }, { "vol", "Volume" }, { "click", "Click" }, { "sat", "Saturation" },
    { "filt", "Filters" }, { "punch", "Punch" }, { "tick", "Tick" }, { "room", "Room" }, { "key", "Key" }, { "knock", "Knock" },
    { "tail", "Tail" }, { "out", "Output" } };
  for (auto& n : N) if (!std::strcmp(n[0], g)) return n[1];
  return g;
}

bool isSwitch(int id) { return id == TON || (id >= G_ON && id <= M_ON); }
std::vector<std::string> choicesOf(int id) {
  switch (id) {
    case DTYPE: return { "Soft", "Hard", "Fold" };
    case CFLT: return { "Band-pass", "High + low cut" };
    case KEY: { std::vector<std::string> k{ "Free" }; for (auto* n : NOTES) k.push_back(n); return k; }
    case KMODE: return { "Minor", "Major" };
    case KTGT: return { "Root", "Fifth" };
    case RTUNE: return { "Free", "In key" };
    case G_TUNE: return { "Free", "In key" };
    case G_PRE: return { "After saturation", "Before saturation" };
    case M_CTYPE: return { "Soft", "Hard" };
    case MON: return { "Everything", "Knock only", "Body only", "Tail only" };
    default: return {};
  }
}

std::vector<Param> buildTable() {
  std::vector<Param> t;
  t.push_back({ "aud", "Play", "play", "Play", PType::Trigger, 0, 1, 1, 0, false, {} });
  t.push_back({ "level", "Output level", "out", "Output", PType::Float, -24, 6, .1, -9.8, false, {} });
  for (int i = 0; i < NP; i++) {
    const Spec& s = SPECS[i];
    auto ch = choicesOf(i);
    PType ty = isSwitch(i) ? PType::Bool : (!ch.empty() ? PType::Choice : (i == KOCT || i == G_N ? PType::Int : PType::Float));
    std::string gn = groupLabel(s.group);
    t.push_back({ s.id, i == KEY ? gn : gn + " · " + s.name, s.group, gn, ty, s.min, s.max, s.step, FACTORY[i], s.log, ch });
  }
  return t;
}
const std::vector<Param>& table() { static const std::vector<Param> t = buildTable(); return t; }

/* the first number in the text (comma or dot; ×1000 if it says kHz) */
double firstNumber(const std::string& t, bool& ok) {
  static const std::string NUM = "+-0123456789.,";
  size_t a = t.find_first_of(NUM);
  ok = a != std::string::npos; if (!ok) return 0;
  std::string n;
  for (size_t k = a; k < t.size() && NUM.find(t[k]) != std::string::npos; k++) n += t[k] == ',' ? '.' : t[k];
  char* end = nullptr; double x = std::strtod(n.c_str(), &end);
  ok = end != n.c_str();
  return t.find("khz") != std::string::npos ? x * 1000 : x;
}
std::string lower(const std::string& s) {
  std::string t; for (char c : s) t += (char)std::tolower((unsigned char)c);
  while (!t.empty() && t.front() == ' ') t.erase(0, 1);
  while (!t.empty() && t.back() == ' ') t.pop_back();
  return t;
}
/* how much the key shifts the pitch shown by knob i (1: not at all) */
double pitchRatio(int id, const double* all) {
  if (id != END && id != START) return 1;
  double p[NP]; if (all) for (int j = 0; j < NP; j++) p[j] = all[FIRST + j]; else factory(p);
  return ratio(p);
}

} // namespace

int numParams() { return (int)table().size(); }
const Param& param(int i) { return table()[(size_t)i]; }
int paramIndex(const std::string& id) { for (int i = 0; i < numParams(); i++) if (param(i).id == id) return i; return -1; }
void defaultValues(double* out) { for (int i = 0; i < numParams(); i++) out[i] = param(i).def; }

double snapValue(int i, double v) {
  const Param& s = param(i);
  if (s.type == PType::Bool || s.type == PType::Trigger) return v > .5 ? 1 : 0;
  if (std::fabs(v - s.def) < 1e-6 * std::max(1.0, std::fabs(s.def))) return s.def;
  if (s.step < 1) { double inv = lab::jsRound(1 / s.step); v = lab::jsRound(v * inv) / inv; }     /* n / 100 = the double closest to "0.06" */
  else v = lab::jsRound(v / s.step) * s.step;
  return std::min(s.max, std::max(s.min, v));
}

/* the number always goes first, so the host can read it back */
std::string formatValue(int i, double v, const double* all) {
  const Param& s = param(i); const int id = i - FIRST;
  if (s.type == PType::Bool || s.type == PType::Trigger) return v > .5 ? "On" : "Off";
  if (s.type == PType::Choice) { int k = (int)v; return k >= 0 && k < (int)s.choices.size() ? s.choices[(size_t)k] : std::to_string(k); }
  if (i == LEVEL) return dec(v, 1) + " dB";
  switch (id) {
    case END: {
      double f = v * pitchRatio(id, all);
      if (all) { double p[NP]; for (int j = 0; j < NP; j++) p[j] = all[FIRST + j]; p[END] = v; f = v * ratio(p); }
      return dec(f, 1) + " Hz · " + noteOf(f);
    }
    case START: return hz(v * pitchRatio(id, all));
    case TLEV: case G_LEV: case CL_LEV: case CLICK: if (v <= -59.95) return "Off"; return (v > 0 ? "+" : "") + dec(v, 1) + " dB";
    case ROOM: case GRIT: case PLEV: case M_CLIP: case G_SAT: case CL_SAT: if (v <= 0) return "Off"; break;
    case CUT: if (v <= 0) return "No cut"; break;
    case KOCT: return v < -.5 ? "-1 octave" : (v > .5 ? "+1 octave" : "Normal");
    case TRANS: return (v > 0 ? "+" : "") + dec(v, 2) + " st";
    case G_TILT: return v < 0 ? dec(-v, 0) + "% low" : (v > 0 ? dec(v, 0) + "% high" : "Even");
    case G_N: return dec(v, 0);
    default: break;
  }
  const char* u = SPECS[id].unit;
  if (!std::strcmp(u, "Hz")) return hz(v);
  if (!std::strcmp(u, "%")) return dec(v, 0) + "%";
  if (!std::strcmp(u, "×")) return dec(v, decimals(s.step)) + "x";
  if (!std::strcmp(u, "°")) return dec(v, 0) + " deg";
  return dec(v, decimals(s.step)) + (*u ? std::string(" ") + u : std::string());
}

double parseValue(int i, const std::string& text, const double* all) {
  const Param& s = param(i); const int id = i - FIRST;
  std::string t = lower(text); bool ok = false;
  auto starts = [&](const char* p) { return t.rfind(p, 0) == 0; };
  if (s.type == PType::Bool || s.type == PType::Trigger) return starts("on") || starts("1") || starts("true") ? 1 : 0;
  if (s.type == PType::Choice) {
    for (size_t k = 0; k < s.choices.size(); k++) if (t == lower(s.choices[k])) return (double)k;
    double x = firstNumber(t, ok); return ok ? snapValue(i, x) : s.def;
  }
  if (starts("off")) return s.min;
  if (starts("no cut") || starts("normal") || starts("even")) return 0;
  double v = firstNumber(t, ok);
  if (!ok) return s.def;
  if (id == G_TILT && t.find("low") != std::string::npos) v = -v;
  return snapValue(i, v / pitchRatio(id, all));
}

} // namespace kx
