# The kick synthesizer (KXSynth) and its parameter table (KXParams). C++17, without JUCE or other dependencies.
add_library(kx_engine STATIC KXSynth.cpp KXSynth.h KXParams.cpp KXParams.h lab/Dsp.h)
target_include_directories(kx_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(kx_engine PUBLIC cxx_std_17)
# No reordered operations and no fused multiply-adds (FMA): the C++ must give the same kick as the JavaScript.
if(MSVC)
  target_compile_options(kx_engine PRIVATE /fp:precise /W4 /permissive-)
else()
  target_compile_options(kx_engine PRIVATE -ffp-contract=off -fno-fast-math -Wall -Wextra)
endif()
