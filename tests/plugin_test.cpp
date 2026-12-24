/* Plugin tests. Exits with 1 if something fails.
     kx_plugintest [node wav_ref.js]     the processor, without a DAW or a window. With Node, it compares the WAV with the page's
     kx_plugintest --vst3 path.vst3      the finished plugin, loaded the way a DAW loads it
     kx_plugintest --window path.vst3    the same with its window open and audio running: it obeys commands from standard input
                                         (used by tests/vst3_test.js, which drives the page inside) */
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_events/juce_events.h>
#include "KXFiles.h"
#include "KXProcessor.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <new>
#include <string>
#include <thread>
#if JUCE_WINDOWS
 #define NOMINMAX
 #include <windows.h>
#endif

/* counts only the allocations made by the thread that is inside processBlock */
static std::atomic<bool> g_count{ false };
static std::atomic<long long> g_news{ 0 };
static thread_local bool t_audio = false;
void* operator new(std::size_t n) {
  if (g_count && t_audio) g_news++;
  if (void* p = std::malloc(n ? n : 1)) return p;
  throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

static int failures = 0, checks = 0;
static bool check(bool ok, const juce::String& what) { checks++; if (!ok) { failures++; std::printf("  FAIL  %s\n", what.toRawUTF8()); } return ok; }
/* what is calculated in the background takes longer on a busy computer: tries again for up to 3 s. Only the last try prints details */
static bool quiet = false;
template <class F> static bool eventually(F ok) { quiet = true; for (int k = 0; k < 60; k++) { if (ok()) { quiet = false; return true; } juce::Thread::sleep(50); } quiet = false; return ok(); }
static int idx(const char* id) { return kx::paramIndex(id); }
static juce::String U(const std::string& s) { return juce::String::fromUTF8(s.c_str()); }

struct Note { long long at; int vel; };
struct Transport : juce::AudioPlayHead {
  std::atomic<double> bpm{ 130 }; std::atomic<bool> on{ false };
  juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm(bpm.load()); p.setIsPlaying(on.load()); p.setPpqPosition(0.0); return p; }
};

/* one hit of the recipe loaded in the processor, in float32: what it should sound like */
struct Ref { std::vector<float> L, R; };
static Ref reference(const double* all, double sr) {
  kx::Synth s; s.prepare(sr); s.render(all + kx::FIRST);
  Ref r; for (int j = 0; j < s.length; j++) { r.L.push_back((float)s.L[j]); r.R.push_back((float)s.R[j]); }
  return r;
}
static Ref reference(const KXProcessor& p, double sr) { std::vector<double> v((size_t)kx::numParams()); p.currentValues(v.data()); return reference(v.data(), sr); }

