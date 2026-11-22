#include <mishmesh/applets/NoiseFloorApplet.h>
#include <mishmesh/core/AppletRegistry.h>
#include <mishmesh/core/Canvas.h>
#include <mishmesh/text/Fonts.h>
#include <stdio.h>

namespace mishmesh {

NoiseFloorApplet::NoiseFloorApplet() : Applet("Noise Floor") {}

void NoiseFloorApplet::onStart(AppletContext& ctx) {
  _app = ctx.app;
  _count = 0;
  _head = 0;
  _lastSampleAt = 0;
  _primed = false;
  _tabs.clear();
  _tabs.addTab("Noise", (uint16_t)Icon::Radio);
  _tabs.setSelected(0);
}

void NoiseFloorApplet::sample(uint32_t now) {
  if (!_app) return;
  int16_t v = _app->noiseFloorDbm();
  if (v == INT16_MIN) return;   // unsupported, or no reading yet
  if (_primed && now - _lastSampleAt < SAMPLE_INTERVAL_MS) return;
  _lastSampleAt = now;
  _primed = true;
  _samples[_head] = v;
  _head = (_head + 1) % SAMPLES;
  if (_count < SAMPLES) _count++;
}

int NoiseFloorApplet::onRender(Canvas& c) {
  int w = c.width(), h = c.height();
  sample(c.now());

  _tabs.setBattery(_app ? _app->batteryMillivolts() : 0);
  const int barH = barHeight(c, 13);
  _tabs.draw(c, 0, 0, w, barH);
  int bodyY = barH + 1;
  int bodyH = h - bodyY;

  if (!_primed) {
    c.drawText(fontBody(), w / 2, bodyY + bodyH / 2 - c.fontHeight(fontBody()) / 2,
               "-- dBm", DisplayDriver::LIGHT, TextAlign::Center);
    return 1000;
  }

  int16_t cur = _samples[(_head - 1 + SAMPLES) % SAMPLES];
  int16_t mn = cur, mx = cur;
  int32_t sum = 0;                          // ← aggiunto
  int oldestIdx = (_head - _count + SAMPLES) % SAMPLES;
  for (int i = 0; i < _count; i++) {
    int16_t v = _samples[(oldestIdx + i) % SAMPLES];
    if (v < mn) mn = v;
    if (v > mx) mx = v;
    sum += v;                                // ← aggiunto
  }
  int16_t avg = (int16_t)(sum / _count);    // ← aggiunto

  int capH = c.lineHeight(fontCaption());
  int nh = c.fontHeight(fontNum());

  // --- hero: numero + unità + gauge bar a dx ---
  char num[8];
  snprintf(num, sizeof(num), "%d", (int)cur);
  c.drawText(fontNum(), 3, bodyY + 1, num, DisplayDriver::LIGHT);
  int nw = c.textWidth(fontNum(), num);
  int ux = 3 + nw + 1;
  c.drawText(fontBody(), ux, bodyY + 1 + nh - c.fontHeight(fontBody()), "dBm",
             DisplayDriver::LIGHT);
  int uw = c.textWidth(fontBody(), "dBm");

  // Gauge bar: 30px wide, 6px tall, a destra del testo
  int16_t range = mx - mn;
  if (range < 1) range = 1;
  const int GW = 30, GH = 6;
  int gx0 = ux + uw + 4;
  int gy0 = bodyY + 1 + (nh - GH) / 2;
  c.drawRect(gx0, gy0, GW, GH, DisplayDriver::LIGHT);
  int fillW = (GW - 2) * (int)(cur - mn) / (int)range;
  if (fillW > 0) c.fillRect(gx0 + 1, gy0 + 1, fillW, GH - 2, DisplayDriver::LIGHT);

  // --- bar chart (occupa tutto il resto) ---
  int chartY = bodyY + nh + 2;
  int chartH = bodyY + bodyH - chartY - capH - 2;
  if (chartH < 4) chartH = 4;
  int gx = 3;
  int bw = (w - gx - 3) / SAMPLES;
  if (bw < 1) bw = 1;
  int drawW = bw > 1 ? bw - 1 : 1;
  int spanW = bw * _count;
  int baseline = chartY + chartH;
  int graphTop = chartY;
  int graphH = baseline - graphTop;
  if (graphH < 4) graphH = 4;

  int32_t lo = mn, hi = mx;
  if (hi - lo < 1) hi = lo + 1;

  for (int i = 0; i < _count; i++) {
    int16_t v = _samples[(oldestIdx + i) % SAMPLES];
    int bh = (int)((int32_t)(v - lo) * graphH / (hi - lo));
    if (bh > graphH) bh = graphH;
    int x = gx + i * bw;
    if (bh > 0) c.fillRect(x, baseline - bh, drawW, bh, DisplayDriver::LIGHT);
  }

  // Linea media dashed
  int ay = baseline - (int)((int32_t)(avg - lo) * graphH / (hi - lo));
  if (ay < graphTop) ay = graphTop;
  c.fillStipple(gx, ay, spanW, 1, DisplayDriver::LIGHT);

  // Baseline axis
  c.fillRect(gx, baseline + 1, spanW, 1, DisplayDriver::LIGHT);

  // Caption
  char line[32];
  snprintf(line, sizeof(line), "min %d  max %d  avg %d", (int)mn, (int)mx, (int)avg);
  c.drawText(fontCaption(), gx, bodyY + bodyH - capH, "60s", DisplayDriver::LIGHT);
  c.drawText(fontCaption(), w, bodyY + bodyH - capH, line, DisplayDriver::LIGHT, TextAlign::Right);
  return 1000;
}

NoiseFloorApplet& noiseFloorApplet() {
  static NoiseFloorApplet a;
  return a;
}

bool NoiseFloorApplet::onInput(InputEvent ev) {
  if (_tabs.onInput(ev)) { _tab = _tabs.selected(); return true; }
  return false;
}

MISHMESH_REGISTER_APPLET_ICON(&noiseFloorApplet(), Placement::UtilityMenu, "Noise Floor", 3,
                              (uint16_t)Icon::Radio);

}  // namespace mishmesh
