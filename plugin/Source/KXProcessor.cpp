/* Kick Explorer. Copyright (C) 2026 Diee_1. SPDX-License-Identifier: AGPL-3.0-only */
#include "KXProcessor.h"
#include "KXFiles.h"
#include <cmath>
#include <cstring>

static juce::String U(const std::string& s) { return juce::String::fromUTF8(s.c_str()); }

KXProcessor::KXProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      Thread("Kick Explorer render"), N(kx::numParams()), apvts(*this, nullptr, "KickExplorer", createLayout()) {
  for (int i = 0; i < N; i++) {
    raw.push_back(apvts.getRawParameterValue(U(kx::param(i).id)));
    params.push_back(apvts.getParameter(U(kx::param(i).id)));
  }
  preset_ = U(kx::FACTORY_NAME);
  startTimerHz(30);
}

KXProcessor::~KXProcessor() { stopTimer(); stopThread(2000); }

/* ---------- the parameters the host sees ----------
   A flat list, in the order of the table: some hosts remember automation by parameter number, and with groups a new knob would
   shift all the ones after it. The group is already in the name ("Knock · Pitch"). */
juce::AudioProcessorValueTreeState::ParameterLayout KXProcessor::createLayout() {
  using kx::PType;
  juce::AudioProcessorValueTreeState::ParameterLayout layout;
  for (int i = 0; i < N; i++) {
    const kx::Param& s = kx::param(i);
    juce::ParameterID pid(U(s.id), 1);
    /* the texts depend on other knobs (with a key, the note you read is the one you hear) */
    auto values = [this](std::vector<double>& all) {
      all.resize((size_t)kx::numParams());
      if ((int)raw.size() == N) currentValues(all.data()); else kx::defaultValues(all.data());
    };
    auto text = [i, values](double v) { std::vector<double> all; values(all); return U(kx::formatValue(i, kx::snapValue(i, v), all.data())); };
    auto parse = [i, values](const juce::String& t) { std::vector<double> all; values(all); return kx::parseValue(i, t.toStdString(), all.data()); };
    std::unique_ptr<juce::RangedAudioParameter> p;
    switch (s.type) {
      case PType::Float: {
        /* JUCE rounds to the step on its own: it only gets one if the factory value falls right on it (snapValue does the stepping) */
        const bool onStep = std::fabs(std::round((s.def - s.min) / s.step) * s.step + s.min - s.def) < 1e-9;
        juce::NormalisableRange<float> range((float)s.min, (float)s.max, onStep ? (float)s.step : 0.0f);
        if (s.log) {
          const double mn = s.min, mx = s.max;
          range = juce::NormalisableRange<float>((float)mn, (float)mx,
            [mn, mx](float, float, float u) { return (float)(mn * std::pow(mx / mn, (double)u)); },
            [mn, mx](float, float, float v) { return (float)(std::log((double)v / mn) / std::log(mx / mn)); },
            [mn, mx](float, float, float v) { return (float)std::min(mx, std::max(mn, (double)v)); });
        }
        p = std::make_unique<juce::AudioParameterFloat>(pid, U(s.name), range, (float)s.def,
              juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction([text](float v, int) { return text(v); })
                .withValueFromStringFunction([parse](const juce::String& t) { return (float)parse(t); }));
        break;
      }
      case PType::Int:
        p = std::make_unique<juce::AudioParameterInt>(pid, U(s.name), (int)s.min, (int)s.max, (int)s.def,
              juce::AudioParameterIntAttributes()
                .withStringFromValueFunction([text](int v, int) { return text(v); })
                .withValueFromStringFunction([parse](const juce::String& t) { return (int)parse(t); }));
        break;
      case PType::Bool:
      case PType::Trigger:
        p = std::make_unique<juce::AudioParameterBool>(pid, U(s.name), s.def > .5,
              juce::AudioParameterBoolAttributes()
                .withStringFromValueFunction([](bool v, int) { return juce::String(v ? "On" : "Off"); })
                .withValueFromStringFunction([parse](const juce::String& t) { return parse(t) > .5; }));
        break;
      case PType::Choice: {
        juce::StringArray opts;
        for (auto& c : s.choices) opts.add(U(c));
        p = std::make_unique<juce::AudioParameterChoice>(pid, U(s.name), opts, (int)s.def,
              juce::AudioParameterChoiceAttributes()
                .withStringFromValueFunction([text](int v, int) { return text(v); })
                .withValueFromStringFunction([parse](const juce::String& t) { return (int)parse(t); }));
        break;
      }
    }
    layout.add(std::move(p));
  }
  return layout;
}

