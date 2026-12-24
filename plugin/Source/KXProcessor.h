/* Kick Explorer. Copyright (C) 2026 Diee_1. SPDX-License-Identifier: AGPL-3.0-only */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "KXParams.h"
#include <atomic>
#include <mutex>
#include <vector>

/* Kick Explorer as an instrument (VST3 and Standalone).
   - The kick is rendered before it is needed: a thread checks the knobs every 5 ms and, if they changed, renders the whole kick
     into one of SLOTS preallocated buffers and publishes it. The audio thread only plays it back, with no locks and no
     allocations. When the DAW exports faster than real time, it is rendered on the spot: the file comes out the way you hear it.
   - Any MIDI note triggers it; neither the note nor the velocity change anything (the key sets the tuning). A new hit cuts the
     previous one with a 5 ms fade.
   - The project saves the knobs and, in "ui", what belongs to the interface (the preset, the padlocks and the other version of
     the A/B): a text that only the page writes and reads. */
class KXProcessor : public juce::AudioProcessor, private juce::Timer, private juce::Thread {
public:
  KXProcessor();
  ~KXProcessor() override;

  void prepareToPlay(double sampleRate, int maxBlock) override;
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
  using AudioProcessor::processBlock;
  using AudioProcessor::processBlockBypassed;

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "Kick Explorer"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  bool isMidiEffect() const override { return false; }
  double getTailLengthSeconds() const override { return kx::maxSeconds(); }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock& destData) override;
  void setStateInformation(const void* data, int sizeInBytes) override;

  /* ---- knobs (kx::param indexes) ---- */
  juce::RangedAudioParameter* param(int i) const { return params[(size_t)i]; }
  double paramValue(int i) const { return kx::snapValue(i, raw[(size_t)i]->load(std::memory_order_relaxed)); }
  void currentValues(double* out) const;                       /* the whole table: numParams() values */
  /* while one exists, nothing is rendered: to change many knobs at once (a preset) without half-way kicks */
  struct Hold { KXProcessor& p; explicit Hold(KXProcessor& q) : p(q) { p.hold_++; } ~Hold() { p.hold_--; } };

  /* ---- for the interface ---- */
  void audition();                                             /* play what has just changed (not while the song is playing: you hear it on the next hit) */
  long long renders() const { return published.load(); }
  float playMs() const { return playMs_.load(std::memory_order_relaxed); }   /* where the hit is, in ms (-1: not playing) */
  int hits() const { return hits_.load(std::memory_order_relaxed); }
  float takePeak() { return peak_.exchange(0.f, std::memory_order_relaxed); }   /* the output peak since the last read */
  double hostBpm() const { return bpm_.load(std::memory_order_relaxed); }       /* 0: the host doesn't say */
  void setUi(const juce::String& text, const juce::String& preset);
  juce::String ui() const { const juce::ScopedLock lk(uiMx); return ui_; }
  juce::String presetName() const { const juce::ScopedLock lk(uiMx); return preset_; }
  int stateVersion() const { return stateVersion_.load(); }    /* goes up when the host loads a state: the interface reloads */
  juce::Point<int> editorSize{ 1150, 640 };

  /* the kick as a 24-bit WAV at the project's sample rate, the way it sounds (including "Listen to"). Returns the file */
  juce::File exportWav(const juce::File& dir) const;

  static constexpr int SLOTS = 5, VOICES = 3;
  static constexpr double FADE_SECS = .005;

private:
  juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
  void timerCallback() override;
  void run() override;
  bool renderIfChanged();
  int acquire();
  void release(int slot);
  void noteOn();
  void play(float* L, float* R, int from, int to);

  const int N;
  std::vector<std::atomic<float>*> raw;
  std::vector<juce::RangedAudioParameter*> params;
public:
  juce::AudioProcessorValueTreeState apvts;
private:
  std::atomic<bool> audOff{ false }, wantPlay{ false }, playing_{ false };
  std::atomic<juce::uint32> playAt{ 0 };
  std::atomic<int> hold_{ 0 };
  float prevAud = 0, prevLevel = 1; bool levelPrimed = false;

  struct Slot { std::vector<float> L, R; int length = 0; bool stereo = false; std::atomic<int> users{ 0 }; };
  Slot slots[SLOTS];
  std::atomic<int> ready{ -1 };
  std::atomic<long long> published{ 0 };
  struct Voice { int slot = -1; int pos = 0; float gain = 1; bool fading = false; };
  Voice voices[VOICES];

  std::atomic<float> playMs_{ -1.f }, peak_{ 0.f };
  std::atomic<int> hits_{ 0 }, stateVersion_{ 0 };
  std::atomic<double> bpm_{ 0 };
  juce::CriticalSection uiMx; juce::String ui_, preset_;

  std::mutex renderMx;                                         /* the audio thread only takes it when exporting */
  kx::Synth synth;
  double last[kx::NP]; bool lastValid = false;
  double sr = 0; float fadeStep = 0;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KXProcessor)
};
