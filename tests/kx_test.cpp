/* Pruebas del motor y de la tabla de parámetros, sin JUCE.
     kx_test ids.txt sonido.txt     corre todo; sale con 1 si algo falla
       1. el sonido no cambió: recetas guardadas en sonido.txt (grabadas con el prototipo) dan las mismas muestras
       2. las capas suman la mezcla y "Escuchar" da cada capa
       3. los interruptores: apagar un bloque es lo mismo que poner su perilla en cero
       4. recetas al azar: sin NaN, pico en -0,3 dBFS, dentro de la capacidad reservada
       5. la tabla: IDs iguales a ids.txt, valores que sobreviven el float del host, texto de ida y vuelta
   Herramientas:
     kx_test --ids                               los IDs, en orden (para tests/param_ids.txt)
     kx_test --fabrica                           el kick de fábrica: "id valor"
     kx_test --table                             la tabla de las perillas: "id min max paso neutro log"
     kx_test --batch recetas.txt salida.bin sr   cada línea, los NP valores; salida: int32 largo, int32 estéreo, L y R en double
     kx_test --wav salida.wav [sr] [id=valor...] la receta de fábrica con cambios, a WAV de 24 bits */
#include "KXParams.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <string>
#include <vector>

static int fails = 0;
static void check(bool ok, const char* what) { std::printf("  %s %s\n", ok ? "ok   " : "FALLA", what); if (!ok) fails++; }
static int synthId(const std::string& id) { for (int i = 0; i < kx::NP; i++) if (id == kx::SPECS[i].id) return i; return -1; }

static void writeWav(const char* path, const kx::Synth& s, int sr) {
  FILE* f = std::fopen(path, "wb"); if (!f) { std::printf("no pude escribir %s\n", path); return; }
  int ch = s.stereo ? 2 : 1, n = s.length;
  auto u32 = [&](unsigned x) { std::fwrite(&x, 4, 1, f); }; auto u16 = [&](unsigned x) { unsigned short y = (unsigned short)x; std::fwrite(&y, 2, 1, f); };
  unsigned bytes = (unsigned)(n * 3 * ch);
  std::fwrite("RIFF", 1, 4, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16((unsigned)ch);
  u32((unsigned)sr); u32((unsigned)(sr * 3 * ch)); u16((unsigned)(3 * ch)); u16(24); std::fwrite("data", 1, 4, f); u32(bytes);
  for (int j = 0; j < n; j++) for (int c = 0; c < ch; c++) {
    double x = std::min(1.0, std::max(-1.0, (c ? s.R : s.L)[j]));
    int q = (int)lab::jsRound(x * 8388607); unsigned char b[3] = { (unsigned char)(q & 255), (unsigned char)((q >> 8) & 255), (unsigned char)((q >> 16) & 255) };
    std::fwrite(b, 1, 3, f);
  }
  std::fclose(f);
}

static int batch(const char* in, const char* out, double sr) {
  FILE* fi = std::fopen(in, "r"); FILE* fo = std::fopen(out, "wb");
  if (!fi || !fo) { std::fprintf(stderr, "no pude abrir los archivos\n"); return 2; }
  kx::Synth s; s.prepare(sr); double p[kx::NP];
  for (;;) {
    int got = 0; for (int i = 0; i < kx::NP; i++) got += std::fscanf(fi, "%lf", &p[i]) == 1;
    if (got == 0) break;
    if (got != kx::NP) { std::fprintf(stderr, "receta incompleta\n"); return 2; }
    int n = s.render(p), st = s.stereo ? 1 : 0;
    std::fwrite(&n, 4, 1, fo); std::fwrite(&st, 4, 1, fo);
    std::fwrite(s.L, 8, (size_t)n, fo); std::fwrite(s.R, 8, (size_t)n, fo);
  }
  std::fclose(fi); std::fclose(fo); return 0;
}

struct Rand { unsigned s = 12345; double operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s / 4294967296.0; } };
static void randomRecipe(Rand& rnd, double* p) {
  for (int i = 0; i < kx::NP; i++) {
    const kx::Spec& sp = kx::SPECS[i]; double u = rnd();
    p[i] = sp.log ? sp.min * std::pow(sp.max / sp.min, u) : sp.min + (sp.max - sp.min) * u;
    if (sp.step >= 1) p[i] = std::round(p[i]);
  }
  p[kx::MON] = 0; if (rnd() < .5) p[kx::G_LEV] = rnd() * 30 - 10; if (rnd() < .5) p[kx::CL_LEV] = rnd() * 20 - 15;
}

