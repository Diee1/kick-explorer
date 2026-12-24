# Kick Explorer, the plugin: VST3 + Standalone. The interface is ui/kick-explorer.html, embedded in the binary.
set(KX_COPY)
if(KX_COPY_PLUGIN)
  file(TO_CMAKE_PATH "$ENV{LOCALAPPDATA}/Programs/Common/VST3" KX_VST3_DIR)
  set(KX_COPY COPY_PLUGIN_AFTER_BUILD TRUE VST3_COPY_DIR "${KX_VST3_DIR}")
endif()

# PLUGIN_CODE and PLUGIN_MANUFACTURER_CODE identify the plugin in saved projects: never change them
juce_add_plugin(KickExplorer
  COMPANY_NAME "Diee"
  COMPANY_WEBSITE "https://github.com/Diee1/kick-explorer"
  COMPANY_COPYRIGHT "Copyright (C) 2026 Diee_1. Free software under the AGPL-3.0"
  DESCRIPTION "Kick drum synthesizer"
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/icon.png"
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
  JUCE_USE_FLAC=0 JUCE_USE_OGGVORBIS=0 JUCE_USE_OPUS=0 JUCE_USE_MP3AUDIOFORMAT=0 JUCE_USE_WINDOWS_MEDIA_FORMAT=0   # it reads no audio files
  JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(KickExplorer
  PRIVATE kx_engine KxUiData juce::juce_audio_utils juce::juce_gui_extra
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
