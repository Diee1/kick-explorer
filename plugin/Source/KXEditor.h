/* Kick Explorer. Copyright (C) 2026 Diee_1. SPDX-License-Identifier: AGPL-3.0-only */
#pragma once
#include "KXProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>
#include <functional>
#include <map>
#include <set>

/* The plugin window: ui/kick-explorer.html in WebView2 and, below it, a native strip with what a page can't do (dragging the
   WAV onto a DAW track) and the output volume. What the page and the plugin say to each other is documented in the page, under
   "the bridge with the plugin". The page sends the strip's texts, in the chosen language. */
class KXEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
  explicit KXEditor(KXProcessor&);
  ~KXEditor() override;
  void paint(juce::Graphics&) override;
  void resized() override;

private:
  /* the strip's buttons, drawn like the page's */
  struct StripButton : juce::Button {
    std::function<void(bool)> onHover;
    explicit StripButton(const juce::String& t) : juce::Button(t) {}
    void paintButton(juce::Graphics&, bool over, bool down) override;
    void mouseEnter(const juce::MouseEvent& e) override { juce::Button::mouseEnter(e); if (onHover) onHover(true); }
    void mouseExit(const juce::MouseEvent& e) override { juce::Button::mouseExit(e); if (onHover) onHover(false); }
  };
  struct DragArea : juce::Component {
    KXEditor& ed; juce::String label{ "Drag the kick to your DAW" }; bool dragging = false;
    explicit DragArea(KXEditor& e) : ed(e) { setMouseCursor(juce::MouseCursor::DraggingHandCursor); setRepaintsOnMouseActivity(true); }
    void paint(juce::Graphics&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override { dragging = false; }
    void mouseEnter(const juce::MouseEvent&) override { ed.hint("dragwav"); }
    void mouseExit(const juce::MouseEvent&) override { ed.hint({}); }
  };
  struct LevelBar : juce::Slider {
    std::function<void(bool)> onHover; juce::String label{ "Output" }, comma{ "." };
    LevelBar();
    void paint(juce::Graphics&) override;
    void resized() override { juce::Slider::resized(); setMouseDragSensitivity(juce::jmax(50, getWidth())); }
    void mouseEnter(const juce::MouseEvent& e) override { juce::Slider::mouseEnter(e); if (onHover) onHover(true); repaint(); }
    void mouseExit(const juce::MouseEvent& e) override { juce::Slider::mouseExit(e); if (onHover) onHover(false); repaint(); }
  };
  static constexpr int STRIP = 44;

  juce::WebBrowserComponent::Options makeOptions();
  void timerCallback() override;
  void emit(const char* event, juce::DynamicObject* data) { juce::var v(data); if (web) web->emitEventIfBrowserIsVisible(event, v); }
  void hint(const juce::String& what);
  void sendState();
  void sendPresets(const juce::var& saved);
  void onSet(const juce::var&);
  void onGesture(const juce::var&, bool begin);
  void endGestures();
  void onStrip(const juce::var&);
  juce::File writeWav();

  KXProcessor& proc;
  DragArea drag{ *this };
  StripButton saveBtn{ "Save WAV" }, folderBtn{ "Open folder" };
  LevelBar level;
  std::unique_ptr<juce::SliderParameterAttachment> levelAtt;
  std::unique_ptr<juce::WebBrowserComponent> web;              /* empty if this machine doesn't have WebView2 */
  juce::HyperlinkButton getWebView;
  juce::String noWebView;

  std::map<juce::String, int> index;                           /* knob id -> its place in the table */
  std::vector<double> lastSent;                                /* the last value the page knows of each one */
  std::set<int> held;                                          /* the ones being dragged */
  bool ready = false, wasPlaying = false;
  int lastHits = 0, lastState = 0;
  double lastBpm = 0, lastRate = 0;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KXEditor)
};