struct Rig {
  KXProcessor p; double sr; int block; Transport tr; std::vector<float> L, R;
  Rig(double sr_ = 48000, int blk = 512) : sr(sr_), block(blk) {
    p.setPlayHead(&tr); p.setRateAndBufferSizeDetails(sr, blk); p.prepareToPlay(sr, blk);
    set("level", 0);                                           /* compared with the raw hit: without the output volume */
  }
  void set(int i, double v) { auto* q = p.param(i); q->setValueNotifyingHost(q->convertTo0to1((float)v)); }
  void set(const char* id, double v) { set(idx(id), v); }
  bool waitRender(long long before) { for (int k = 0; k < 400; k++) { if (p.renders() > before) return true; juce::Thread::sleep(5); } return false; }
  void process(int n, juce::MidiBuffer& midi) {
    const size_t at = L.size(); L.resize(at + (size_t)n); R.resize(at + (size_t)n);
    float* ch[2] = { L.data() + at, R.data() + at }; juce::AudioBuffer<float> buf(ch, 2, n);
    t_audio = true; g_count = true; p.processBlock(buf, midi); g_count = false; t_audio = false;
  }
  void run(double secs, std::vector<Note> notes, bool randomBlocks = false, int seed = 1) {
    juce::Random rnd(seed); const long long total = (long long)(secs * sr); long long done = 0;
    while (done < total) {
      const int n = (int)std::min<long long>(total - done, randomBlocks ? 1 + rnd.nextInt(block * 2) : block);
      juce::MidiBuffer midi;
      for (auto& nt : notes) if (nt.at >= done && nt.at < done + n) {
        midi.addEvent(juce::MidiMessage::noteOn(1, 36 + (int)(nt.at % 30), (juce::uint8)nt.vel), (int)(nt.at - done));
        midi.addEvent(juce::MidiMessage::noteOff(1, 36), (int)(nt.at - done));
      }
      process(n, midi); done += n;
    }
  }
};
/* from "at" on, the output is exactly the hit, with silence before and after */
static bool equalsAt(const std::vector<float>& L, const std::vector<float>& R, const Ref& r, long long at) {
  for (long long j = 0; j < (long long)L.size(); j++) {
    const long long k = j - at; const bool in = k >= 0 && k < (long long)r.L.size();
    const float eL = in ? r.L[(size_t)k] : 0.f, eR = in ? r.R[(size_t)k] : 0.f;
    if (L[(size_t)j] != eL || R[(size_t)j] != eR) { if (!quiet) std::printf("    sample %lld: %.9g/%.9g, expected %.9g/%.9g\n", j, L[(size_t)j], R[(size_t)j], eL, eR); return false; }
  }
  return true;
}
static bool equalsAt(const Rig& g, const Ref& r, long long at) { return equalsAt(g.L, g.R, r, at); }
static long long firstSound(const std::vector<float>& L, size_t from = 0) { for (size_t j = from; j < L.size(); j++) if (L[j] != 0.f) return (long long)j; return -1; }

/* ============================================================ the processor */
static void testSound() {
  { Rig g; const Ref r = reference(g.p, g.sr); bool fab = true;
    for (int i = kx::FIRST; i < kx::numParams(); i++) fab = fab && g.p.paramValue(i) == kx::param(i).def;
    check(fab && g.p.renders() >= 1 && r.L.size() > 10000, "the factory kick is ready as soon as it loads");
    g.run(2, { { 100, 127 } }); check(equalsAt(g, r, 100), "a hit is identical to the engine's, on the note's sample"); }
  for (double sr : { 44100.0, 48000.0, 96000.0 }) {
    Rig g(sr, 256); const Ref r = reference(g.p, sr); g.run(2, { { 777, 1 } }, true, (int)sr);
    check(equalsAt(g, r, 777), "random blocks, another note and minimum velocity at " + juce::String(sr / 1000, 1) + " kHz: identical"); }
  { KXProcessor fresh; check(std::fabs(fresh.paramValue(kx::LEVEL) + 9.8) < 1e-9, "the factory output volume is -9.8 dB");
    Rig g; g.set("level", -6); const Ref r = reference(g.p, g.sr); g.run(1.2, { { 100, 127 } }); double worst = 0; const double k = std::pow(10, -6 / 20.0);
    for (size_t j = 0; j < r.L.size() && j + 100 < g.L.size(); j++) worst = std::max(worst, std::fabs(g.L[j + 100] - r.L[j] * k)); check(worst < 1e-6, "at -6 dB it comes out at half"); }
  { Rig g; const Ref r = reference(g.p, g.sr); const long long t2 = 9600; const int fadeN = (int)std::ceil(KXProcessor::FADE_SECS * g.sr);
    g.run(1.5, { { 0, 127 }, { t2, 127 } }); bool ok = true;
    for (long long j = 0; j < t2; j++) ok = ok && g.L[(size_t)j] == r.L[(size_t)j];
    for (long long j = t2; j < t2 + fadeN; j++) ok = ok && std::fabs(g.L[(size_t)j] - (r.L[(size_t)j] * (1 - (double)(j - t2) / (KXProcessor::FADE_SECS * g.sr)) + r.L[(size_t)(j - t2)])) < 1e-5;
    for (long long j = t2 + fadeN + 1; j < (long long)g.L.size(); j++) { const long long k = j - t2; ok = ok && g.L[(size_t)j] == (k < (long long)r.L.size() ? r.L[(size_t)k] : 0.f); }
    check(ok, "a new hit cuts the previous one with a 5 ms fade");
    Rig m; std::vector<Note> many; for (int k = 0; k < 40; k++) many.push_back({ 1000 + k * 37, 127 }); m.run(1.5, many);
    bool finite = true; for (float x : m.L) finite = finite && std::isfinite(x) && std::fabs(x) < 4; check(finite, "40 hits less than 1 ms apart don't break it"); }
  { Rig g; const long long b = g.p.renders(); g.set("key", 8); g.set("dec", 300); g.set("room", 0); check(g.waitRender(b), "a knob change is rendered in the background");
    const Ref r = reference(g.p, g.sr); check(eventually([&] { g.L.clear(); g.R.clear(); g.run(1.2, { { 50, 127 } }); return equalsAt(g, r, 50); }) && r.L == r.R, "and you hear it on the next hits"); }
  { Rig g; const Ref r = reference(g.p, g.sr); g.set("aud", 1); g.run(1.5, {}); check(equalsAt(g, r, 0), "\"Play\" plays a hit");
    check(eventually([&] { juce::MessageManager::getInstance()->runDispatchLoopUntil(50); return g.p.paramValue(kx::AUD) == 0; }), "and goes back to Off by itself"); }
}