/* sonido.txt: por receta, "receta nombre sr largo estereo", los pares id=valor y las muestras "indice L R" */
static void soundTest(const char* path) {
  FILE* f = std::fopen(path, "r"); check(f != nullptr, "sonido.txt se puede leer"); if (!f) return;
  char line[8192]; int n = 0, bad = 0; double worst = 0; kx::Synth s; double sr = 0; bool rendered = false;
  double p[kx::NP]; int len = 0, st = 0; std::string name;
  auto render = [&] { if (rendered) return; if (s.sr != sr) s.prepare(sr); s.render(p); rendered = true;
                      if (s.length != len || (s.stereo ? 1 : 0) != st) { bad++; std::printf("    %s a %.0f: largo %d, se esperaba %d\n", name.c_str(), sr, s.length, len); } };
  while (std::fgets(line, sizeof line, f)) {
    char nm[128]; int idx; double l, r;
    if (std::sscanf(line, "receta %127s %lf %d %d", nm, &sr, &len, &st) == 4) { name = nm; kx::defaults(p); rendered = false; n++; }
    else if (std::strchr(line, '=')) {
      for (char* tok = std::strtok(line, " \r\n"); tok; tok = std::strtok(nullptr, " \r\n")) {
        char* e = std::strchr(tok, '='); if (!e) continue;
        int i = synthId(std::string(tok, e)); if (i < 0) { bad++; std::printf("    no existe %s\n", tok); continue; }
        p[i] = std::atof(e + 1);
      }
    }
    else if (std::sscanf(line, "%d %lf %lf", &idx, &l, &r) == 3) {
      render(); if (idx >= s.length) { bad++; continue; }
      double d = std::fmax(std::fabs(s.L[idx] - l), std::fabs(s.R[idx] - r)); worst = std::fmax(worst, d); if (d > 1e-9) bad++;
    }
  }
  std::fclose(f);
  std::printf("    %d recetas, peor diferencia %.3g\n", n, worst);
  check(n >= 10 && bad == 0, "el sonido es el del prototipo (recetas grabadas, menos de 1e-9)");
}

