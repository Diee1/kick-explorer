/* Kick Explorer. Copyright (C) 2026 Diee_1. SPDX-License-Identifier: AGPL-3.0-only */
#include "KXEditor.h"
#include "KXFiles.h"
#include "KxUiData.h"
#include <limits>

/* the page's palette */
namespace pal {
static const juce::Colour bg(0xff121318), panel(0xff191a20), panel2(0xff22242c), hover(0xff292b35), line(0xff2d2f39), dim(0xff6b6c7b),
  ink(0xfff1f0f5), muted(0xffa4a4b2), knock(0xffec5fae), knockHi(0xfff27bbd), knockInk(0xff1d0814), out(0xffdcdce6);
}
static juce::Font uiFont(float size, bool bold = false) { return juce::Font(juce::FontOptions("Segoe UI", size, bold ? juce::Font::bold : juce::Font::plain)); }
static juce::Font numFont(float size) { return juce::Font(juce::FontOptions("Bahnschrift", "Condensed", size)); }

/* the page is embedded in the plugin, it is not a loose file */
static std::optional<juce::WebBrowserComponent::Resource> getResource(const juce::String& url) {
  const auto path = url.fromFirstOccurrenceOf("/", false, false).upToFirstOccurrenceOf("?", false, false);
  if (path.isNotEmpty() && path != "index.html") return std::nullopt;
  const auto* d = reinterpret_cast<const std::byte*>(KxUiData::kickexplorer_html);
  return juce::WebBrowserComponent::Resource{ std::vector<std::byte>(d, d + KxUiData::kickexplorer_htmlSize), "text/html" };
}

juce::WebBrowserComponent::Options KXEditor::makeOptions() {
  using Opt = juce::WebBrowserComponent::Options;
  return Opt{}
   #if JUCE_WINDOWS
    .withBackend(Opt::Backend::webview2)                       /* elsewhere, the system's own browser */
   #endif
    .withWinWebView2Options(Opt::WinWebView2{}.withUserDataFolder(kxfiles::appData().getChildFile("WebView2"))
                              .withBackgroundColour(pal::bg).withStatusBarDisabled().withBuiltInErrorPageDisabled())
    .withNativeIntegrationEnabled()
    .withKeepPageLoadedWhenBrowserIsHidden()
    .withEventListener("kx_ready", [this](const juce::var&) { sendState(); })
    .withEventListener("kx_set", [this](const juce::var& m) { onSet(m); })
    .withEventListener("kx_grab", [this](const juce::var& m) { onGesture(m, true); })
    .withEventListener("kx_drop", [this](const juce::var& m) { onGesture(m, false); })
    .withEventListener("kx_trig", [this](const juce::var&) {
      auto* p = proc.param(kx::AUD); p->beginChangeGesture(); p->setValueNotifyingHost(1.0f); p->endChangeGesture(); })
    .withEventListener("kx_hear", [this](const juce::var&) { proc.audition(); })
    .withEventListener("kx_ui", [this](const juce::var& m) { proc.setUi(m["ui"].toString(), m["name"].toString().substring(0, 40)); })
    .withEventListener("kx_list", [this](const juce::var&) { sendPresets({}); })
    .withEventListener("kx_save", [this](const juce::var& m) {
      sendPresets(kxfiles::savePreset(kxfiles::presets(), m["name"].toString(), m["text"].toString()).existsAsFile()); })
    .withEventListener("kx_del", [this](const juce::var& m) { kxfiles::deletePreset(kxfiles::presets(), m["file"].toString()); sendPresets({}); })
    .withEventListener("kx_strip", [this](const juce::var& m) { onStrip(m); })
    .withEventListener("kx_log", [](const juce::var& m) { kxfiles::log(m.toString().substring(0, 2000)); })
    .withResourceProvider([](const juce::String& url) { return getResource(url); });
}

