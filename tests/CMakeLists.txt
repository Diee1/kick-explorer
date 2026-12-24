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
