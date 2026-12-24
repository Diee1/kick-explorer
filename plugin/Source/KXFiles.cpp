/* Kick Explorer. Copyright (C) 2026 Diee_1. SPDX-License-Identifier: AGPL-3.0-only */
#include "KXFiles.h"

namespace kxfiles {

/* KICK_EXPLORER_HOME: another folder for everything. The tests use it, so they never touch anyone's presets or settings */
static juce::File folder(juce::File::SpecialLocationType where, const char* inHome) {
  const auto home = juce::SystemStats::getEnvironmentVariable("KICK_EXPLORER_HOME", {});
  return home.isNotEmpty() ? juce::File(home).getChildFile(inHome) : juce::File::getSpecialLocation(where).getChildFile("Kick Explorer");
}
juce::File documents() { return folder(juce::File::userDocumentsDirectory, "Documents"); }
juce::File presets() { return documents().getChildFile("Presets"); }
juce::File appData() { return folder(juce::File::userApplicationDataDirectory, "AppData"); }

void log(const juce::String& line) {
  auto f = appData().getChildFile("ui.log");
  f.getParentDirectory().createDirectory();
  if (f.getSize() > (1 << 20)) f.deleteFile();
  f.appendText(juce::Time::getCurrentTime().toString(true, true, true, true) + "  " + line + "\n");
}

juce::String safeName(const juce::String& name, const juce::String& ifEmpty) {
  juce::String s;
  for (auto c : name) if (c >= 32 && !juce::String("\\/:*?\"<>|").containsChar(c)) s += juce::String::charToString(c);
  s = s.substring(0, 60).trim().trimCharactersAtEnd(". ");
  if (s.isEmpty()) return ifEmpty;
  /* names Windows keeps for itself */
  static const juce::StringArray RESERVED{ "con", "prn", "aux", "nul", "com1", "com2", "com3", "com4", "com5", "com6", "com7", "com8", "com9",
                                           "lpt1", "lpt2", "lpt3", "lpt4", "lpt5", "lpt6", "lpt7", "lpt8", "lpt9" };
  return RESERVED.contains(s.upToFirstOccurrenceOf(".", false, false).trim(), true) ? s + "_" : s;
}

juce::var listPresets(const juce::File& dir) {
  juce::Array<juce::var> list;
  auto files = dir.findChildFiles(juce::File::findFiles, false, "*.json");
  files.sort();
  for (auto& f : files) {
    if (f.getSize() > (1 << 16) || list.size() >= 1000) continue;            /* a preset is about 1 KB: this is something else */
    auto* o = new juce::DynamicObject();
    o->setProperty("file", f.getFileName()); o->setProperty("text", f.loadFileAsString());
    list.add(juce::var(o));
  }
  return list;
}

static bool away(const juce::File& f, bool toTrash) { return toTrash ? f.moveToTrash() : f.deleteFile(); }

juce::File savePreset(const juce::File& dir, const juce::String& name, const juce::String& text, bool toTrash) {
  dir.createDirectory();
  const auto base = safeName(name, "Kick");
  for (int k = 1; k < 1000; k++) {
    auto f = dir.getChildFile(base + (k > 1 ? " " + juce::String(k) : juce::String()) + ".json");
    if (f.existsAsFile()) {
      if (juce::JSON::parse(f)["name"].toString() != name) continue;
      away(f, toTrash);                                                      /* the previous version goes to the recycle bin */
    }
    return f.replaceWithText(text, false, false, "\n") ? f : juce::File();
  }
  return {};
}

bool deletePreset(const juce::File& dir, const juce::String& file, bool toTrash) {
  auto f = dir.getChildFile(file);
  return f.getParentDirectory() == dir && f.hasFileExtension("json") && f.existsAsFile() && away(f, toTrash);
}

} // namespace kxfiles
