#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "KXParams.h"
#include <atomic>
#include <mutex>
#include <vector>

/* Kick Explorer como instrumento (VST3 y Standalone).
   - El kick se calcula antes de que haga falta: un hilo mira las perillas cada 5 ms y, si cambiaron, lo calcula entero en uno
     de SLOTS buffers ya reservados y lo publica. El hilo de audio solo lo reproduce, sin locks ni reservas de memoria.
     Cuando el DAW exporta más rápido que en tiempo real, se calcula en el momento: el archivo sale como lo que se escucha.
   - Cualquier nota MIDI dispara; la nota y la velocidad no cambian nada (la afinación la pone la key). Un golpe nuevo corta al
     anterior con un fundido de 5 ms.
   - El proyecto guarda las perillas y, en "ui", lo que es de la interfaz (el preset, los candados y la otra versión del A/B):
     un texto que arma y entiende la página. */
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

  /* ---- perillas (índices de kx::param) ---- */
  juce::RangedAudioParameter* param(int i) const { return params[(size_t)i]; }
  double paramValue(int i) const { return kx::snapValue(i, raw[(size_t)i]->load(std::memory_order_relaxed)); }
  void currentValues(double* out) const;                       /* toda la tabla: numParams() valores */
  /* mientras exista uno, no se calcula nada: para cambiar muchas perillas juntas (un preset) sin kicks a medio camino */
  struct Hold { KXProcessor& p; explicit Hold(KXProcessor& q) : p(q) { p.hold_++; } ~Hold() { p.hold_--; } };

  /* ---- para la interfaz ---- */
  void audition();                                             /* tocar lo que acaba de cambiar (si el tema está sonando, no: se escucha en el próximo golpe) */
  long long renders() const { return published.load(); }
  float playMs() const { return playMs_.load(std::memory_order_relaxed); }   /* dónde va el golpe, en ms (-1: no suena) */
  int hits() const { return hits_.load(std::memory_order_relaxed); }
  float takePeak() { return peak_.exchange(0.f, std::memory_order_relaxed); }   /* el pico de salida desde la última lectura */
  double hostBpm() const { return bpm_.load(std::memory_order_relaxed); }       /* 0: el host no lo dice */
  void setUi(const juce::String& text, const juce::String& preset);
  juce::String ui() const { const juce::ScopedLock lk(uiMx); return ui_; }
  juce::String presetName() const { const juce::ScopedLock lk(uiMx); return preset_; }
  int stateVersion() const { return stateVersion_.load(); }    /* sube cuando el host carga un estado: la interfaz se rearma */
  juce::Point<int> editorSize{ 1150, 640 };

  /* el kick como WAV de 24 bits a la frecuencia del proyecto, tal como suena (con "Escuchar"). Devuelve el archivo */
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

  std::mutex renderMx;                                         /* el hilo de audio solo lo toma al exportar */
  kx::Synth synth;
  double last[kx::NP]; bool lastValid = false;
  double sr = 0; float fadeStep = 0;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KXProcessor)
};