void KXProcessor::currentValues(double* out) const { for (int i = 0; i < N; i++) out[i] = paramValue(i); }

/* "Play" is a button: it fires when it goes On and returns to Off by itself */
void KXProcessor::timerCallback() {
  if (!audOff.exchange(false)) return;
  auto* p = params[(size_t)kx::AUD];
  p->beginChangeGesture(); p->setValueNotifyingHost(0.0f); p->endChangeGesture();
}

/* ---------- rendering the kick, off the audio thread ---------- */
bool KXProcessor::renderIfChanged() {
  std::lock_guard<std::mutex> lk(renderMx);
  double p[kx::NP];
  for (int i = 0; i < kx::NP; i++) p[i] = paramValue(kx::FIRST + i);
  if (lastValid && std::equal(p, p + kx::NP, last)) return false;
  const int r = ready.load(); int s = -1;
  for (int k = 0; k < SLOTS && s < 0; k++) if (k != r && slots[k].users.load() == 0) s = k;
  if (s < 0) return false;
  synth.render(p);
  Slot& sl = slots[s];
  for (int j = 0; j < synth.length; j++) { sl.L[(size_t)j] = (float)synth.L[j]; sl.R[(size_t)j] = (float)synth.R[j]; }
  sl.length = synth.length; sl.stereo = synth.stereo;
  ready.store(s); published++;
  std::copy(p, p + kx::NP, last); lastValid = true;
  return true;
}

void KXProcessor::run() {
  while (!threadShouldExit()) {
    if (hold_.load() == 0) {
      const bool want = wantPlay.exchange(false);              /* before reading the knobs: whatever changed before the request is included */
      renderIfChanged();
      if (want) playAt.store(juce::Time::getMillisecondCounter() | 1u);
    }
    wait(5);
  }
}

void KXProcessor::audition() { if (playing_.load()) return; wantPlay.store(true); notify(); }

void KXProcessor::prepareToPlay(double sampleRate, int) {
  stopThread(2000);
  for (auto& v : voices) v = Voice();
  ready.store(-1);
  if (sampleRate != sr || synth.capacity() == 0) {
    sr = sampleRate;
    synth.prepare(sr);
    for (auto& s : slots) { s.L.assign((size_t)synth.capacity(), 0.f); s.R.assign((size_t)synth.capacity(), 0.f); }
  }
  for (auto& s : slots) { s.users.store(0); s.length = 0; }
  fadeStep = (float)(1 / (FADE_SECS * sr));
  levelPrimed = false; playAt.store(0); playMs_.store(-1.f);
  prevAud = (float)paramValue(kx::AUD);
  lastValid = false;
  renderIfChanged();
  startThread();
}

bool KXProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
  return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() && layouts.getMainInputChannelSet().isDisabled();
}

/* ---------- the audio thread ----------
   A buffer is never overwritten while it plays: each voice counts itself in "users". The audio thread adds itself before checking
   that the buffer is still the published one, and the render thread publishes before looking at who is using it. */
int KXProcessor::acquire() {
  for (;;) {
    int r = ready.load();
    if (r < 0) return -1;
    slots[r].users.fetch_add(1);
    if (ready.load() == r) return r;
    slots[r].users.fetch_sub(1);
  }
}
void KXProcessor::release(int s) { if (s >= 0) slots[s].users.fetch_sub(1); }

void KXProcessor::noteOn() {
  int s = acquire();
  if (s < 0) return;
  Voice* freeV = nullptr; Voice* weakest = nullptr;
  for (auto& v : voices) {
    if (v.slot >= 0 && !v.fading) v.fading = true;
    if (v.slot < 0) { if (!freeV) freeV = &v; }
    else if (!weakest || v.gain < weakest->gain) weakest = &v;
  }
  if (!freeV) { release(weakest->slot); weakest->slot = -1; freeV = weakest; }
  freeV->slot = s; freeV->pos = 0; freeV->gain = 1; freeV->fading = false;
  hits_.fetch_add(1, std::memory_order_relaxed);
}

