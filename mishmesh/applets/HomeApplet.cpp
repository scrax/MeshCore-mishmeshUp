#include <mishmesh/core/Applet.h>
#if MISHMESH_GPS_NAV
#include <mishmesh/applets/gps/LiveShare.h>
#include <mishmesh/applets/gps/NavTarget.h>
#endif
#include <mishmesh/applets/HomeApplet.h>
#include <mishmesh/applets/PositioningApplet.h>
#include <mishmesh/core/AppletHost.h>
#include <mishmesh/core/AppletRegistry.h>
#include <mishmesh/core/Canvas.h>
#include <mishmesh/core/Metrics.h>
#include <mishmesh/core/ClockService.h>
#include <mishmesh/core/MessagesService.h>
#include <mishmesh/core/TimeFormat.h>
#include <mishmesh/core/UiPrefs.h>
#include <mishmesh/core/Geo.h>   
#include <mishmesh/sound/SoundEngine.h>
#include <mishmesh/text/Fonts.h>
#include <stdio.h>
#include <string.h>
namespace mishmesh {

#if MISHMESH_GPS_NAV
// Map pin, 12x12 row-major MSB-first (Adafruit drawBitmap order), sized like the
// icon-font glyphs it sits beside. A bitmap rather than a new Icons16 glyph so the
// shared icon font - and with it the e-ink build - stays untouched.
static const uint8_t LIVE_SHARE_PIN[] = {
  0x0F, 0x00, 0x1F, 0x80, 0x39, 0xC0, 0x30, 0xC0, 0x30, 0xC0, 0x39, 0xC0,
  0x1F, 0x80, 0x1F, 0x80, 0x0F, 0x00, 0x06, 0x00, 0x06, 0x00, 0x00, 0x00,
};
#endif

static const int BAR_H = 12;
static const int MARGIN = 4;

// The hint bar is the recessive tier on a 64px panel, but caption type is too
// faint to read on a larger one - promote it where there is room to spare.
static const Font* hintFont(const Canvas& c) { return tierFont(c); }

void HomeApplet::hintLabel(const char* label, char out[5]) {
  int n = 0;
  if (label) for (; label[n] && n < 3; n++) out[n] = label[n];
  out[n] = 0;
}

void HomeApplet::onStart(AppletContext& ctx) {
  _host = ctx.host;
  _app = ctx.app;
  _msgs = ctx.messages;
  _sound = ctx.sound;
  _drawer.bind(ctx);
}

// Small solid arrows for the hint bar (caption-font scale).
static void triLeft(Canvas& c, int x, int y) {
  c.fillRect(x, y + 2, 1, 1, DisplayDriver::LIGHT);
  c.fillRect(x + 1, y + 1, 1, 3, DisplayDriver::LIGHT);
  c.fillRect(x + 2, y, 1, 5, DisplayDriver::LIGHT);
}
static void triRight(Canvas& c, int x, int y) {
  c.fillRect(x, y, 1, 5, DisplayDriver::LIGHT);
  c.fillRect(x + 1, y + 1, 1, 3, DisplayDriver::LIGHT);
  c.fillRect(x + 2, y + 2, 1, 1, DisplayDriver::LIGHT);
}
static void triDown(Canvas& c, int x, int y) {
  c.fillRect(x, y + 1, 5, 1, DisplayDriver::LIGHT);
  c.fillRect(x + 1, y + 2, 3, 1, DisplayDriver::LIGHT);
  c.fillRect(x + 2, y + 3, 1, 1, DisplayDriver::LIGHT);
}
static void triUp(Canvas& c, int x, int y) {
  c.fillRect(x + 2, y, 1, 1, DisplayDriver::LIGHT);
  c.fillRect(x + 1, y + 1, 3, 1, DisplayDriver::LIGHT);
  c.fillRect(x, y + 2, 5, 1, DisplayDriver::LIGHT);
}  
  int HomeApplet::onRender(Canvas& c) {
  int w = c.width();
  int h = c.height();

  // --- top bar: name left, exceptional-state icons + battery right ---
  c.fillRect(0, BAR_H, w, 1, DisplayDriver::LIGHT);
  _batt.setMillivolts(_app ? _app->batteryMillivolts() : 0);
  int xr = w;
  // The bar occupies y [0, BAR_H) of the root canvas, so draw on c directly -
  // region() returns a temporary, which can't bind to the Canvas& parameter.
  xr -= _batt.drawRightAligned(c, xr, BAR_H - 1) + 3;
  if (_sound && _sound->volume() == sound::VolumeLevel::Mute) {
    xr -= 12;
    c.drawGlyph(iconFont(), xr, 0, (uint16_t)Icon::VolumeMute, DisplayDriver::LIGHT);
    xr -= 3;
  }
  if (_app && _app->gpsEnabled()) {
    xr -= 12;
    if (_app->gpsHasFix()) {   // inverted chip = has a fix (searching = outline)
      c.fillRect(xr - 1, 0, 14, BAR_H - 2, DisplayDriver::LIGHT);
      c.drawGlyph(iconFont(), xr, 0, (uint16_t)Icon::Gps, DisplayDriver::DARK);
    } else {
      c.drawGlyph(iconFont(), xr, 0, (uint16_t)Icon::Gps, DisplayDriver::LIGHT);
    }
    xr -= 3;
  }
#if MISHMESH_GPS_NAV
  if (liveShare().active()) {   // sharing our position into a chat
    xr -= 12;
    c.drawXbm(xr, 0, LIVE_SHARE_PIN, 12, 12, DisplayDriver::LIGHT);
    xr -= 3;
  }
#endif
  if (_app && _app->bleEnabled()) {
    xr -= 12;
    if (_app->bleConnected()) {   // inverted chip = client attached
      c.fillRect(xr - 1, 0, 14, BAR_H - 2, DisplayDriver::LIGHT);
      c.drawGlyph(iconFont(), xr, 0, (uint16_t)Icon::Bluetooth, DisplayDriver::DARK);
    } else {
      c.drawGlyph(iconFont(), xr, 0, (uint16_t)Icon::Bluetooth, DisplayDriver::LIGHT);
    }
    xr -= 3;
  }
  if (_app && _app->repeaterMode()) {
    xr -= 12;
    c.drawGlyph(iconFont(), xr, 0, (uint16_t)Icon::Radio, DisplayDriver::LIGHT);
    xr -= 3;
  }
  // Clock-engine indicators: armed alarm, pending timer, pomodoro session,
  // running stopwatch.
  if (clockService().alarmEnabled()) {
    xr -= 12;
    c.drawGlyph(iconFont(), xr, 0, (uint16_t)Icon::AlarmClock, DisplayDriver::LIGHT);
    xr -= 3;
  }
  if (clockService().tmRunning() || clockService().tmPaused()) {
    xr -= 12;
    c.drawGlyph(iconFont(), xr, 0, (uint16_t)Icon::Hourglass, DisplayDriver::LIGHT);
    xr -= 3;
  }
  if (clockService().pmActive()) {
    xr -= 12;
    c.drawGlyph(iconFont(), xr, 0, (uint16_t)Icon::Tomato, DisplayDriver::LIGHT);
    xr -= 3;
  }
  if (clockService().swRunning()) {
    xr -= 12;
    c.drawGlyph(iconFont(), xr, 0, (uint16_t)Icon::Clock, DisplayDriver::LIGHT);
    xr -= 3;
  }
  int ty = (BAR_H - 1 - c.fontHeight(fontBody())) / 2;
  if (ty < 0) ty = 0;
  if (xr - 4 > 0)
    c.drawTextEllipsized(fontBody(), 2, ty, xr - 4,
                         _app ? _app->nodeName() : "", DisplayDriver::LIGHT);

  // --- date / clock / unread, left-aligned ---
  uint32_t t = _app ? _app->epochSeconds() : 0;
  int16_t off = _app ? _app->tzOffsetMinutes() : 0;
  LocalTime lt = applyTz(t, off);

  // Date ABOVE the clock to free the right side for the nav arrow.
  int cy = BAR_H + 4;
  if (t) {
    char date[24];
    DateFormat df = _app ? (DateFormat)_app->dateFormat() : DateFormat::DMY;
    formatShortDate(date, sizeof(date), lt, df);
    c.drawText(fontBody(), MARGIN, cy, date, DisplayDriver::LIGHT);
    cy += c.fontHeight(fontBody()) + 2;
  }

  // Nav arrow state (computed before clock to reserve space).
  bool navActive = false;
  float navDeg = 0;
#if MISHMESH_GPS_NAV
  if (navTarget().active() && _app && _app->gpsHasFix()) {
    int32_t lat, lon;
    if (_app->gpsPosition1e6(lat, lon)) {
      float bearing = geoBearingDeg(lat, lon, navTarget().lat(), navTarget().lon());
      float heading = (float)_app->gpsHeadingDeg();
      navDeg = (_app->gpsSpeedKmh() >= GEO_MIN_HEADING_KMH)
                 ? geoRelativeAngle(bearing, heading) : bearing;
      navActive = true;
    }
  }
#endif
  const int arrowReserve = navActive ? 28 : 0;

  char clock[12];
  formatClock(clock, sizeof(clock), lt, _app ? _app->timeFormat12h() : false);
  char* suffix = strchr(clock, ' ');
  if (suffix) *suffix++ = 0;

  const int numAvail = w - 2 * MARGIN - arrowReserve
      - (suffix ? c.textWidth(fontBody(), suffix) + 3 : 0);
  const int numScale = c.fitScale(fontNum(), clock, numAvail, numScaleCap(c));
  const int numH = c.fontHeightScaled(fontNum(), numScale);
  c.drawTextScaled(fontNum(), MARGIN, cy, clock, DisplayDriver::LIGHT, numScale);
  if (suffix) {
    int sx = MARGIN + c.textWidthScaled(fontNum(), clock, numScale) + 3;
    int sy = cy + numH - c.fontHeight(fontBody());
    c.drawText(fontBody(), sx, sy, suffix, DisplayDriver::LIGHT);
  }
  cy += numH + 2;

  if (_msgs && _msgs->totalNotifyUnread()) {
    char b[8];
    snprintf(b, sizeof(b), "%u", _msgs->totalNotifyUnread());
    int uy = cy;
    int hintY = h - c.fontHeight(hintFont(c)) - 1;
    if (uy + 13 <= hintY) {
      c.drawGlyph(iconFont(), MARGIN, uy, (uint16_t)Icon::Mail, DisplayDriver::LIGHT);
      c.drawText(fontBody(), MARGIN + 16, uy + 2, b, DisplayDriver::LIGHT);
    }
  }

  // --- Nav arrow (right side, vertically centered) ---
#if MISHMESH_GPS_NAV
  if (navActive) {
    int contentTop = BAR_H + 4;
    int contentBot = h - c.fontHeight(hintFont(c)) - 2;
    c.drawArrow(w - MARGIN - 12, (contentTop + contentBot) / 2, 12, navDeg);
  }
#endif
  // --- hint bar: <Left ⌃Up .App ⌄Tgl Right> ---
  {
    const Font* f = hintFont(c);
    char l4[4] = {0}, r4[4] = {0}, u4[4] = {0};
    const AppletRegistration* lr = uiPrefs().quickAction(UiPrefs::SLOT_LEFT);
    const AppletRegistration* rr = uiPrefs().quickAction(UiPrefs::SLOT_RIGHT);
    const AppletRegistration* ur = uiPrefs().quickAction(UiPrefs::SLOT_UP);
    if (lr) hintLabel(lr->label, l4);
    if (rr) hintLabel(rr->label, r4);
    if (ur) hintLabel(ur->label, u4);
    // measure the run: [<l4] [⌃u4] [#app] [⌄Tgl] [r4>]
    const int GLYPH = 5, PAD = 2;
    int GAP = 8;
    int wl = lr ? 3 + PAD + c.textWidth(f, l4) : 0;
    int wu = ur ? GLYPH + PAD + c.textWidth(f, u4) : 0;
    int wa = _menu ? 3 + PAD + c.textWidth(f, "App") : 0;
    int wt = GLYPH + PAD + c.textWidth(f, "Tgl");
    int wr = rr ? c.textWidth(f, r4) + PAD + 3 : 0;
    int total = wl + wu + wa + wt + wr;
    int gaps = (lr ? 1 : 0) + (ur ? 1 : 0) + (_menu ? 1 : 0) + (rr ? 1 : 0);
    if (gaps > 0 && total + gaps * GAP > w) {
      GAP = (w - total) / gaps;
      if (GAP < 2) GAP = 2;
    }
    total += gaps * GAP;
    int x = (w - total) / 2;
    if (x < 0) x = 0;
    const int fh = c.fontHeight(f);
    int y = h - fh - 1;
    const int gy = y + (fh - 5) / 2;
    const int sy = y + (fh - 3) / 2;
    if (lr) {
      triLeft(c, x, gy);
      c.drawText(f, x + 3 + PAD, y, l4, DisplayDriver::LIGHT);
      x += wl + GAP;
    }
    if (ur) {
      triUp(c, x, gy);
      c.drawText(f, x + GLYPH + PAD, y, u4, DisplayDriver::LIGHT);
      x += wu + GAP;
    }
    if (_menu) {
      c.fillRect(x, sy, 3, 3, DisplayDriver::LIGHT);
      c.drawText(f, x + 3 + PAD, y, "App", DisplayDriver::LIGHT);
      x += wa + GAP;
    }
    triDown(c, x, gy);
    c.drawText(f, x + GLYPH + PAD, y, "Tgl", DisplayDriver::LIGHT);
    x += wt;
    if (rr) {
      x += GAP;
      c.drawText(f, x, y, r4, DisplayDriver::LIGHT);
      triRight(c, x + c.textWidth(f, r4) + PAD, gy);
    }
  }

  int delay = 1000;
  if (_drawer.isOpen()) {
    _drawer.draw(c);
    delay = _drawer.animating() ? 33 : 500;
  }

  if (_sleepArmed) {
    const uint32_t elapsed = c.now() - _lastBackMs;
    const uint32_t window = lockTapWindow();
    if (elapsed >= window) {
      _sleepArmed = false;
      _backTaps = 0;
      if (_host) _host->requestSleep();
    } else {
      const int remaining = (int)(window - elapsed);
      if (remaining < delay) delay = remaining;
    }
  }
  return delay;
}

bool HomeApplet::onInput(InputEvent ev) {
  if (_drawer.isOpen()) return _drawer.onInput(ev);

  // Back sleeps the device; three in quick succession lock it instead. Both have
  // to wait out the tap window before acting - see _sleepArmed.
  if (ev == InputEvent::Back) {
    uint32_t now = _host ? _host->nowMs() : 0;
    if (_backTaps > 0 && now - _lastBackMs > lockTapWindow()) _backTaps = 0;
    _backTaps++;
    _lastBackMs = now;
    _sleepArmed = true;
    if (_backTaps >= 3 && _lock && _host) {
      _backTaps = 0;
      _sleepArmed = false;
      _host->push(_lock);
    }
    return true;
  }
  _backTaps = 0;   // any other input breaks the triple-Back sequence
  _sleepArmed = false;

  switch (ev) {
    case InputEvent::Select:
      if (_menu && _host) { _host->push(_menu); return true; }
      return false;
    case InputEvent::NavUp: {
      const AppletRegistration* ur = uiPrefs().quickAction(UiPrefs::SLOT_UP);
      if (ur && _host) { _host->push(ur->applet); return true; }
      return false;
    }
    case InputEvent::NavDown:
      _drawer.open();
      return true;
    case InputEvent::NavLeft:
    case InputEvent::NavRight: {
      const AppletRegistration* r = uiPrefs().quickAction(
          ev == InputEvent::NavLeft ? UiPrefs::SLOT_LEFT : UiPrefs::SLOT_RIGHT);
      if (r && _host) { _host->push(r->applet); return true; }
      return false;
    }
    default:
      return false;
  }   
}
}    // namespace mishmesh
