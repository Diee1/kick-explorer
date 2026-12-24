/* Kick Explorer. Copyright (C) 2026 Diee_1. SPDX-License-Identifier: AGPL-3.0-only */
/* The parameter table the host sees (FL Studio, Ableton...), without JUCE. Names and texts for the host are in English; the
   interface (ui/kick-explorer.html) has its own in each language.

   RULE: IDs are frozen. Never rename, remove or reorder them: saved projects depend on them. New parameters always go at the
   end. tests/param_ids.txt keeps the list, and a test fails if it changes.

   Order: "aud" (play) and "level" (output volume, not part of the sound), then the synthesizer's knobs in kx::Id order. That
   way new ones always land at the end. */
#pragma once
#include "KXSynth.h"
#include <string>
#include <vector>

namespace kx {

enum class PType { Float, Int, Bool, Choice, Trigger };        /* Trigger: a button, it fires when it goes On */

struct Param {
  std::string id, name, group, groupName;                      /* name: "Knock · Pitch" */
  PType type;
  double min, max, step, def;
  bool log;                                                    /* logarithmic knob: min·(max/min)^x */
  std::vector<std::string> choices;
};

constexpr int AUD = 0, LEVEL = 1, FIRST = 2;                   /* FIRST: where the synthesizer's knobs start */
inline int hostIndex(int synthId) { return FIRST + synthId; }

int numParams();
const Param& param(int i);
int paramIndex(const std::string& id);                         /* -1 if there is none */
/* snaps a value to its knob's step, in double: 0.06 comes back as exactly 0.06 even though the host stores it as a float */
double snapValue(int i, double v);
/* all: the values of the whole table (the key changes what you hear, and the text shows what you hear); nullptr: factory */
std::string formatValue(int i, double v, const double* all);
double parseValue(int i, const std::string& text, const double* all);
void defaultValues(double* out);

} // namespace kx