void KXProcessor::play(float* L, float* R, int from, int to) {
  for (auto& v : voices) {
    if (v.slot < 0) continue;
    const Slot& sl = slots[v.slot];
    const float* sL = sl.L.data(); const float* sR = sl.stereo ? sl.R.data() : sl.L.data();
    for (int j = from; j < to; j++) {
      if (v.pos >= sl.length || (v.fading && v.gain <= 0)) { release(v.slot); v.slot = -1; break; }
      if (v.fading) { L[j] += sL[v.pos] * v.gain; R[j] += sR[v.pos] * v.gain; v.gain -= fadeStep; }
      else { L[j] += sL[v.pos]; R[j] += sR[v.pos]; }
      v.pos++;
    }
  }
}

void KXProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
  juce::ScopedNoDenormals noDenormals;
  const int n = buffer.getNumSamples();
  buffer.clear();
  if (n <= 0 || buffer.getNumChannels() < 2) { midi.clear(); return; }
  if (auto* ph = getPlayHead())
    if (auto pos = ph->getPosition()) {
      if (auto b = pos->getBpm()) bpm_.store(*b, std::memory_order_relaxed);
      playing_.store(pos->getIsPlaying(), std::memory_order_relaxed);
    }
  if (isNonRealtime()) renderIfChanged();
  float* L = buffer.getWritePointer(0); float* R = buffer.getWritePointer(1);
  int pos = 0;
  const float aud = (float)paramValue(kx::AUD);
  if (aud > .5f && prevAud <= .5f) { noteOn(); audOff.store(true); }
  prevAud = aud;
  /* what the interface asked for. If the host wasn't processing, an old request doesn't suddenly play when it comes back.
     The + 1: the time of the request can be one millisecond ahead (the "| 1u" in run()) */
  if (auto at = playAt.exchange(0)) if (juce::Time::getMillisecondCounter() + 1u - at < 500) noteOn();
  for (const auto meta : midi) {
    if (!meta.getMessage().isNoteOn()) continue;
    const int t = juce::jlimit(0, n, meta.samplePosition);
    play(L, R, pos, t); pos = t;
    noteOn();
  }
  play(L, R, pos, n);
  const float lv = (float)std::pow(10.0, paramValue(kx::LEVEL) / 20.0);
  if (!levelPrimed) { prevLevel = lv; levelPrimed = true; }
  if (lv != 1.f || prevLevel != 1.f) buffer.applyGainRamp(0, n, prevLevel, lv);
  prevLevel = lv;
  /* for the interface: where the hit that isn't fading out is, and the output peak */
  float ms = -1.f;
  for (const auto& v : voices) if (v.slot >= 0 && !v.fading) ms = (float)(v.pos / sr * 1000);
  playMs_.store(ms, std::memory_order_relaxed);
  const float pk = juce::jmax(buffer.getMagnitude(0, 0, n), buffer.getMagnitude(1, 0, n));
  if (pk > peak_.load(std::memory_order_relaxed)) peak_.store(pk, std::memory_order_relaxed);
  midi.clear();
}

void KXProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
  for (auto& v : voices) { release(v.slot); v.slot = -1; }
  playMs_.store(-1.f, std::memory_order_relaxed);
  buffer.clear(); midi.clear();
}

#if KX_NO_UI
juce::AudioProcessorEditor* KXProcessor::createEditor() { return new juce::GenericAudioProcessorEditor(*this); }
#else
#include "KXEditor.h"
juce::AudioProcessorEditor* KXProcessor::createEditor() { return new KXEditor(*this); }
#endif

