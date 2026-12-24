# El sintetizador de kicks (KXSynth) y su tabla de parámetros (KXParams). C++17, sin JUCE ni otras dependencias.
add_library(kx_engine STATIC KXSynth.cpp KXSynth.h KXParams.cpp KXParams.h lab/Dsp.h)
target_include_directories(kx_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(kx_engine PUBLIC cxx_std_17)
# Sin reordenar operaciones ni fusionar multiplicaciones y sumas (FMA): el C++ tiene que dar el mismo kick que el JS.
if(MSVC)
  target_compile_options(kx_engine PRIVATE /fp:precise /W4 /permissive-)
else()
  target_compile_options(kx_engine PRIVATE -ffp-contract=off -fno-fast-math -Wall -Wextra)
endif()