/* what the interface asks for after changing something must play with the change, not with the previous kick */
static void testAudition() {
  Rig g; juce::Random rnd(3); int bad = 0, silent = 0;
  for (int k = 0; k < 30; k++) {
    { KXProcessor::Hold h(g.p); for (const char* id : { "g_f", "dec", "end", "click", "cut", "drive" }) { const auto& s = kx::param(idx(id)); g.set(id, kx::snapValue(idx(id), s.min + (s.max - s.min) * (.1 + .5 * rnd.nextDouble()))); } g.set("cut", 120 + k); }
    g.p.audition();
    /* half of the times the audio thread doesn't rest between blocks, so it picks up the request the moment it is made */
    const auto t0 = juce::Time::getMillisecondCounter(); long long at = -1;
    while (at < 0 && juce::Time::getMillisecondCounter() - t0 < 2000) { juce::MidiBuffer m; g.L.clear(); g.R.clear(); g.process(64, m); at = firstSound(g.L); if (at < 0 && k % 2) juce::Thread::sleep(1); }
    if (at < 0) { silent++; continue; }
    const Ref r = reference(g.p, g.sr); juce::MidiBuffer m; g.process((int)r.L.size() + 480, m);
    /* the hit starts at a block boundary; the first samples of a kick may be zero */
    const long long lead = firstSound(r.L); if (!equalsAt(g, r, at - lead)) bad++;
  }
  check(silent == 0 && bad == 0, "changing preset plays the new one (30 out of 30): " + juce::String(bad) + " old, " + juce::String(silent) + " silent");
  g.tr.on = true; { juce::MidiBuffer m; g.process(64, m); } g.L.clear(); g.R.clear(); g.set("cut", 200); g.p.audition(); juce::Thread::sleep(60); g.run(.3, {}); check(firstSound(g.L) < 0, "while the song plays, no extra hit gets in");
  g.tr.on = false; { juce::MidiBuffer m; g.process(64, m); } g.L.clear(); g.R.clear(); g.p.audition(); juce::Thread::sleep(1000); g.run(.3, {}); check(firstSound(g.L) < 0, "an old request doesn't play when processing resumes");
}

/* when exporting, the DAW runs faster than real time: each hit must come out with the knobs of that moment */
static void testOffline() {
  Rig g; g.p.setNonRealtime(true); bool ok = true;
  for (int k = 0; k < 12; k++) { g.set("cut", 100 + k * 10); g.set("g_f", 700 + k * 50); const Ref r = reference(g.p, g.sr); g.L.clear(); g.R.clear(); g.run(.35, { { 10, 100 } }); ok = ok && equalsAt(g, r, 10); }
  check(ok, "when exporting, each hit has the knobs of that moment");
}

