cmake_minimum_required(VERSION 3.22)
project(KickExplorer VERSION 0.9.0 LANGUAGES C CXX)

option(KX_PLUGIN "Compilar el plugin (la primera vez baja JUCE)" ON)
option(KX_COPY_PLUGIN "Copiar el VST3 a la carpeta del usuario (%LOCALAPPDATA%/Programs/Common/VST3) al compilar" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  # las librerías de C++ van adentro del plugin: así anda en un Windows recién instalado
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  add_compile_options(/utf-8 /MP)
endif()

enable_testing()
add_subdirectory(engine)   # el sintetizador y la tabla de parámetros, sin JUCE

if(KX_PLUGIN)
  # JUCE 9.0.4. Para usar una copia que ya tengas: -DFETCHCONTENT_SOURCE_DIR_JUCE=ruta/a/JUCE
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 454fe891acc8204f99f4ef1e3a28c84b1a4da145)
  FetchContent_MakeAvailable(JUCE)
  add_subdirectory(plugin)
endif()

add_subdirectory(tests)