/* ---------- export ---------- */
juce::File KXProcessor::exportWav(const juce::File& dir) const {
  std::vector<double> all((size_t)N); currentValues(all.data());
  const double* v = all.data() + kx::FIRST;
  const double rate = getSampleRate() > 0 ? getSampleRate() : 48000;
  kx::Synth s; s.prepare(rate); s.render(v);

  const int ch = s.stereo ? 2 : 1, n = s.length; const auto bytes = (juce::uint32)(n * 3 * ch);
  juce::MemoryOutputStream o((size_t)bytes + 44);
  auto u32 = [&](juce::uint32 x) { o.writeInt((int)x); }; auto u16 = [&](int x) { o.writeShort((short)x); };
  o.write("RIFF", 4); u32(36 + bytes); o.write("WAVE", 4); o.write("fmt ", 4); u32(16); u16(1); u16(ch);
  u32((juce::uint32)rate); u32((juce::uint32)(rate * 3 * ch)); u16(3 * ch); u16(24); o.write("data", 4); u32(bytes);
  for (int j = 0; j < n; j++)
    for (int c = 0; c < ch; c++) {
      const double x = juce::jlimit(-1.0, 1.0, (c ? s.R : s.L)[j]);
      int q = (int)lab::jsRound(x * 8388607); if (q < 0) q += 16777216;
      o.writeByte((char)(q & 255)); o.writeByte((char)((q >> 8) & 255)); o.writeByte((char)((q >> 16) & 255));
    }

  /* "Diee Kick (F#m) 3fa9c21b.wav". The code comes from the sound (FNV-1a): the same kick always gives the same file. And if two
     different kicks ever gave the same name, the second one gets another: an old file is never returned or overwritten, because
     DAW projects point to these files */
  static const char* const PART[] = { "", " Knock", " Body", " Tail" };
  juce::uint64 h = 14695981039346656037ull;
  for (size_t k = 0; k < o.getDataSize(); k++) h = (h ^ ((const juce::uint8*)o.getData())[k]) * 1099511628211ull;
  juce::String name = kxfiles::safeName(presetName(), "Kick") + PART[juce::jlimit(0, 3, (int)v[kx::MON])];
  if (v[kx::KEY] > 0) name << " (" << U(kx::param(kx::hostIndex(kx::KEY)).choices[(size_t)v[kx::KEY]]) << (v[kx::KMODE] > 0 ? "" : "m") << ")";
  name << " " << juce::String::toHexString((juce::int64)h).paddedLeft('0', 16).getLastCharacters(8);
  dir.createDirectory();
  for (int k = 1; k < 1000; k++) {
    auto f = dir.getChildFile(name + (k > 1 ? "-" + juce::String(k) : juce::String()) + ".wav");
    if (f.existsAsFile()) {
      juce::MemoryBlock old;
      if (f.loadFileAsData(old) && old.getSize() == o.getDataSize() && std::memcmp(old.getData(), o.getData(), old.getSize()) == 0) return f;
      continue;
    }
    return f.replaceWithData(o.getData(), o.getDataSize()) ? f : juce::File();
  }
  return {};
}

/* ---------- what is saved with the project ---------- */
void KXProcessor::setUi(const juce::String& text, const juce::String& preset) { const juce::ScopedLock lk(uiMx); ui_ = text; preset_ = preset; }

void KXProcessor::getStateInformation(juce::MemoryBlock& destData) {
  auto state = apvts.copyState();
  state.setProperty("kickexplorer", 1, nullptr);
  state.setProperty("preset", presetName(), nullptr);
  state.setProperty("ui", ui(), nullptr);
  state.setProperty("width", editorSize.x, nullptr); state.setProperty("height", editorSize.y, nullptr);
  if (auto xml = state.createXml()) copyXmlToBinary(*xml, destData);
}

void KXProcessor::setStateInformation(const void* data, int sizeInBytes) {
  auto xml = getXmlFromBinary(data, sizeInBytes);
  if (!xml || !xml->hasTagName(apvts.state.getType())) return;
  auto state = juce::ValueTree::fromXml(*xml);
  for (int i = 0; i < N; i++) {
    /* a knob missing from the project (saved with an older version) goes to neutral, so it sounds the way it did. And "Play"
       always starts Off */
    auto p = state.getChildWithProperty("id", U(kx::param(i).id));
    if (p.isValid() && i != kx::AUD) continue;
    if (!p.isValid()) { p = juce::ValueTree("PARAM"); p.setProperty("id", U(kx::param(i).id), nullptr); state.appendChild(p, nullptr); }
    p.setProperty("value", i >= kx::FIRST ? kx::SPECS[i - kx::FIRST].def : kx::param(i).def, nullptr);
  }
  setUi(state["ui"].toString(), state["preset"].toString());
  if ((int)state["width"] > 0 && (int)state["height"] > 0) editorSize = { (int)state["width"], (int)state["height"] };
  { Hold h(*this); apvts.replaceState(state); }
  stateVersion_++;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KXProcessor(); }