static std::vector<double> values(const KXProcessor& p) { std::vector<double> v((size_t)kx::numParams()); p.currentValues(v.data()); return v; }
static double randomValue(int i, juce::Random& rnd) { const auto& s = kx::param(i); const double u = rnd.nextDouble(); return kx::snapValue(i, s.log ? s.min * std::pow(s.max / s.min, u) : s.min + u * (s.max - s.min)); }
static void testState() {
  juce::Random rnd(11); Rig g; int bad = 0;
  for (int i = 1; i < kx::numParams(); i++) for (int k = 0; k < 300; k++) { const double v = randomValue(i, rnd); g.set(i, v); if (g.p.paramValue(i) != v) bad++; }
  check(bad == 0, "every position of every knob survives the trip through the host: " + juce::String(bad) + " don't");
  for (int i = 1; i < kx::numParams(); i++) g.set(i, randomValue(i, rnd));
  const juce::String ui = juce::String::fromUTF8("{\"pre\":{\"name\":\"Mi kick ñandú \\\"x\\\"\"},\"lock\":[\"g_f\"]}"), name = juce::String::fromUTF8("Mi kick ñandú");
  g.p.setUi(ui, name); g.p.editorSize = { 1400, 780 }; juce::MemoryBlock mb; g.p.getStateInformation(mb);
  Rig h; const int v0 = h.p.stateVersion(); h.p.setStateInformation(mb.getData(), (int)mb.getSize());
  check(values(h.p) == values(g.p) && h.p.ui() == ui && h.p.presetName() == name && h.p.editorSize == juce::Point<int>(1400, 780) && h.p.stateVersion() == v0 + 1, "the project saves the knobs, the preset, the padlocks and the size");
  const auto before = values(h.p); h.p.setStateInformation("broken", 6); h.p.setStateInformation(nullptr, 0); check(values(h.p) == before, "a broken state changes nothing");
  /* a project from an older version: one knob is missing, and "Play" was left On */
  std::unique_ptr<juce::XmlElement> xml(juce::AudioProcessor::getXmlFromBinary(mb.getData(), (int)mb.getSize()));
  for (auto* e = xml->getFirstChildElement(); e; ) { auto* next = e->getNextElement(); if (e->getStringAttribute("id") == "m_on") xml->removeChildElement(e, true); else if (e->getStringAttribute("id") == "aud") e->setAttribute("value", 1.0); e = next; }
  juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary(*xml, old); Rig o; o.set("m_on", 0); o.p.setStateInformation(old.getData(), (int)old.getSize());
  check(o.p.paramValue(idx("m_on")) == kx::SPECS[kx::M_ON].def && o.p.paramValue(kx::AUD) == 0, "what an old project doesn't bring goes to neutral, and \"Play\" to Off");
  { KXProcessor q; auto* p = q.param(idx("end")); q.param(idx("key"))->setValueNotifyingHost(q.param(idx("key"))->convertTo0to1(8.f)); const auto t = p->getText(p->getValue(), 64);
    check(t.startsWith("49.0 Hz") && t.endsWith("G1"), "the host reads the note you hear: " + t); check(q.param(idx("dec"))->getValueForText("300 ms") == q.param(idx("dec"))->convertTo0to1(300.f), "and understands what you type"); }
  Rig b; b.tr.bpm = 132.5; b.run(.02, {}); check(b.p.hostBpm() == 132.5, "it follows the song's tempo");
}

