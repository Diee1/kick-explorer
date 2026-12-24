add_executable(kx_test kx_test.cpp)
target_link_libraries(kx_test PRIVATE kx_engine)
add_test(NAME motor COMMAND kx_test ${CMAKE_CURRENT_SOURCE_DIR}/param_ids.txt ${CMAKE_CURRENT_SOURCE_DIR}/sonido.txt)
