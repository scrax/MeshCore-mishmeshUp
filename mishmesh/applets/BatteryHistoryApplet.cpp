#include <mishmesh/applets/BatteryHistoryApplet.h>
#include <mishmesh/core/AppletRegistry.h>
#include <mishmesh/core/BatteryHistory.h>
#include <mishmesh/core/Canvas.h>
#include <mishmesh/core/Metrics.h>
#include <mishmesh/text/Fonts.h>
#include <stdio.h>

namespace mishmesh {

BatteryHistoryApplet::BatteryHistoryApplet() : Applet("Battery") {}

void BatteryHistoryApplet::onStart(AppletContext& ctx) {
  _app = ctx.app;
  _tabs.clear();
  _tabs.addTab("Battery", (uint16_t)Icon::BatteryFull);
  _tabs.setSelected(0);
}

int BatteryHistoryApplet::onRender(Canvas& c) {
  int w = c.width(), h = c.height();

  _tabs.setBattery(_app ? _app->batteryMillivolts() : 0);
  const int barH = barHeight(c, 13);
  _tabs.draw(c, 0, 0, w, barH);
  int bodyY = barH + 1;
  int bodyH = h - bodyY;

  BatteryStats st;
  const BatteryHistory* hist = nullptr;
  if (_app && _app->batteryHistory(st)) hist = st.history;

  if (!hist || !hist->primed()) {
    c.drawText(fontBody(), w / 2, bodyY + bodyH / 2 - c.fontHeight(fontBody()) / 2,
               "-- V", DisplayDriver::LIGHT, TextAlign::Center);
    return 1000;
  }

  uint16_t curMv = st.currentMv ? st.currentMv : hist->bucket(hist->bucketCount() - 1);
  uint16_t mn = hist->minMv(), mx = hist->maxMv();
  if (mn == 0) mn = curMv;
  if (mx == 0) mx = curMv;
  if (curMv < mn) mn = curMv;
  if (curMv > mx) mx = curMv;

  // Average over valid buckets
  int32_t sum = 0;
  int valid = 0;
  int n = hist->bucketCount();
  for (int i = 0; i < n; i++) {
    uint16_t v = hist->bucket(i);
    if (v > 0) { sum += v; valid++; }
  }
  uint16_t avgMv = valid ? (uint16_t)(sum / valid) : curMv;

  int capH = c.lineHeight(fontCaption());
  int nh = c.fontHeight(fontNum());

  // --- hero: voltage + gauge bar a dx ---
  char num[8];
  snprintf(num, sizeof(num), "%d.%02d", curMv / 1000, (curMv % 1000) / 10);
  c.drawText(fontNum(), 3, bodyY + 1, num, DisplayDriver::LIGHT);
  int nw = c.textWidth(fontNum(), num);
  int ux = 3 + nw + 1;
  c.drawText(fontBody(), ux, bodyY + 1 + nh - c.fontHeight(fontBody()), "V",
             DisplayDriver::LIGHT);
  int uw = c.textWidth(fontBody(), "V");

  // Gauge bar
  int range = (int)mx - (int)mn;
  if (range < 1) range = 1;
  const int GW = 30, GH = 6;
  int gx0 = ux + uw + 4;
  int gy0 = bodyY + 1 + (nh - GH) / 2;
  c.drawRect(gx0, gy0, GW, GH, DisplayDriver::LIGHT);
  int fillW = (GW - 2) * (int)(curMv - mn) / range;
  if (fillW > 0) c.fillRect(gx0 + 1, gy0 + 1, fillW, GH - 2, DisplayDriver::LIGHT);

  // --- bar chart ---
  int gx = 3;
  int chartY = bodyY + nh + 2;
  int chartH = bodyY + bodyH - chartY - capH - 2;
  if (chartH < 4) chartH = 4;
  int baseline = chartY + chartH;
  int graphTop = chartY;
  int graphH = baseline - graphTop;
  if (graphH < 4) graphH = 4;
  int32_t lo = mn, hi = mx;
  if (hi - lo < 1) hi = lo + 1;
  int chartW = w - gx - 3;
  int bw = chartW / n;
  if (bw < 1) bw = 1;
  int drawW = bw > 1 ? bw - 1 : 1;
  int remainder = chartW - bw * n;

  for (int i = 0; i < n; i++) {
    uint16_t v = hist->bucket(i);
    if (v == 0) continue;
    int bh = (int)(((int32_t)v - lo) * graphH / (hi - lo));
    if (bh > graphH) bh = graphH;
    int x = gx + i * bw;
    int dw = drawW + (i == n - 1 ? remainder : 0);
    if (bh > 0) c.fillRect(x, baseline - bh, dw, bh, DisplayDriver::LIGHT);
  }

  // median line
  int ay = baseline - (int)(((int32_t)avgMv - lo) * graphH / (hi - lo));
  if (ay < graphTop) ay = graphTop;
  c.fillStipple(gx, ay, chartW, 1, DisplayDriver::LIGHT);   // ← chartW non spanW

  // Baseline
  c.fillRect(gx, baseline + 1, chartW, 1, DisplayDriver::LIGHT);   // ← chartW   

  // Caption
  char line[32];
  snprintf(line, sizeof(line), "min %d.%02d  max %d.%02d  avg %d.%02d",
           mn / 1000, (mn % 1000) / 10,
           mx / 1000, (mx % 1000) / 10,
           avgMv / 1000, (avgMv % 1000) / 10);
  c.drawText(fontCaption(), gx, bodyY + bodyH - capH, "24h", DisplayDriver::LIGHT);
  c.drawText(fontCaption(), w, bodyY + bodyH - capH, line, DisplayDriver::LIGHT, TextAlign::Right);
  return 1000;
}

bool BatteryHistoryApplet::onInput(InputEvent ev) {
  if (_tabs.onInput(ev)) { _tab = _tabs.selected(); return true; }
  return false;
}

BatteryHistoryApplet& batteryHistoryApplet() {
  static BatteryHistoryApplet a;
  return a;
}

MISHMESH_REGISTER_APPLET_ICON(&batteryHistoryApplet(), Placement::UtilityMenu, "Battery", 0,
                              (uint16_t)Icon::BatteryFull);

}  // namespace mishmesh