static void testFiles(const juce::String& node, const juce::File& script) {
  auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("kx_plugintest", ""); dir.createDirectory();
  { Rig g; auto wavs = dir.getChildFile("wav"); auto f = g.p.exportWav(wavs);
    check(f.existsAsFile() && f.getFileName().startsWith("Diee Kick (Fm) ") && f.getFileName().length() == juce::String("Diee Kick (Fm) 12345678.wav").length(), "the WAV is named after the preset and the key: " + f.getFileName());
    check(g.p.exportWav(wavs) == f && wavs.getNumberOfChildFiles(juce::File::findFiles) == 1, "the same kick gives the same file");
    juce::MemoryBlock good; f.loadFileAsData(good); f.replaceWithText("another kick"); auto f2 = g.p.exportWav(wavs); juce::MemoryBlock b2; f2.loadFileAsData(b2);
    check(f2 != f && b2 == good && f.loadFileAsString() == "another kick", "if another sound already has that name, it neither overwrites it nor returns the old one");
    g.set("mon", 1); g.set("key", 0); check(g.p.exportWav(wavs).getFileName().startsWith("Diee Kick Knock "), "a single layer is exported alone, with its name");
    if (node.isNotEmpty()) for (double sr : { 44100.0, 48000.0 }) {
      Rig q(sr); auto w = q.p.exportWav(wavs), page = dir.getChildFile("web.wav"); juce::ChildProcess cp;
      const bool ran = cp.start(juce::StringArray{ node, script.getFullPathName(), page.getFullPathName(), juce::String((int)sr) }) && cp.waitForProcessToFinish(30000) && cp.getExitCode() == 0;
      juce::MemoryBlock a, b; w.loadFileAsData(a); page.loadFileAsData(b); int diff = 0, worst = 0; bool same = ran && a.getSize() == b.getSize() && a.getSize() > 1000 && std::memcmp(a.getData(), b.getData(), 44) == 0;
      if (same) { auto* x = (const unsigned char*)a.getData(); auto* y = (const unsigned char*)b.getData(); auto s24 = [](const unsigned char* k) { int v = k[0] | (k[1] << 8) | (k[2] << 16); return v >= 1 << 23 ? v - (1 << 24) : v; };
        for (size_t k = 44; k + 2 < a.getSize(); k += 3) { const int d = std::abs(s24(x + k) - s24(y + k)); diff += d > 0; worst = std::max(worst, d); } }
      check(same && worst <= 1, "the WAV is the page's at " + juce::String(sr / 1000, 1) + " kHz: " + juce::String(diff) + " different samples, at most " + juce::String(worst) + " in 24 bits"); } }
  { using namespace kxfiles; auto d = dir.getChildFile("Presets"); auto text = [](const char* n) { return "{\"kickexplorer\":1,\"name\":" + juce::JSON::toString(juce::String::fromUTF8(n)) + ",\"params\":{\"end\":50}}"; };
    auto a = savePreset(d, "a/b", text("a/b"), false), b = savePreset(d, "a:b", text("a:b"), false), a2 = savePreset(d, "a/b", text("a/b") + " ", false);
    check(a.getFileName() == "ab.json" && b.getFileName() == "ab 2.json" && a2 == a, "two presets that would give the same file don't overwrite each other, and saving again replaces");
    auto n = savePreset(d, juce::String::fromUTF8("Ñandú (F#m)"), text("Ñandú (F#m)"), false), c = savePreset(d, "con", text("con"), false), e = savePreset(d, " .. ", text(" .. "), false);
    check(n.getFileName() == juce::String::fromUTF8("Ñandú (F#m).json") && c.getFileName() == "con_.json" && e.getFileName() == "Kick.json", "names with an ñ, with a # and the ones Windows rejects");
    auto l = listPresets(d); check(l.size() == 5 && juce::JSON::parse(l[0]["text"].toString())["name"].toString().isNotEmpty(), "the list has all five");
    dir.getChildFile("outside.json").replaceWithText("x"); check(!deletePreset(d, "..\\outside.json", false) && !deletePreset(d, "", false) && deletePreset(d, "ab 2.json", false) && listPresets(d).size() == 4 && dir.getChildFile("outside.json").existsAsFile(), "deleting only deletes presets in the folder"); }
  dir.deleteRecursively();
}

