# Kick Explorer, el plugin: VST3 + Standalone. La interfaz es ui/kick-explorer.html, que va adentro del binario.
set(KX_COPY)
if(KX_COPY_PLUGIN)
  file(TO_CMAKE_PATH "$ENV{LOCALAPPDATA}/Programs/Common/VST3" KX_VST3_DIR)
  set(KX_COPY COPY_PLUGIN_AFTER_BUILD TRUE VST3_COPY_DIR "${KX_VST3_DIR}")
endif()

# PLUGIN_CODE y PLUGIN_MANUFACTURER_CODE identifican al plugin en los proyectos guardados: no se cambian nunca
juce_add_plugin(KickExplorer
  COMPANY_NAME "Diee"
  PLUGIN_MANUFACTURER_CODE Diee
  PLUGIN_CODE Kexp
  FORMATS VST3 Standalone
  PRODUCT_NAME "Kick Explorer"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  VST3_CATEGORIES Instrument Drum
  NEEDS_WEBVIEW2 TRUE
  ${KX_COPY})

juce_add_binary_data(KxUiData HEADER_NAME KxUiData.h NAMESPACE KxUiData SOURCES ../ui/kick-explorer.html)

target_sources(KickExplorer PRIVATE Source/KXProcessor.cpp Source/KXProcessor.h Source/KXEditor.cpp Source/KXEditor.h Source/KXFiles.cpp Source/KXFiles.h)
target_include_directories(KickExplorer PUBLIC Source)
target_compile_definitions(KickExplorer PUBLIC
  JUCE_WEB_BROWSER=1
  JUCE_USE_WIN_WEBVIEW2_WITH_STATIC_LINKING=1
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(KickExplorer
  PRIVATE kx_engine KxUiData juce::juce_audio_utils juce::juce_gui_extra
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