int main(int argc, char** argv) {
  auto is = [&](const char* a) { return argc > 1 && !std::strcmp(argv[1], a); };
  if (is("--ids")) { for (int i = 0; i < kx::numParams(); i++) std::printf("%s\n", kx::param(i).id.c_str()); return 0; }
  if (is("--fabrica")) { for (int i = 0; i < kx::NP; i++) std::printf("%s %.17g\n", kx::SPECS[i].id, kx::FABRICA[i]); return 0; }
  if (is("--table")) { for (auto& s : kx::SPECS) std::printf("%s %.17g %.17g %.17g %.17g %d\n", s.id, s.min, s.max, s.step, s.def, s.log ? 1 : 0); return 0; }
  if (is("--batch") && argc >= 5) return batch(argv[2], argv[3], std::atof(argv[4]));
  if (is("--wav") && argc >= 3) {
    int sr = 48000, a = 3; if (argc > 3 && !std::strchr(argv[3], '=')) { sr = std::atoi(argv[3]); a = 4; }
    double p[kx::NP]; kx::fabrica(p);
    for (; a < argc; a++) { std::string s = argv[a]; auto e = s.find('='); int i = e == std::string::npos ? -1 : synthId(s.substr(0, e));
      if (i < 0) std::printf("no existe la perilla %s\n", s.c_str()); else p[i] = std::atof(s.c_str() + e + 1); }
    kx::Synth S; S.prepare(sr); S.render(p); writeWav(argv[2], S, sr);
    std::printf("%s: %.0f ms, %s\n", argv[2], 1000.0 * S.length / sr, S.stereo ? "estéreo" : "mono"); return 0;
  }
  if (argc < 3) { std::printf("uso: kx_test ids.txt sonido.txt\n"); return 2; }

  std::printf("Sonido\n");
  soundTest(argv[2]);
  {
    double p[kx::NP]; kx::fabrica(p); p[kx::ROOM] = 0; p[kx::M_CLIP] = 0; p[kx::G_LEV] = 0; p[kx::CL_LEV] = -6; p[kx::DEC] = 150;
    kx::Synth S; S.prepare(48000); S.render(p);
    std::vector<double> mix(S.L, S.L + S.length), lay[3];
    for (int k = 0; k < 3; k++) lay[k].assign(S.layer[k], S.layer[k] + S.length);
    double worst = 0; bool sounds = true;
    for (int j = 0; j < S.length; j++) worst = std::fmax(worst, std::fabs(lay[0][j] + lay[1][j] + lay[2][j] - mix[j]));
    for (auto& l : lay) { double e = 0; for (double x : l) e += x * x; sounds = sounds && e > 0; }
    check(worst < 1e-12 && sounds, "golpe + cuerpo + cola = la mezcla");
    bool ok = true;
    for (int m = 1; m <= 3; m++) {
      p[kx::MON] = m; kx::Synth T; T.prepare(48000); T.render(p); ok = ok && T.length > 0;
      for (int j = 0; j < T.length && j < (int)lay[m - 1].size(); j++) ok = ok && std::fabs(T.L[j] - lay[m - 1][j]) < 1e-12;
    }
    check(ok, "Escuchar una capa da esa capa");
  }
  {
    /* cada interruptor contra su perilla en cero, sobre una receta con todo prendido */
    double base[kx::NP]; kx::fabrica(base); base[kx::CL_LEV] = -8; base[kx::TLEV] = 0; base[kx::TON] = 1; base[kx::ROOM] = 6; base[kx::DRIVE] = 6;
    struct { int sw, main; double off; const char* name; } S[] = { { kx::G_ON, kx::G_LEV, -60, "golpe" }, { kx::TON, kx::TLEV, -60, "tick" }, { kx::P_ON, kx::PLEV, 0, "punch" },
      { kx::R_ON, kx::ROOM, 0, "room" }, { kx::CL_ON, kx::CL_LEV, -60, "cola" }, { kx::M_ON, kx::M_CLIP, 0, "clipper" } };
    kx::Synth A, B; A.prepare(48000); B.prepare(48000); A.render(base); std::vector<double> all(A.L, A.L + A.length);
    auto equal = [&](const std::vector<double>& v, const kx::Synth& s) { if ((int)v.size() != s.length) return false; for (int j = 0; j < s.length; j++) if (v[(size_t)j] != s.L[j]) return false; return true; };
    bool ok = true, changes = true;
    for (auto& s : S) {
      double a[kx::NP], b[kx::NP]; std::memcpy(a, base, sizeof a); std::memcpy(b, base, sizeof b); a[s.sw] = 0; b[s.main] = s.off;
      A.render(a); B.render(b); std::vector<double> va(A.L, A.L + A.length);
      if (!equal(va, B)) { ok = false; std::printf("    %s: apagado no es igual a su perilla en cero\n", s.name); }
      if (equal(all, A)) { changes = false; std::printf("    %s: apagarlo no cambia nada\n", s.name); }
    }
    for (int sw : { (int)kx::C_ON, (int)kx::S_ON, (int)kx::F_ON }) { double a[kx::NP]; std::memcpy(a, base, sizeof a); a[sw] = 0; A.render(a); if (equal(all, A)) { changes = false; std::printf("    %s no cambia nada\n", kx::SPECS[sw].id); } }
    check(ok, "apagar un bloque = su perilla principal en cero");
    check(changes, "cada interruptor se escucha");
  }
  {
    Rand rnd; int bad = 0, n = 0;
    for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 }) {
      kx::Synth S; S.prepare(sr);
      for (int k = 0; k < 40; k++) {
        double p[kx::NP]; randomRecipe(rnd, p); S.render(p); n++;
        double pk = 0; bool nan = false;
        for (int j = 0; j < S.length; j++) { nan = nan || !std::isfinite(S.L[j]) || !std::isfinite(S.R[j]); pk = std::fmax(pk, std::fmax(std::fabs(S.L[j]), std::fabs(S.R[j]))); }
        if (nan || S.length > S.capacity() || (S.length > 1 && std::fabs(20 * std::log10(pk) + .3) > 1e-6)) bad++;
      }
    }
    std::printf("    %d recetas, %d mal\n", n, bad);
    check(bad == 0, "recetas al azar a 44,1/48/96/192 kHz: sin NaN y con el pico en -0,3 dBFS");
  }

  std::printf("Tabla\n");
  {
    std::vector<std::string> gold; if (FILE* f = std::fopen(argv[1], "r")) { char b[64]; while (std::fscanf(f, "%63s", b) == 1) gold.push_back(b); std::fclose(f); }
    std::set<std::string> ids; bool same = (int)gold.size() == kx::numParams(), uniq = true;
    for (int i = 0; i < kx::numParams(); i++) { uniq = uniq && ids.insert(kx::param(i).id).second; same = same && gold[(size_t)i] == kx::param(i).id; }
    check(same && uniq, "los IDs son los de param_ids.txt, en el mismo orden");
    bool range = true, flt = true, text = true; std::vector<double> all((size_t)kx::numParams()); kx::defaultValues(all.data());
    std::vector<double> freeKey = all; freeKey[(size_t)kx::hostIndex(kx::KEY)] = 0;
    for (int i = 0; i < kx::numParams(); i++) {
      const auto& s = kx::param(i);
      range = range && s.def >= s.min && s.def <= s.max && kx::snapValue(i, s.def) == s.def;
      for (int k = 0; k <= 200; k++) {
        double u = k / 200.0, v = kx::snapValue(i, s.log ? s.min * std::pow(s.max / s.min, u) : s.min + (s.max - s.min) * u);
        if (kx::snapValue(i, (double)(float)v) != v) { flt = false; std::printf("    %s = %g no sobrevive el float\n", s.id.c_str(), v); }
        /* el texto muestra menos decimales que la perilla: la vuelta tiene que dar el mismo texto */
        if (s.type == kx::PType::Trigger) continue;
        for (auto* a : { &all, &freeKey }) {
          (*a)[(size_t)i] = v; std::string t = kx::formatValue(i, v, a->data()); double back = kx::parseValue(i, t, a->data());
          double tol = std::fmax(s.step * 1.01, std::fabs(v) * .006 + (s.id == "start" || s.id == "end" ? 1 : 0));
          if (std::fabs(back - v) > tol && text) { text = false; std::printf("    %s = %g -> \"%s\" -> %g\n", s.id.c_str(), v, t.c_str(), back); }
          (*a)[(size_t)i] = a == &all ? s.def : (i == kx::hostIndex(kx::KEY) ? 0 : s.def);
        }
      }
    }
    std::printf("    %d parámetros\n", kx::numParams());
    check(range, "valores de fábrica dentro del rango y en el paso de la perilla");
    check(flt, "cualquier posición de perilla sobrevive el float del host");
    check(text, "el texto del host se puede volver a leer");
  }
  std::printf(fails ? "\n%d FALLAS\n" : "\nTodo OK\n", fails);
  return fails ? 1 : 0;
}