/* ============================================================ the finished .vst3, in a host */
static double fromHost(int i, double u) { const auto& s = kx::param(i); return kx::snapValue(i, s.log ? s.min * std::pow(s.max / s.min, u) : s.min + u * (s.max - s.min)); }
static double toHost(int i, double v) { const auto& s = kx::param(i); return s.log ? std::log(v / s.min) / std::log(s.max / s.min) : (v - s.min) / (s.max - s.min); }
struct Host {
  juce::AudioPluginFormatManager fm; juce::OwnedArray<juce::PluginDescription> found; std::unique_ptr<juce::AudioPluginInstance> inst; juce::String err; Transport tr;
  Host(const juce::String& path, double sr, int block) {
    juce::addDefaultFormatsToManager(fm);
    for (auto* f : fm.getFormats()) if (f->fileMightContainThisPluginType(path)) f->findAllTypesForFile(found, path);
    if (!found.isEmpty()) inst = fm.createPluginInstance(*found[0], sr, block, err);
    if (inst) { inst->setPlayHead(&tr); inst->enableAllBuses(); inst->prepareToPlay(sr, block); }
  }
  ~Host() { if (inst) inst->releaseResources(); }
  void set(const char* id, double v) { inst->getParameters()[idx(id)]->setValue((float)toHost(idx(id), v)); }
  double get(int i) const { return fromHost(i, inst->getParameters()[i]->getValue()); }
};
static void testVst3(const juce::String& path) {
  const double sr = 48000; const int block = 480; Host h(path, sr, block);
  if (!check(h.found.size() == 1 && h.inst != nullptr, "the host loads the VST3: " + h.err)) return;
  const auto& d = *h.found[0];
  check(d.name == "Kick Explorer" && d.manufacturerName == "Diee" && d.isInstrument && d.category.contains("Instrument") && d.category.contains("Drum"), "it introduces itself as an instrument: " + d.name + " / " + d.manufacturerName + " / " + d.category + " / " + d.version);
  const auto& ps = h.inst->getParameters(); bool names = ps.size() >= kx::numParams(), fab = names;
  for (int i = 0; names && i < kx::numParams(); i++) { if (ps[i]->getName(128) != U(kx::param(i).name)) { names = false; std::printf("    %d: %s\n", i, ps[i]->getName(128).toRawUTF8()); } }
  for (int i = 0; names && i < kx::numParams(); i++) fab = fab && h.get(i) == kx::param(i).def;
  check(names, "the host sees the knobs in the order of the table (" + juce::String(ps.size()) + ")"); if (!names) return; check(fab, "and set to the factory kick");
  check(h.inst->getTotalNumInputChannels() == 0 && h.inst->getTotalNumOutputChannels() == 2 && h.inst->acceptsMidi() && h.inst->getLatencySamples() == 0, "no inputs, stereo output, no latency");
  std::vector<float> L, R;
  auto run = [&](Host& k, int blocks, int noteBlock, int offset) { L.clear(); R.clear(); for (int b = 0; b < blocks; b++) { juce::AudioBuffer<float> buf(2, block); buf.clear(); juce::MidiBuffer m; if (b == noteBlock) m.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8)100), offset);
    k.inst->processBlock(buf, m); for (int j = 0; j < block; j++) { L.push_back(buf.getSample(0, j)); R.push_back(buf.getSample(1, j)); } } };
  auto sounds = [&](Host& k, const std::vector<double>& all, int offset) { const Ref r = reference(all.data(), sr); return eventually([&] { run(k, 110, 3, offset); return equalsAt(L, R, r, 3 * block + offset); }); };
  h.set("level", 0); std::vector<double> v; for (int i = 0; i < kx::numParams(); i++) v.push_back(h.get(i));
  check(sounds(h, v, 77), "a note sounds identical to the engine, on its sample");
  h.set("key", 8); h.set("dec", 300); h.set("g_f", 1500); v[(size_t)idx("key")] = 8; v[(size_t)idx("dec")] = 300; v[(size_t)idx("g_f")] = kx::snapValue(idx("g_f"), 1500);
  check(sounds(h, v, 5), "moving knobs from the host changes the kick");
  juce::MemoryBlock mb; h.inst->getStateInformation(mb); Host k(path, sr, block); k.inst->setStateInformation(mb.getData(), (int)mb.getSize());
  check(sounds(k, v, 5), "another instance with that project sounds the same");
}