KXEditor::KXEditor(KXProcessor& p) : AudioProcessorEditor(p), proc(p) {
  const auto size = proc.editorSize;                           /* before setting the limits: resized() overwrites it */
  const int n = kx::numParams();
  lastSent.assign((size_t)n, std::numeric_limits<double>::quiet_NaN());
  for (int i = kx::FIRST; i < n; i++) index[juce::String::fromUTF8(kx::param(i).id.c_str())] = i;

  const auto options = makeOptions();
  if (juce::WebBrowserComponent::areOptionsSupported(options)) {
    web = std::make_unique<juce::WebBrowserComponent>(options);
    addAndMakeVisible(*web);
    web->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());
  } else {
    const auto lang = juce::SystemStats::getUserLanguage().substring(0, 2).toLowerCase();
    noWebView = juce::String::fromUTF8(lang == "es" ? "Para mostrar su ventana, Kick Explorer necesita WebView2, que es de Microsoft y es gratis. Instalalo y volvé a abrir el plugin. El sonido anda igual."
                                     : lang == "pt" ? "Para mostrar a janela, o Kick Explorer precisa do WebView2, que é da Microsoft e é grátis. Instale e abra o plugin de novo. O som funciona do mesmo jeito."
                                                    : "To show its window, Kick Explorer needs WebView2, a free component from Microsoft. Install it and open the plugin again. The sound works anyway.");
    getWebView.setButtonText("developer.microsoft.com/microsoft-edge/webview2");
    getWebView.setURL(juce::URL("https://developer.microsoft.com/microsoft-edge/webview2/"));
    getWebView.setColour(juce::HyperlinkButton::textColourId, pal::knock);
    addAndMakeVisible(getWebView);
  }

  saveBtn.onClick = [this] { writeWav(); };
  folderBtn.onClick = [] { auto d = kxfiles::documents(); kxfiles::presets().createDirectory(); d.startAsProcess(); };
  saveBtn.onHover = [this](bool on) { hint(on ? "savewav" : ""); };
  folderBtn.onHover = [this](bool on) { hint(on ? "folder" : ""); };
  level.onHover = [this](bool on) { hint(on ? "level" : ""); };
  levelAtt = std::make_unique<juce::SliderParameterAttachment>(*proc.param(kx::LEVEL), level, nullptr);
  level.setDoubleClickReturnValue(true, kx::param(kx::LEVEL).def);
  for (juce::Component* c : { (juce::Component*)&drag, (juce::Component*)&saveBtn, (juce::Component*)&folderBtn, (juce::Component*)&level }) {
    c->setWantsKeyboardFocus(false); addAndMakeVisible(c);
  }

  /* the page scales itself to fill the window (fit()). The initial size fits a 1080p screen at 125% with the DAW around it; a
     bigger window makes everything bigger, and the size is saved with the project */
  setResizable(true, true);
  setResizeLimits(900, 450, 2600, 1600);
  setSize(size.x, size.y);
  startTimerHz(30);
}

KXEditor::~KXEditor() { stopTimer(); endGestures(); levelAtt.reset(); web.reset(); }

void KXEditor::paint(juce::Graphics& g) {
  g.fillAll(pal::bg);
  g.setColour(pal::line); g.drawHorizontalLine(getHeight() - STRIP, 0, (float)getWidth());
  if (noWebView.isEmpty()) return;
  g.setColour(pal::ink); g.setFont(uiFont(20));
  g.drawFittedText(noWebView, getLocalBounds().withTrimmedBottom(STRIP + 60).reduced(getWidth() / 5, 0), juce::Justification::centred, 6);
}

void KXEditor::resized() {
  auto r = getLocalBounds();
  auto strip = r.removeFromBottom(STRIP).reduced(11, 8);
  if (web) web->setBounds(r);
  getWebView.setBounds(r.withSizeKeepingCentre(420, 30).translated(0, 60));
  drag.setBounds(strip.removeFromLeft(236)); strip.removeFromLeft(8);
  saveBtn.setBounds(strip.removeFromLeft(110)); strip.removeFromLeft(8);
  folderBtn.setBounds(strip.removeFromLeft(110));
  level.setBounds(strip.removeFromRight(210).reduced(0, 2));
  proc.editorSize = { getWidth(), getHeight() };
}

