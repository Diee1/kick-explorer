/* Kick Explorer. Copyright (C) 2026 Diee_1. SPDX-License-Identifier: AGPL-3.0-only */
#pragma once
#include <juce_core/juce_core.h>

/* What Kick Explorer saves to disk:
     Documents/Kick Explorer            the exported WAVs
     Documents/Kick Explorer/Presets    your own presets, one per file and in the same format as the repo's presets/ folder: if
                                        you like one, you can send it as it is
     %APPDATA%/Kick Explorer            the interface's browser data and ui.log (its errors) */
namespace kxfiles {

juce::File documents();
juce::File presets();
juce::File appData();
void log(const juce::String& line);

/* a name that works for a file: without the characters Windows rejects (the # in "F#m" is fine) */
juce::String safeName(const juce::String& name, const juce::String& ifEmpty);

/* [{ file, text }], in alphabetical order */
juce::var listPresets(const juce::File& dir);
/* saves (or replaces, if there was one with that name). Never replaces a different preset that happens to give the same file name */
juce::File savePreset(const juce::File& dir, const juce::String& name, const juce::String& text, bool toTrash = true);
bool deletePreset(const juce::File& dir, const juce::String& file, bool toTrash = true);

} // namespace kxfiles