/* the real window, with audio running as in a DAW. One command per line; it answers one line of JSON per command */
struct Window : juce::Component { Window() { setOpaque(true); } void paint(juce::Graphics& g) override { g.fillAll(juce::Colours::black); } };
#if JUCE_WINDOWS
/* a photo of the whole window (the page and the strip). The strip only repaints if the window was opened on screen: see "place" */
static bool photo(juce::Component& c, const juce::File& file) {
  const HWND h = (HWND)c.getWindowHandle(); RECT r; GetClientRect(h, &r); const int w = r.right, k = r.bottom; if (w <= 0 || k <= 0) return false;
  const HDC dc = GetDC(h), mem = CreateCompatibleDC(dc); const HBITMAP bmp = CreateCompatibleBitmap(dc, w, k); const HGDIOBJ old = SelectObject(mem, bmp);
  PrintWindow(h, mem, PW_CLIENTONLY | 2); SelectObject(mem, old);
  BITMAPINFO bi{}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), w, -k, 1, 32, BI_RGB, 0, 0, 0, 0, 0 }; std::vector<juce::uint32> px((size_t)(w * k)); GetDIBits(mem, bmp, 0, (UINT)k, px.data(), &bi, DIB_RGB_COLORS);
  DeleteObject(bmp); DeleteDC(mem); ReleaseDC(h, dc);
  juce::Image img(juce::Image::RGB, w, k, false); { juce::Image::BitmapData d(img, juce::Image::BitmapData::writeOnly); for (int y = 0; y < k; y++) for (int x = 0; x < w; x++) d.setPixelColour(x, y, juce::Colour(px[(size_t)(y * w + x)] | 0xff000000u)); }
  file.deleteFile(); juce::FileOutputStream o(file); return o.openedOk() && juce::PNGImageFormat().writeImageToStream(img, o);
}
/* a click on the strip, which is native: x, y in window units */
static void press(juce::Component& c, int x, int y) {
  HWND h = (HWND)c.getWindowHandle(); const double z = c.getPeer()->getPlatformScaleFactor(); POINT p{ (LONG)(x * z), (LONG)(y * z) };
  for (;;) { const HWND k = ChildWindowFromPointEx(h, p, CWP_SKIPINVISIBLE); if (!k || k == h) break; MapWindowPoints(h, k, &p, 1); h = k; }
  const LPARAM at = MAKELPARAM(p.x, p.y); PostMessageW(h, WM_MOUSEMOVE, 0, at); PostMessageW(h, WM_LBUTTONDOWN, MK_LBUTTON, at); PostMessageW(h, WM_LBUTTONUP, 0, at);
}
#endif
static int serve(const juce::String& path) {
  const double sr = 48000; const int block = 480; Host h(path, sr, block); if (!h.inst) { std::printf("{\"error\":\"it didn't load\"}\n"); return 1; }
  std::atomic<bool> stop{ false }; std::atomic<int> notes{ 0 }; std::atomic<float> peak{ 0 };
  std::thread audio([&] { auto next = std::chrono::steady_clock::now(); while (!stop) { juce::AudioBuffer<float> b(2, block); b.clear(); juce::MidiBuffer m; if (notes.exchange(0)) m.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8)100), 0);
    { const juce::ScopedLock lk(h.inst->getCallbackLock()); h.inst->processBlock(b, m); } peak = std::max(peak.load(), b.getMagnitude(0, block)); next += std::chrono::milliseconds(10); std::this_thread::sleep_until(next); } });
  std::unique_ptr<Window> win; std::unique_ptr<juce::AudioProcessorEditor> ed; juce::Point<int> place{ -4000, 100 };
  auto open = [&] { ed.reset(h.inst->createEditorAndMakeActive()); win = std::make_unique<Window>(); win->setSize(ed->getWidth(), ed->getHeight()); win->addAndMakeVisible(*ed); win->setTopLeftPosition(place); win->addToDesktop(juce::ComponentPeer::windowIsTemporary); win->setVisible(true); win->toBack(); };
  auto close = [&] { if (ed) { h.inst->editorBeingDeleted(ed.get()); ed.reset(); } win.reset(); };
  open();
  std::thread input([&] {
    std::string line;
    while (std::getline(std::cin, line)) {
      juce::StringArray a; a.addTokens(U(line).trim(), " ", ""); const auto c = a[0]; juce::String out = "{\"ok\":true}"; if (c == "quit") break;
      juce::WaitableEvent done;
      juce::MessageManager::callAsync([&] {
        if (c == "values") { out = "{"; for (int i = 0; i < kx::numParams(); i++) out << (i ? "," : "") << "\"" << U(kx::param(i).id) << "\":" << juce::String(h.get(i), 6); out << "}"; }
        else if (c == "set") h.set(a[1].toRawUTF8(), a[2].getDoubleValue());
        else if (c == "note") notes = 1;
        else if (c == "transport") { h.tr.on = a[1] == "1"; h.tr.bpm = a[2].getDoubleValue(); }
        else if (c == "peak") out = "{\"peak\":" + juce::String(peak.exchange(0), 6) + "}";
        else if (c == "save") { juce::MemoryBlock mb; h.inst->getStateInformation(mb); out = "{\"ok\":" + juce::String(juce::File(a.joinIntoString(" ", 1)).replaceWithData(mb.getData(), mb.getSize()) ? "true" : "false") + "}"; }
        else if (c == "load") { juce::MemoryBlock mb; juce::File(a.joinIntoString(" ", 1)).loadFileAsData(mb); h.inst->setStateInformation(mb.getData(), (int)mb.getSize()); }
        else if (c == "close") close();
        else if (c == "open") open();
        else if (c == "place") place = { a[1].getIntValue(), a[2].getIntValue() };                   /* where it will open next time */
        else if (c == "size") { if (a.size() > 2) { ed->setSize(a[1].getIntValue(), a[2].getIntValue()); win->setSize(ed->getWidth(), ed->getHeight()); } out = "{\"w\":" + juce::String(ed->getWidth()) + ",\"h\":" + juce::String(ed->getHeight()) + "}"; }
       #if JUCE_WINDOWS
        else if (c == "photo") out = juce::String("{\"ok\":") + (photo(*win, juce::File(a.joinIntoString(" ", 1))) ? "true" : "false") + "}";
        else if (c == "click") press(*win, a[1].getIntValue(), a[2].getIntValue());
       #endif
        else out = "{\"error\":\"" + c + "\"}";
        done.signal();
      });
      done.wait(20000); std::printf("%s\n", out.toRawUTF8()); std::fflush(stdout);
    }
    juce::MessageManager::callAsync([] { juce::MessageManager::getInstance()->stopDispatchLoop(); });
  });
  juce::MessageManager::getInstance()->runDispatchLoop();
  close(); stop = true; audio.join(); input.join(); return 0;
}

int main(int argc, char** argv) {
  juce::ScopedJuceInitialiser_GUI init; const juce::StringArray a(argv + 1, argc - 1);
  if (a[0] == "--window") return serve(a[1]);
  if (a[0] == "--vst3") testVst3(a[1]);
  else { testSound(); testAudition(); testOffline(); testState(); testFiles(a[0], juce::File::getCurrentWorkingDirectory().getChildFile(a[1])); check(g_news == 0, "processBlock allocated no memory (" + juce::String(g_news.load()) + " times)"); }
  std::printf("%d checks, %d failures\n", checks, failures); return failures ? 1 : 0;
}