/* ---------- the strip at the bottom ---------- */
void KXEditor::StripButton::paintButton(juce::Graphics& g, bool over, bool down) {
  const auto r = getLocalBounds().toFloat().reduced(.5f);
  g.setColour(over || down ? pal::panel2 : pal::panel); g.fillRoundedRectangle(r, 7);
  g.setColour(over || down ? pal::dim : pal::line); g.drawRoundedRectangle(r, 7, 1);
  g.setColour(pal::ink); g.setFont(uiFont(15.5f)); g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centred);
}

void KXEditor::DragArea::paint(juce::Graphics& g) {
  const auto r = getLocalBounds().toFloat();
  g.setColour(isMouseOver() ? pal::knockHi : pal::knock); g.fillRoundedRectangle(r, 7);
  g.setColour(pal::knockInk);
  for (int x = 0; x < 2; x++) for (int y = 0; y < 3; y++) g.fillEllipse(12.f + (float)x * 5, r.getCentreY() - 6.2f + (float)y * 5, 2.4f, 2.4f);   /* the grip */
  g.setFont(uiFont(16, true)); g.drawText(label, getLocalBounds().withTrimmedLeft(24).withTrimmedRight(8), juce::Justification::centred);
}
void KXEditor::DragArea::mouseDrag(const juce::MouseEvent& e) {
  if (dragging || e.getDistanceFromDragStart() < 4) return;
  dragging = true;
  auto f = ed.writeWav();
  if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles({ f.getFullPathName() }, false, this, [this] { dragging = false; });
}

KXEditor::LevelBar::LevelBar() {
  setSliderStyle(juce::Slider::LinearBar); setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
  setSliderSnapsToMousePosition(false); setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
}
void KXEditor::LevelBar::paint(juce::Graphics& g) {
  const auto r = getLocalBounds().toFloat();
  const float x = r.getWidth() * (float)valueToProportionOfLength(getValue());
  { juce::Graphics::ScopedSaveState save(g); juce::Path shape; shape.addRoundedRectangle(r, 5); g.reduceClipRegion(shape);
    g.fillAll(isMouseOverOrDragging() ? pal::hover : pal::panel2);
    g.setGradientFill(juce::ColourGradient(pal::out.withAlpha(.06f), 0, 0, pal::out.withAlpha(.24f), juce::jmax(1.f, x), 0, false)); g.fillRect(0.f, 0.f, x, r.getHeight());
    g.setColour(pal::out); g.fillRect(0.f, r.getBottom() - 2, x, 2.f); g.fillRoundedRectangle(x - 2, r.getBottom() - 7, 4, 9, 2); }
  const double v = juce::roundToInt(getValue() * 10) / 10.0;
  const auto t = (v > 0 ? "+" : v < 0 ? juce::String::fromUTF8("−") : juce::String()) + juce::String(std::abs(v), 1).replace(".", comma) + " dB";
  g.setColour(pal::out); g.setFont(uiFont(15)); g.drawText(label, getLocalBounds().withTrimmedLeft(8).withTrimmedBottom(2), juce::Justification::centredLeft);
  g.setColour(pal::ink); g.setFont(numFont(18)); g.drawText(t, getLocalBounds().withTrimmedRight(8).withTrimmedBottom(2), juce::Justification::centredRight);
}

void KXEditor::onStrip(const juce::var& m) {
  drag.label = m["drag"].toString(); drag.setTitle(drag.label); drag.repaint();
  saveBtn.setButtonText(m["save"].toString()); folderBtn.setButtonText(m["folder"].toString());
  level.label = m["level"].toString(); level.setTitle(level.label); level.comma = m["comma"].toString(); level.repaint();
}
/* the page's help line also explains the strip */
void KXEditor::hint(const juce::String& what) { auto* o = new juce::DynamicObject(); o->setProperty("k", what); emit("kx_hint", o); }

juce::File KXEditor::writeWav() {
  auto f = proc.exportWav(kxfiles::documents());
  auto* o = new juce::DynamicObject(); o->setProperty("ok", f.existsAsFile()); o->setProperty("name", f.getFileName()); emit("kx_wav", o);
  return f;
}

