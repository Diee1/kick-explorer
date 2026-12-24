cmake_minimum_required(VERSION 3.22)
project(KickExplorer VERSION 0.9.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/utf-8 /MP)
endif()

enable_testing()
add_subdirectory(engine)   # el sintetizador y la tabla de parámetros, sin JUCE
add_subdirectory(tests)
