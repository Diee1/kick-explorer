#pragma once
#include <juce_core/juce_core.h>

/* Lo que Kick Explorer guarda en el disco:
     Documentos/Kick Explorer            los WAV exportados
     Documentos/Kick Explorer/Presets    los presets propios, uno por archivo y con el mismo formato que la carpeta presets/ del
                                         repo: el que te guste se puede mandar tal cual
     %APPDATA%/Kick Explorer             los datos del navegador de la interfaz y ui.log (sus errores) */
namespace kxfiles {

juce::File documents();
juce::File presets();
juce::File appData();
void log(const juce::String& line);

/* un nombre que sirva para un archivo: sin los caracteres que Windows no acepta (el # de "F#m" sí se puede) */
juce::String safeName(const juce::String& name, const juce::String& ifEmpty);

/* [{ file, text }], en orden alfabético */
juce::var listPresets(const juce::File& dir);
/* guarda (o pisa, si ya había uno con ese nombre). Nunca pisa un preset distinto que por casualidad dé el mismo nombre de archivo */
juce::File savePreset(const juce::File& dir, const juce::String& name, const juce::String& text, bool toTrash = true);
bool deletePreset(const juce::File& dir, const juce::String& file, bool toTrash = true);

} // namespace kxfiles