/* ---------- the bridge ---------- */
void KXEditor::sendState() {
  endGestures();
  auto* vals = new juce::DynamicObject(); juce::var v(vals);
  for (auto& [id, i] : index) vals->setProperty(id, lastSent[(size_t)i] = proc.paramValue(i));
  lastBpm = proc.hostBpm(); lastRate = proc.getSampleRate(); lastState = proc.stateVersion(); lastHits = proc.hits();
  auto* o = new juce::DynamicObject();
  o->setProperty("vals", v); o->setProperty("ui", proc.ui()); o->setProperty("user", kxfiles::listPresets(kxfiles::presets()));
  o->setProperty("bpm", lastBpm); o->setProperty("rate", lastRate); o->setProperty("hits", lastHits);
  o->setProperty("alone", proc.wrapperType == juce::AudioProcessor::wrapperType_Standalone);
  ready = true;
  emit("kx_state", o);
}

void KXEditor::sendPresets(const juce::var& saved) {
  auto* o = new juce::DynamicObject(); o->setProperty("list", kxfiles::listPresets(kxfiles::presets()));
  if (!saved.isVoid()) o->setProperty("saved", saved);
  emit("kx_user", o);
}

void KXEditor::onSet(const juce::var& msg) {
  auto* vals = msg["vals"].getDynamicObject();
  if (!vals) return;
  KXProcessor::Hold hold(proc);
  for (auto& prop : vals->getProperties()) {
    auto it = index.find(prop.name.toString());
    if (it == index.end()) continue;
    const int i = it->second; const double v = kx::snapValue(i, (double)prop.value);
    auto* p = proc.param(i); const float nv = p->convertTo0to1((float)v);
    lastSent[(size_t)i] = v;
    if (p->getValue() == nv) continue;
    const bool dragging = held.count(i) > 0;
    if (!dragging) p->beginChangeGesture();
    p->setValueNotifyingHost(nv);
    if (!dragging) p->endChangeGesture();
  }
}

void KXEditor::onGesture(const juce::var& m, bool begin) {
  auto it = index.find(m["id"].toString());
  if (it == index.end() || begin == (held.count(it->second) > 0)) return;
  if (begin) { held.insert(it->second); proc.param(it->second)->beginChangeGesture(); }
  else { held.erase(it->second); proc.param(it->second)->endChangeGesture(); }
}
void KXEditor::endGestures() { for (int i : held) proc.param(i)->endChangeGesture(); held.clear(); }

void KXEditor::timerCallback() {
  if (!ready) return;
  if (proc.stateVersion() != lastState) { sendState(); return; }
  /* what the DAW moved: automation, a controller */
  auto* vals = new juce::DynamicObject(); juce::var v(vals);
  for (auto& [id, i] : index) {
    const double x = proc.paramValue(i);
    if (x != lastSent[(size_t)i]) vals->setProperty(id, lastSent[(size_t)i] = x);
  }
  if (vals->getProperties().size() > 0) { auto* o = new juce::DynamicObject(); o->setProperty("vals", v); emit("kx_params", o); }
  if (proc.hostBpm() != lastBpm || proc.getSampleRate() != lastRate) {
    lastBpm = proc.hostBpm(); lastRate = proc.getSampleRate();
    auto* o = new juce::DynamicObject(); o->setProperty("bpm", lastBpm); o->setProperty("rate", lastRate); emit("kx_host", o);
  }
  /* what is playing: the cursor on the wave and the meter. Only while something plays, or right after it stops */
  const float ms = proc.playMs(), pk = proc.takePeak(); const int h = proc.hits();
  const bool playing = ms >= 0 || pk > 1e-5f;
  if (playing || wasPlaying || h != lastHits) {
    auto* o = new juce::DynamicObject(); o->setProperty("t", ms); o->setProperty("pk", pk); o->setProperty("hits", h); emit("kx_play", o);
  }
  wasPlaying = playing; lastHits = h;
}
