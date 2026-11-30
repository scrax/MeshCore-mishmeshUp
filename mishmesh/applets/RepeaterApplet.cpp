#include <mishmesh/applets/RepeaterApplet.h>
#include <mishmesh/core/AppletHost.h>
#include <mishmesh/core/Canvas.h>
#include <mishmesh/text/Fonts.h>
#include <mishmesh/applets/KeypadApplet.h>
#include <math.h>
#include <stdio.h>

namespace mishmesh {

// Kept to two lines: it scrolls with the list as a header, so on a short (160x80)
// screen the options must still be visible below it at the top of the scroll.
static const char* INFO =
  "Off-grid repeater. Leaves your normal mesh while on.";

RepeaterApplet::RepeaterApplet() : Applet("Repeater") {}

int RepeaterApplet::count() const {
  const int freqCount = _app ? _app->repeatFreqCount() : 0;
#ifdef CUSTOM_OFF_GRID
  return 1 + freqCount + 1;  // Off + frequencies + Custom
#else
  return 1 + freqCount;      // Off + frequencies
#endif
}

const char* RepeaterApplet::label(int i) const {
  if (i == 0) return "Off";
#ifdef CUSTOM_OFF_GRID
  if (i == count() - 1) return "Custom...";
#endif
  snprintf(_lbl, sizeof(_lbl), "%.3f MHz", _app ? _app->repeatFreqMhz(i - 1) : 0.0f);
  return _lbl;
}

bool RepeaterApplet::radioOn(int i) const {
  if (!_tgt) return i == 0;
  const RadioConfig& c = _tgt->stagedConfig();
  if (i == 0) return !c.repeater;
#ifdef CUSTOM_OFF_GRID
  if (i == count() - 1) return c.repeater;
#endif
  if (!c.repeater || !_app) return false;
  return fabsf(_app->repeatFreqMhz(i - 1) - c.freqMhz) < 0.001f;
}

void RepeaterApplet::onStart(AppletContext& ctx) {
  _app = ctx.app;
  _host = ctx.host;
  _list.setRowHeight(12);
  _list.setModel(this);
  _list.resetSelection();
  for (int i = 0; i < count(); i++) if (radioOn(i)) { _list.setSelected(i); break; }
}

void RepeaterApplet::InfoHeader::draw(Canvas& c, int x, int y, int w, int h) {
  (void)h;
  c.drawTextWrapped(fontBody(), x + 2, y, w - 4, text, DisplayDriver::LIGHT);
}

int RepeaterApplet::onRender(Canvas& c) {
  int w = c.width(), h = c.height();
  const int barH = c.fontHeight(fontBody()) + 3;
  _bar.setTitle("Repeater");
  _bar.setBattery(_app ? _app->batteryMillivolts() : 0);
  _bar.draw(c, 0, 0, w, barH);

  // Description + options scroll as one unit: the description is a ListMenu header,
  // so the whole body moves together as the selection walks the list.
  _info.text = INFO;
  _lastCaptionH = c.measureTextWrapped(fontBody(), w - 4, INFO);
  _list.setHeader(&_info, _lastCaptionH);
  int y = barH + 1;
  _lastBodyH = h - y;
  _list.draw(c, 0, y, w, _lastBodyH);
  return _list.needsAnimation() ? ListMenu::TICK_MS : 500;
}

bool RepeaterApplet::onInput(InputEvent ev) {
  if (_list.onInput(ev)) return true;
  if (ev == InputEvent::Select && _tgt) {
    int i = _list.selected();
    const RadioConfig& c = _tgt->stagedConfig();
    if (i == 0) {
      if (!c.repeater) return true;
      if (_app) { float s = _app->savedRepeatFreq(); if (s > 0.0f) _tgt->stageFrequency(s); }
      _tgt->stageRepeater(false);
 #ifdef CUSTOM_OFF_GRID
   } else if (i == count() - 1) {
      if (!c.repeater && _app) _app->setSavedRepeatFreq(c.freqMhz);
      _tgt->stageRepeater(true);
      char buf[12];
      snprintf(buf, sizeof(buf), "%.3f", c.freqMhz);
      keypadApplet().configure(buf, 8, "Freq (MHz)", onCustomFreqDone, this);
      if (_host) _host->push(&keypadApplet());
      return true;
#endif
   } else {
      // Scorciatoia predefinita
      float f = _app ? _app->repeatFreqMhz(i - 1) : 0.0f;
      if (c.repeater && fabsf(c.freqMhz - f) < 0.001f) return true;
      if (!c.repeater && _app) _app->setSavedRepeatFreq(c.freqMhz);
      _tgt->stageFrequency(f);
      _tgt->stageRepeater(true);
    }
    return true;
  }
  return false;    // Back bubbles -> host pops
}

void RepeaterApplet::onCustomFreqDone(void* ctx, const char* text) {
  auto* self = (RepeaterApplet*)ctx;
  if (self->_tgt) {
    float f = (float)atof(text);
    if (f > 0) self->_tgt->stageFrequency(f);
  }
}   

RepeaterApplet& repeaterApplet() {
  static RepeaterApplet s;
  return s;
}

}  // namespace mishmesh
