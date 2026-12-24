# el motor y la tabla de parámetros
add_executable(kx_test kx_test.cpp)
target_link_libraries(kx_test PRIVATE kx_engine)
add_test(NAME motor COMMAND kx_test ${CMAKE_CURRENT_SOURCE_DIR}/param_ids.txt ${CMAKE_CURRENT_SOURCE_DIR}/sonido.txt)

# lo que necesita Node: la página suena igual que el motor, los presets están bien, y la interfaz en un navegador sin ventana
find_program(NODE_EXE node HINTS "$ENV{ProgramFiles}/nodejs")
if(NODE_EXE)
  add_test(NAME pagina COMMAND ${NODE_EXE} ${CMAKE_CURRENT_SOURCE_DIR}/check_js.js $<TARGET_FILE:kx_test>)
  add_test(NAME presets COMMAND ${NODE_EXE} ${CMAKE_SOURCE_DIR}/tools/presets.js --check)
  add_test(NAME interfaz COMMAND ${NODE_EXE} ${CMAKE_CURRENT_SOURCE_DIR}/ui_test.js)
  set_tests_properties(interfaz PROPERTIES SKIP_RETURN_CODE 2)   # sin Edge ni Chrome, se saltea
endif()

if(KX_PLUGIN)
  # el procesador sin DAW, y el .vst3 terminado cargado en un host
  juce_add_console_app(kx_plugintest PRODUCT_NAME "kx_plugintest")
  target_sources(kx_plugintest PRIVATE plugin_test.cpp ../plugin/Source/KXProcessor.cpp ../plugin/Source/KXFiles.cpp)
  target_include_directories(kx_plugintest PRIVATE ../plugin/Source)
  target_compile_definitions(kx_plugintest PRIVATE KX_NO_UI=1 JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
  target_link_libraries(kx_plugintest PRIVATE kx_engine juce::juce_audio_processors juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
  get_target_property(KX_VST3 KickExplorer_VST3 JUCE_PLUGIN_ARTEFACT_FILE)
  if(NODE_EXE)
    add_test(NAME plugin COMMAND kx_plugintest ${NODE_EXE} ${CMAKE_CURRENT_SOURCE_DIR}/wav_ref.js)
    add_test(NAME ventana COMMAND ${NODE_EXE} ${CMAKE_CURRENT_SOURCE_DIR}/vst3_test.js $<TARGET_FILE:kx_plugintest> ${KX_VST3})   # el .vst3 con su ventana abierta
  else()
    add_test(NAME plugin COMMAND kx_plugintest)
  endif()
  add_test(NAME vst3 COMMAND kx_plugintest --vst3 ${KX_VST3})
endif()
