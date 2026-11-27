#include <mishmesh/applets/RadioApplet.h>
#include <mishmesh/core/AppletHost.h>
#include <mishmesh/core/AppletRegistry.h>
#include <mishmesh/core/Canvas.h>
#include <mishmesh/core/Metrics.h>
#include <mishmesh/core/ChartHelper.h>
#include <mishmesh/text/Fonts.h>
#include <mishmesh/core/AdaptiveDelay.h>
#include <stdio.h>
#include <limits.h>

namespace mishmesh {

// ── SigRows ──
int RadioApplet::SigRows::count() const { return 4; }

const char* RadioApplet::SigRows::label(int i) const {
  switch (i) {
    case 0: return "Noise Floor:";
    case 1: return "RSSI:";
    case 2: return "SNR:";
    case 3: return "TX Delay:";
  }
  return "";
}

uint16_t RadioApplet::SigRows::icon(int i) const {
  (void)i;
  return (uint16_t)Icon::Radio;
}

const char* RadioApplet::SigRows::value(int i) const {
  static char buf[16];
  auto* app = a->_app;
  if (!app) return "";
  switch (i) {
    case 0: {
      int16_t nf = app->noiseFloorDbm();
      if (nf == INT16_MIN) return "--";
      snprintf(buf, sizeof(buf), "%d dBm", (int)nf);
      return buf;
    }
    case 1: {
      int16_t rssi = app->lastRssiDbm();
      if (rssi == 0) return "--";
      snprintf(buf, sizeof(buf), "%d dBm", (int)rssi);
      return buf;
    }
    case 2: {
      float snr = app->lastSnrDb();
      snprintf(buf, sizeof(buf), "%.1f dB", snr);
      return buf;
    }
    case 3: {
      float f = mishmesh::adaptiveDelay().factor();
      snprintf(buf, sizeof(buf), "%d%%", (int)(f * 100.0f + 0.5f));
      return buf;
    }
  }
  return "";
}

// ── AirRows ──
int RadioApplet::AirRows::count() const { return 8; }

const char* RadioApplet::AirRows::label(int i) const {
  switch (i) {
    case 0: return "Time TX:";
    case 1: return "Time RX:";
    case 2: return "TX Total:";
    case 3: return "RX Total:";
    case 4: return "Budget:";
    case 5: return "Duty Cycle:";
    case 6: return "TX in last 1h:";
    case 7: return "Packets Tx/Rx:";
  }
  return "";
}

uint16_t RadioApplet::AirRows::icon(int i) const {
  (void)i;
  return (uint16_t)Icon::Zap;
}

const char* RadioApplet::AirRows::value(int i) const {
  static char buf[16];
  auto* app = a->_app;
  if (!app) return "";
  AirtimeStats st;
  if (!app->airtimeStats(st)) return "--";
  switch (i) {
    case 0: {
      uint32_t s = st.txTotalMs / 1000;
      snprintf(buf, sizeof(buf), "%u:%02u", (unsigned)(s/60), (unsigned)(s%60));
      return buf;
    }
    case 1: {
      uint32_t s = st.rxTotalMs / 1000;
      snprintf(buf, sizeof(buf), "%u:%02u", (unsigned)(s/60), (unsigned)(s%60));
      return buf;
    }
    case 2: {
      uint32_t ms = app->airtimeTotalTxMs();
      uint32_t s = ms / 1000;
      uint32_t hh = s / 3600, m = (s % 3600) / 60;
      if (hh > 0) snprintf(buf, sizeof(buf), "%uh%02um", (unsigned)hh, (unsigned)m);
      else        snprintf(buf, sizeof(buf), "%um%02us", (unsigned)m, (unsigned)(s%60));
      return buf;
    }
    case 3: {
      uint32_t ms = app->airtimeTotalRxMs();
      uint32_t s = ms / 1000;
      uint32_t hh = s / 3600, m = (s % 3600) / 60;
      if (hh > 0) snprintf(buf, sizeof(buf), "%uh%02um", (unsigned)hh, (unsigned)m);
      else        snprintf(buf, sizeof(buf), "%um%02us", (unsigned)m, (unsigned)(s%60));
      return buf;
    }
    case 4: {
      unsigned pct = st.txBudgetMax ? (unsigned)((uint64_t)st.txBudgetMs * 100u / st.txBudgetMax) : 0;
      if (pct > 100) pct = 100;
      snprintf(buf, sizeof(buf), "%u%%", pct);
      return buf;
    }
    case 5: {
      snprintf(buf, sizeof(buf), "50%%");
      return buf;
    }
    case 6: {
      uint32_t ms = st.history ? st.history->txWindowMs() : 0;
      uint32_t s = ms / 1000;
      snprintf(buf, sizeof(buf), "%u:%02u", (unsigned)(s/60), (unsigned)(s%60));
      return buf;
    }
    case 7: {
      snprintf(buf, sizeof(buf), "%u/%u",
               (unsigned)(st.sentFlood + st.sentDirect),
               (unsigned)(st.recvFlood + st.recvDirect));
      return buf;
    }
  }
  return "";
}

// ── Lifecycle ──
RadioApplet::RadioApplet() : Applet("Radio") {}

void RadioApplet::onStart(AppletContext& ctx) {
  _app = ctx.app;
  _host = ctx.host;
  _chartIdx = -1;
  _confirmRow = -1;

  _tabs.clear();
  _tabs.addTab("Battery",  (uint16_t)Icon::BatteryFull);
  _tabs.addTab("Airtime",   (uint16_t)Icon::Zap);
  _tabs.addTab("Signal",   (uint16_t)Icon::Radio);
  _tabs.addTab("Traffic",  (uint16_t)Icon::Hourglass);
  _tab = 0;
  _tabs.setSelected(0);

  _sigRows.a = this;
  _sigList.setRowHeight(14);
  _sigList.setModel(&_sigRows);
  _sigList.resetSelection();

  _airRows.a = this;
  _airList.setRowHeight(14);
  _airList.setModel(&_airRows);
  _airList.resetSelection();
}

// ── Render ──
int RadioApplet::onRender(Canvas& c) {
  int w = c.width(), h = c.height();

  if (_chartIdx >= 0) return renderChartFullScreen(c, _chartIdx);

  _tabs.setBattery(_app ? _app->batteryMillivolts() : 0);
  const int barH = barHeight(c, 13);
  _tabs.draw(c, 0, 0, w, barH);
  int bodyY = barH + 1;
  int bodyH = h - bodyY;

  switch (_tab) {
    case TAB_BATTERY: return renderBattery(c, bodyY, bodyH);
    case TAB_AIRTIME: return renderAirtime(c, bodyY, bodyH);
    case TAB_SIGNAL:  return renderSignal(c, bodyY, bodyH);
    case TAB_TRAFFIC: return renderTraffic(c, bodyY, bodyH);
  }
  return 1000;
}

int RadioApplet::renderAirtime(Canvas& c, int y, int h) {
  _airList.draw(c, 0, y, c.width(), h);
  if (_confirmRow >= 0) _confirm.draw(c, 0, y, c.width(), h);
  return _airList.needsAnimation() ? ListMenu::TICK_MS : 1000;
}

int RadioApplet::renderSignal(Canvas& c, int y, int h) {
  _sigList.draw(c, 0, y, c.width(), h);
  return _sigList.needsAnimation() ? ListMenu::TICK_MS : 1000;
}

int RadioApplet::renderBattery(Canvas& c, int y, int h) {
  int w = c.width();
  if (!_app) return 1000;

  int rowH = c.lineHeight(fontBody());
  char v[24];

  uint16_t mv = _app->batteryMillivolts();
  int cal = _app->batteryCalPercent();

  // Row 1: Voltage + Cal
  snprintf(v, sizeof(v), "%d.%02dV", mv / 1000, (mv % 1000) / 10);
  c.drawText(fontBody(), 3, y, v, DisplayDriver::LIGHT);
  snprintf(v, sizeof(v), "CAL %d%%", cal);
  c.drawText(fontBody(), w - 3, y, v, DisplayDriver::LIGHT, TextAlign::Right);
  y += rowH;

  // Row 2: % + Min
  const BatteryHistory* bh = _app->batteryHistoryPtr();
  uint16_t mn = (bh && bh->primed()) ? bh->minMv() : mv;
  int pct = (int)((mv - 3300) * 100 / (4200 - 3300));
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  pct = (int)((int32_t)pct * cal / 100);
  snprintf(v, sizeof(v), "%d%%", pct);
  c.drawText(fontBody(), 3, y, v, DisplayDriver::LIGHT);
  snprintf(v, sizeof(v), "MIN %d.%02d", mn / 1000, (mn % 1000) / 10);
  c.drawText(fontBody(), w - 3, y, v, DisplayDriver::LIGHT, TextAlign::Right);
  y += rowH;

  // Row 3: 24h range
  if (bh && bh->primed()) {
    uint16_t mx = bh->maxMv();
    snprintf(v, sizeof(v), "24h %d.%02d–%d.%02d",
             mn / 1000, (mn % 1000) / 10, mx / 1000, (mx % 1000) / 10);
    c.drawText(fontBody(), 3, y, v, DisplayDriver::LIGHT);
  } else {
    c.drawText(fontBody(), 3, y, "--", DisplayDriver::LIGHT);
  }
  y += rowH;

  // Row 4: sparkline
  if (bh && bh->primed()) {
    int n = bh->bucketCount();
    int sx = 3, sw = w - 6;
    int sh2 = h - (y - (y - rowH * 3)) - 2;
    if (sh2 < 4) sh2 = 4;
    uint16_t lo = bh->minMv(), hi = bh->maxMv();
    if (hi - lo < 1) hi = lo + 1;
    int bw = sw / n; if (bw < 1) bw = 1;
    int dw = bw;
    int remainder = sw - bw * n;
    int yBase = y + sh2;
    for (int i = 0; i < n; i++) {
      uint16_t b = bh->bucket(i);
      if (b == 0) continue;
      int bh2 = (int)((int32_t)(b - lo) * sh2 / (hi - lo));
      if (bh2 > sh2) bh2 = sh2;
      if (bh2 > 0) {
        int x = sx + i * bw;
        int thisDw = dw + (i == n - 1 ? remainder : 0);
        if (thisDw < 1) thisDw = 1;
        c.fillRect(x, yBase - bh2, thisDw, bh2, DisplayDriver::LIGHT);
      }
    }
  }
  return 1000;
}

int RadioApplet::renderTraffic(Canvas& c, int y, int h) {
  int w = c.width();
  if (!_app) return 1000;

  int rowH = c.lineHeight(fontBody());
  char v[24];

  AirtimeStats st;
  if (!_app->airtimeStats(st)) {
    c.drawText(fontBody(), w / 2, y + h / 2 - c.fontHeight(fontBody()) / 2,
               "No data", DisplayDriver::LIGHT, TextAlign::Center);
    return 1000;
  }

  snprintf(v, sizeof(v), "TX %u/%u", (unsigned)st.sentFlood, (unsigned)st.sentDirect);
  c.drawText(fontBody(), 3, y, v, DisplayDriver::LIGHT);
  y += rowH;

  snprintf(v, sizeof(v), "RX %u/%u", (unsigned)st.recvFlood, (unsigned)st.recvDirect);
  c.drawText(fontBody(), 3, y, v, DisplayDriver::LIGHT);
  y += rowH;

  uint16_t dupes = mishmesh::adaptiveDelay().currentWindowDupes();
  snprintf(v, sizeof(v), "DUP %u", (unsigned)dupes);
  c.drawText(fontBody(), 3, y, v, DisplayDriver::LIGHT);
  y += rowH;

  c.drawText(fontBody(), 3, y, "ERR --", DisplayDriver::LIGHT);
  return 1000;
}

// ── Full-screen (Airtime / Battery) ──
int RadioApplet::renderChartFullScreen(Canvas& c, int idx) {
  int w = c.width(), h = c.height();
  c.fillRect(0, 0, w, h, DisplayDriver::DARK);

  const char* title = "";
  switch (idx) {
    case 0: title = "Battery 24h"; break;
    case 1: title = "TX Airtime 1h"; break;
    case 2: title = "RX Airtime 1h"; break;
    case 3: title = "Noise Floor 24h"; break;
    case 4: title = "RSSI 24h"; break;
    case 5: title = "SNR 24h"; break;
    default: return 1000;
  }
  c.drawText(fontCaption(), 3, 2, title, DisplayDriver::LIGHT);

  int capH = c.lineHeight(fontCaption());
  int chartY = capH + 2;
  int chartH = h - chartY - capH - 2;
  if (chartH < 4) chartH = 4;
  int base = chartY + chartH;
  int gx = 3, sw = w - 6;

  // ── Battery ──
  if (idx == 0) {
    const BatteryHistory* bh = _app->batteryHistoryPtr();
    if (!bh || !bh->primed()) {
      c.drawText(fontBody(), w/2, h/2, "No data", DisplayDriver::LIGHT, TextAlign::Center);
      return 1000;
    }
    int n = bh->bucketCount();
    uint16_t lo = bh->minMv(), hi = bh->maxMv();
    if (hi - lo < 1) hi = lo + 1;
    int bw = sw / n; if (bw < 1) bw = 1;
    int dw = bw;
    int remainder = sw - bw * n;
    for (int i = 0; i < n; i++) {
      uint16_t b = bh->bucket(i);
      if (b == 0) continue;
      int bh2 = (int)((int32_t)(b - lo) * chartH / (hi - lo));
      if (bh2 > chartH) bh2 = chartH;
      if (bh2 > 0) {
        int x = gx + i * bw;
        int thisDw = dw + (i == n - 1 ? remainder : 0);
        if (thisDw < 1) thisDw = 1;
        c.fillRect(x, base - bh2, thisDw, bh2, DisplayDriver::LIGHT);
      }
    }
    c.fillRect(gx, base + 1, sw, 1, DisplayDriver::LIGHT);
    char cap[32];
    snprintf(cap, sizeof(cap), "%d.%02d–%d.%02d V", lo/1000, (lo%1000)/10, hi/1000, (hi%1000)/10);
    c.drawText(fontCaption(), 3, h - capH, cap, DisplayDriver::LIGHT);
    return 1000;
  }

  // ── Airtime TX/RX ──
  if (idx == 1 || idx == 2) {
    AirtimeStats st;
    _app->airtimeStats(st);
    if (!st.history || !st.history->bucketCount()) {
      c.drawText(fontBody(), w/2, h/2, "No data", DisplayDriver::LIGHT, TextAlign::Center);
      return 1000;
    }
    int n = st.history->bucketCount();
    uint32_t mx = st.history->maxBucket(true);
    if (mx < 1) mx = 1;
    int bw = sw / n; if (bw < 1) bw = 1;
    int dw = bw;
    int remainder = sw - bw * n;
    for (int i = 0; i < n; i++) {
      uint32_t val = (idx == 1) ? st.history->txBucket(i) : st.history->rxBucket(i);
      int bh = (int)((uint64_t)val * chartH / mx);
      if (bh > chartH) bh = chartH;
      if (bh > 0) {
        int x = gx + i * bw;
        int thisDw = dw + (i == n - 1 ? remainder : 0);
        if (thisDw < 1) thisDw = 1;
        c.fillRect(x, base - bh, thisDw, bh, DisplayDriver::LIGHT);
      }
    }
    c.fillRect(gx, base + 1, sw, 1, DisplayDriver::LIGHT);
    char cap[32];
    uint32_t totMs = (idx == 1) ? st.txTotalMs : st.rxTotalMs;
    snprintf(cap, sizeof(cap), "%u:%02u total", (unsigned)(totMs/60000), (unsigned)((totMs/1000)%60));
    c.drawText(fontCaption(), 3, h - capH, cap, DisplayDriver::LIGHT);
    return 1000;
  }

  // ── Noise Floor ──
  if (idx == 3) {
      const NoiseFloorHistory* nh = _app->noiseFloorHistoryPtr();
      if (!nh || !nh->primed()) { /* ... */ }

      int n = nh->bucketCount();

      int16_t lo = -120, hi = -60;

      int bw = sw / n; if (bw < 1) bw = 1;
      int dw = bw;
      for (int i = 0; i < n; i++) {
          int16_t v = nh->bucket(i);
          if (v == 0) continue;
          // Clamp al range
          if (v < lo) v = lo;
          if (v > hi) v = hi;
          int bh = (int)((int32_t)(v - lo) * chartH / (hi - lo));
          if (bh > chartH) bh = chartH;
          if (bh < 0) bh = 0;
          if (bh > 0) c.fillRect(gx + i * bw, base - bh, dw, bh, DisplayDriver::LIGHT);
      }
      c.fillRect(gx, base + 1, sw, 1, DisplayDriver::LIGHT);

      // mean
      int32_t sum = 0;
      int cnt = 0;
      for (int i = 0; i < n; i++) {
          int16_t v = nh->bucket(i);
          if (v == 0) continue;
          sum += v;
          cnt++;
      }
      if (cnt > 0) {
          int16_t avg = (int16_t)(sum / cnt);
          if (avg < lo) avg = lo;
          if (avg > hi) avg = hi;
          int y = base - (int)((int32_t)(avg - lo) * chartH / (hi - lo));

          // dotted line: 3px on / 2px off
          int dotW = 2;

          for (int x = gx; x < gx + sw; x += dotW) {
              c.fillRect(x, y, dotW, 1,
                  ((x - gx) % (dotW * 2) == 0) ? DisplayDriver::LIGHT : DisplayDriver::DARK);
          }
      }

      char cap[32];
      snprintf(cap, sizeof(cap), "%d to %d dBm", lo, hi);
      c.drawText(fontCaption(), 3, h - capH, cap, DisplayDriver::LIGHT);
      return 1000;
  }   

  // ── RSSI / SNR ──
  if (idx == 4 || idx == 5) {
    const SignalHistory* sh = _app->signalHistoryPtr();
    if (!sh || !sh->primed()) {
      c.drawText(fontBody(), w/2, h/2, "No data", DisplayDriver::LIGHT, TextAlign::Center);
      return 1000;
    }
    int n = sh->bucketCount();
    int N = SignalHistory::N;
    int16_t lo = 0, hi = 0;
    bool first = true;
    for (int i = 0; i < n; i++) {
      int16_t v = (idx == 4) ? sh->rssi(i) : sh->snr(i);
      if (v == 0) continue;
      if (first) { lo = hi = v; first = false; }
      else { if (v < lo) lo = v; if (v > hi) hi = v; }
    }
    if (first) {
      c.drawText(fontBody(), w/2, h/2, "No data", DisplayDriver::LIGHT, TextAlign::Center);
      return 1000;
    }
    if (hi - lo < 1) hi = lo + 1;
    int bw = sw / N; if (bw < 1) bw = 1;
    int dw = bw;
    for (int i = 0; i < n; i++) {
      int16_t v = (idx == 4) ? sh->rssi(i) : sh->snr(i);
      if (v == 0) continue;
      int bh = (int)((int32_t)(v - lo) * chartH / (hi - lo));
      if (bh > chartH) bh = chartH;
      if (bh < 0) bh = 0;
      if (bh > 0) c.fillRect(gx + i * bw, base - bh, dw, bh, DisplayDriver::LIGHT);
    }
    c.fillRect(gx, base + 1, sw, 1, DisplayDriver::LIGHT);
    char cap[32];
    if (idx == 4)
      snprintf(cap, sizeof(cap), "%d to %d dBm", (int)lo, (int)hi);
    else
      snprintf(cap, sizeof(cap), "%.1f to %.1f dB", lo/10.0f, hi/10.0f);
    c.drawText(fontCaption(), 3, h - capH, cap, DisplayDriver::LIGHT);
    return 1000;
  }

  return 1000;
}

// ── Input ──
bool RadioApplet::onInput(InputEvent ev) {
  // Full-screen chart: Left/Right cicla tutti i 6 chart
  if (_chartIdx >= 0) {
    if (ev == InputEvent::Back) { _chartIdx = -1; return true; }
    if (ev == InputEvent::NavLeft || ev == InputEvent::NavRight) {
      int dir = (ev == InputEvent::NavRight) ? 1 : -1;
      _chartIdx = (_chartIdx + dir + 6) % 6;
      return true;
    }
    return true;
  }

  if (_tabs.onInput(ev)) { _tab = _tabs.selected(); return true; }

  switch (_tab) {
    case TAB_SIGNAL:
      if (_sigList.onInput(ev)) return true;
      if (ev == InputEvent::Select) {
        int s = _sigList.selected();
        if (s == 0) _chartIdx = 3;  // NF
        else if (s == 1) _chartIdx = 4;  // RSSI
        else if (s == 2) _chartIdx = 5;  // SNR
        return true;
      }
      return false;

    case TAB_AIRTIME:
      if (_confirmRow >= 0) {
        if (_confirm.onInput(ev)) {
          _confirmRow = -1;
          if (_confirm.result() == ConfirmResult::Confirmed) {
            _app->resetAirtimeTotals();
            if (_host) _host->postToast("Totals reset");
          }
        }
        return true;
      }
      if (_airList.onInput(ev)) return true;
      if (ev == InputEvent::Select) {
        int s = _airList.selected();
        if (s == 0) _chartIdx = 1;  // TX
        else if (s == 1) _chartIdx = 2;  // RX
        else if (s == 2 || s == 3) {
          _confirm.configure("Reset total?", 0);
          _confirmRow = s;
        }
        return true;
      }
      return false;

    case TAB_BATTERY:
      if (ev == InputEvent::Select) {
        _chartIdx = 0;  // Battery
        return true;
      }
      return false;

    case TAB_TRAFFIC:
      return false;
  }
  return false;
}

RadioApplet& radioApplet() {
  static RadioApplet a;
  return a;
}

MISHMESH_REGISTER_APPLET_ICON(&radioApplet(), Placement::UtilityMenu, "Radio", 2,
                              (uint16_t)Icon::Wifi);

}  // namespace mishmesh