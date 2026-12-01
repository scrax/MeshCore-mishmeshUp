#include <Arduino.h>
#include <mishmesh/applets/PositioningApplet.h>
#include <mishmesh/core/AppletRegistry.h>
#include <mishmesh/core/Canvas.h>
#include <mishmesh/core/Geo.h>
#include <mishmesh/core/StrUtil.h>
#include <mishmesh/text/Fonts.h>
#include <mishmesh/applets/gps/NavTarget.h>
#include <mishmesh/applets/gps/NavigateApplet.h>
#include <mishmesh/applets/gps/TrailRecorder.h>
#include <mishmesh/applets/gps/LiveShare.h>
#include <mishmesh/applets/gps/GpsAlerts.h>
#include <mishmesh/applets/KeypadApplet.h>
#include <stdio.h>
#ifdef GPS_SKYVIEW
#include <mishmesh/applets/gps/SkyView.h>
#endif

namespace mishmesh {

// --- Action model for waypoint context menu ---
enum { ACT_NAVIGATE, ACT_RENAME, ACT_DELETE, ACT_COUNT };
static const char* const ACTION_LABELS[ACT_COUNT] = {"Navigate", "Rename", "Delete"};
static const StaticListModel& actionModel() {
  static const StaticListModel m(ACTION_LABELS, ACT_COUNT);
  return m;
}

// --- Helpers ---
static void fmtDurLong(char* out, size_t cap, uint32_t secs) {
  uint32_t d = secs / 86400;
  uint32_t h = (secs % 86400) / 3600;
  uint32_t m = (secs % 3600) / 60;
  uint32_t s = secs % 60;
  if (d > 0)       snprintf(out, cap, "%ud %uh %um", (unsigned)d, (unsigned)h, (unsigned)m);
  else if (h > 0)  snprintf(out, cap, "%uh%02um", (unsigned)h, (unsigned)m);
  else if (m > 0)  snprintf(out, cap, "%um%02us", (unsigned)m, (unsigned)s);
  else             snprintf(out, cap, "%us", (unsigned)s);
}

// --- WptRows ---
int PositioningApplet::WptRows::count() const {
  return a->_orderN + 2;
}

const char* PositioningApplet::WptRows::label(int i) const {
  static Waypoint w;
  if (i == 0) return "+ Mark here";
  if (i == 1) return "Nearby alert";
  if (i < 2 || i > a->_orderN + 1 || !a->_store.get(a->_order[i - 2], w)) return "";
  return w.name;
}

uint16_t PositioningApplet::WptRows::icon(int i) const {
  if (i == 1) return (uint16_t)Icon::Bell;
  return (uint16_t)(i == 0 ? Icon::Plus : Icon::Gps);
}

const char* PositioningApplet::WptRows::value(int i) const {
  static Waypoint w;
  if (i == 1) return GpsAlerts::nearbyLabel(gpsAlerts().nearbyIndex());
  if (i < 2 || i > a->_orderN + 1 || !a->_havePos || !a->_store.get(a->_order[i - 2], w))
    return nullptr;
  geoFormatDistance(_buf[i - 2], sizeof(_buf[i - 2]),
                    geoDistanceKm(a->_lat, a->_lon, w.lat1e6, w.lon1e6));
  return _buf[i - 2];
}

// --- TrailRows ---
int PositioningApplet::TrailRows::count() const {
  return 4;
}

const char* PositioningApplet::TrailRows::label(int i) const {
  switch (i) {
    case 0: return "Recording";
    case 1: return "Clear Trail";
    case 2: return "Points";
    case 3: return "Distance";
  }
  return "";
}

uint16_t PositioningApplet::TrailRows::icon(int i) const {
  switch (i) {
    case 0: return (uint16_t)Icon::Hourglass;
    case 1: return (uint16_t)Icon::Backspace;
    case 2: return (uint16_t)Icon::Gps;
    case 3: return (uint16_t)Icon::Gps;
  }
  return 0;
}

const char* PositioningApplet::TrailRows::value(int i) const {
  auto& tr = trailRecorder();
  switch (i) {
    case 0:
      return tr.recording() ? "STOP" : "START";
    case 1:
      return "";
    case 2:
      snprintf(_buf[i], sizeof(_buf[i]), "%u/%u", (unsigned)tr.count(), (unsigned)TrailRecorder::CAP);
      return _buf[i];
    case 3:
      snprintf(_buf[i], sizeof(_buf[i]), "%.2f km", tr.lengthKm());
      return _buf[i];
  }
  return "";
}

// --- ShareRows ---
int PositioningApplet::ShareRows::count() const {
  return 4;
}

const char* PositioningApplet::ShareRows::label(int i) const {
  switch (i) {
    case 0: return "Status";
    case 1: return "Target";
    case 2: return "Duration";
    case 3: return "Interval";
  }
  return "";
}

uint16_t PositioningApplet::ShareRows::icon(int i) const {
  switch (i) {
    case 0: return (uint16_t)Icon::Hourglass;
    case 1: return (uint16_t)Icon::User;
    case 2: return (uint16_t)Icon::Clock;
    case 3: return (uint16_t)Icon::Clock;
  }
  return 0;
}

const char* PositioningApplet::ShareRows::value(int i) const {
  auto& ls = liveShare();
  switch (i) {
    case 0:
      return ls.active() ? "STOP" : "START";
    case 1:
      return ls.hasTarget() ? ls.targetName() : "None";
    case 2: {
      if (ls.active()) {
        uint32_t rem = ls.remainingSecs(millis());
        fmtDurLong(_buf[i], sizeof(_buf[i]), rem);
      } else {
        snprintf(_buf[i], sizeof(_buf[i]), "%s", LiveShare::durationLabel(ls.durationIdx()));
      }
      return _buf[i];
    }
    case 3:
      return LiveShare::intervalLabel(ls.intervalIdx());
  }
  return "";
}

// --- Convos (for Share target picker) ---
int PositioningApplet::Convos::count() const {
  return svc ? svc->convoCount() : 0;
}

const char* PositioningApplet::Convos::label(int i) const {
  static ConvoView v;
  return (svc && svc->getConvo(i, v)) ? v.name : "";
}

uint16_t PositioningApplet::Convos::icon(int i) const {
  ConvoView v;
  return (svc && svc->getConvo(i, v)) ? (uint16_t)(v.isChannel ? Icon::Users : Icon::User) : 0;
}

// --- Lifecycle ---

void PositioningApplet::onStart(AppletContext& ctx) {
  _app  = ctx.app;
  _host = ctx.host;
  _svc  = ctx.messages;

  _tabs.clear();
  _tabs.addTab("GPS",   (uint16_t)Icon::Gps);
  _tabs.addTab("Waypoints",  (uint16_t)Icon::Star);
  _tabs.addTab("Trail Rec.", (uint16_t)Icon::Hourglass);
  _tabs.addTab("Live Share", (uint16_t)Icon::Message);
  _tab = TAB_GPS;
  _tabs.setSelected(0);

  _sel = -1;
  _acting = false;
  _confirming = false;
  _trailSel = 0;
  _shareSel = 0;
  _picking = false;

  _store.begin(ctx.storage);
  _rows.a = this;
  refreshPos();
  rebuild();
  _trailRows.a = this;
  _trailList.setRowHeight(14);
  _trailList.setModel(&_trailRows);
  _trailList.resetSelection();
  _shareRows.a = this;
  _shareList.setRowHeight(14);
  _shareList.setModel(&_shareRows);
  _shareList.resetSelection();
  _list.setRowHeight(14);
  _list.setModel(&_rows);
  _list.resetSelection();
  _actions.setRowHeight(14);
  _actions.setModel(&actionModel());
  _actions.resetSelection();

  _convos.svc = _svc;
  _pick.setRowHeight(14);
  _pick.setModel(&_convos);
  _pick.setEmptyText("No conversations");
  _pick.resetSelection();
}

void PositioningApplet::onForeground() {
  if (_tab == TAB_WAYPTS && !_acting && !_confirming) rebuild();
}

void PositioningApplet::refreshPos() {
  _havePos = _app && _app->gpsSupported() && _app->gpsEnabled() && _app->gpsHasFix() &&
             _app->gpsPosition1e6(_lat, _lon);
}

void PositioningApplet::rebuild() {
  _orderN = _store.count();
  if (_orderN > WaypointStore::CAPACITY) _orderN = WaypointStore::CAPACITY;
  for (int i = 0; i < _orderN; i++)
    _order[i] = (uint8_t)(_havePos ? i : _orderN - 1 - i);
  if (!_havePos) return;
  float d[WaypointStore::CAPACITY];
  for (int i = 0; i < _orderN; i++) {
    Waypoint w; _store.get(i, w);
    d[i] = geoDistanceKm(_lat, _lon, w.lat1e6, w.lon1e6);
  }
  for (int i = 1; i < _orderN; i++) {
    uint8_t k = _order[i]; int j = i;
    while (j > 0 && d[_order[j - 1]] > d[k]) { _order[j] = _order[j - 1]; j--; }
    _order[j] = k;
  }
}

void PositioningApplet::markHere() {
  if (!_host) return;
  if (!_app || !_app->gpsSupported()) { _host->postToast("GPS not available"); return; }
  if (!_app->gpsEnabled())            { _host->postToast("GPS is off"); return; }
  int32_t lat, lon;
  if (!_app->gpsHasFix() || !_app->gpsPosition1e6(lat, lon)) { _host->postToast("No GPS fix"); return; }
  char name[WaypointStore::NAME_LEN + 1];
  _store.nextDefaultName(name, sizeof(name));
  if (_store.add(name, lat, lon, _app->epochSeconds()) < 0) { _host->postToast("Waypoints full"); return; }
  char msg[24];
  snprintf(msg, sizeof(msg), "Saved %s", name);
  _host->postToast(msg);
  refreshPos();
  rebuild();
}

void PositioningApplet::onRenameDone(void* ctx, const char* text) {
  PositioningApplet* a = static_cast<PositioningApplet*>(ctx);
  if (text && text[0]) a->_store.rename(a->_sel, text);
}

// --- Render ---

int PositioningApplet::onRender(Canvas& c) {
  int w = c.width(), h = c.height();
  bool hadPos = _havePos;
  refreshPos();
  if (hadPos != _havePos && _tab == TAB_WAYPTS && !_acting && !_confirming) rebuild();

  _tabs.setBattery(_app ? _app->batteryMillivolts() : 0);
  const int barH = barHeight(c, 13);
  _tabs.draw(c, 0, 0, w, barH);
  int bodyY = barH + 1;
  int bodyH = h - bodyY;

  switch (_tab) {
    case TAB_GPS:    return renderGPS(c, bodyY, bodyH);
    case TAB_WAYPTS: return renderWaypoints(c, bodyY, bodyH);
    case TAB_TRAIL:  return renderTrail(c, bodyY, bodyH);
    case TAB_SHARE:  return renderShare(c, bodyY, bodyH);
  }
  return 1000;
}

int PositioningApplet::renderGPS(Canvas& c, int y, int h) {
  int w = c.width();
  int cy = y;
  int rowH = c.lineHeight(fontBody());
  int capH = c.lineHeight(fontCaption());
  char v[24], buf[32];

  if (!_app || !_app->gpsSupported()) {
    c.drawText(fontBody(), w/2, y + h/2 - c.fontHeight(fontBody())/2,
               "GPS not available", DisplayDriver::LIGHT, TextAlign::Center);
    return 1000;
  }
  if (!_app->gpsEnabled()) {
    c.drawText(fontBody(), w/2, y + h/2 - c.fontHeight(fontBody())/2,
               "GPS is off", DisplayDriver::LIGHT, TextAlign::Center);
    c.drawText(fontCaption(), w/2, y + h/2 + rowH,
               "Select: turn on", DisplayDriver::LIGHT, TextAlign::Center);
    return 1000;
  }

  bool fix = _app->gpsHasFix();
  int bottom = y + h;

  // --- Row 1: Sats (caption, LEFT) + Lat/Lon (body, RIGHT) ---
#ifdef GPS_SKYVIEW
  auto* sky = (GpsSky*)_app->gpsSky();
  if (fix && sky)
    snprintf(buf, sizeof(buf), "SATS %d/%d", skyview::usedCount(*sky), sky->count);
  else
    snprintf(buf, sizeof(buf), "SATS %d", _app->gpsSatellites());
#else
  snprintf(buf, sizeof(buf), "SATS %d", _app->gpsSatellites());
#endif
  c.drawText(fontCaption(), 2, cy, buf, DisplayDriver::LIGHT);

  char coord[30];
  if (fix)
    snprintf(coord, sizeof(coord), "%.5f,%.5f",
             (double)_app->gpsLatitude(), (double)_app->gpsLongitude());
  else
    snprintf(coord, sizeof(coord), "--.----,--.----");
  c.drawText(fontBody(), w, cy, coord, DisplayDriver::LIGHT, TextAlign::Right);
  cy += rowH + 1;

  // --- Sky compass: fills remaining height, 1px margin, right-aligned ---
  int areaTop = cy;
  int areaH = bottom - areaTop;
  int skyR = (areaH - 2) / 2;
  if (skyR < 10) skyR = 10;
  int skyCx = w - skyR - 1;
  int skyCy = areaTop + areaH / 2;

#ifdef GPS_SKYVIEW
  if (sky) skyview::drawCompass(c, *sky, skyCx, skyCy, skyR);
#endif

  // --- Row 2: Speed (hero) or "Searching…" ---
  int heroH = c.fontHeight(fontNum());
  if (fix) {
    float kmh = _app->gpsSpeedKmh();
    char spd[8];
    snprintf(spd, sizeof(spd), "%d", (int)(kmh + 0.5f));
    c.drawText(fontNum(), 3, cy - 2, spd, DisplayDriver::LIGHT);
    int spdW = c.textWidth(fontNum(), spd);
    c.drawText(fontBody(), 3 + spdW + 2, cy + heroH - c.fontHeight(fontBody()) - 2,
               "km/h", DisplayDriver::LIGHT);
  } else {
    c.drawText(fontBody(), 3, cy + heroH/2 - c.fontHeight(fontBody())/2,
               "Searching…", DisplayDriver::LIGHT);
  }
  cy += heroH + 1;

  // --- Row 3: Altitude (body, left) ---
  if (fix)
    snprintf(buf, sizeof(buf), "ALTITUDE: %dm", (int)(_app->gpsAltitudeM() + 0.5f));
  else
    snprintf(buf, sizeof(buf), "NO FIX YET...");
  c.drawText(fontCaption(), 3, cy, buf, DisplayDriver::LIGHT);
  cy += capH + 2;

  // --- Row 4: Nav (body, left) ---
  auto& nav = navTarget();
  if (nav.active()) {
    float km = geoDistanceKm(_lat, _lon, nav.lat(), nav.lon());
    geoFormatDistance(v, sizeof(v), km);
    float brg = geoBearingDeg(_lat, _lon, nav.lat(), nav.lon());
    snprintf(buf, sizeof(buf), "DESTINATION:%s %3.0f°", v, brg);
    c.drawText(fontCaption(), 3, cy, buf, DisplayDriver::LIGHT);
    cy += capH + 2;
  }

  // --- Bottom row: HDOP + TTFF (caption, only when fix) ---
#ifdef GPS_SKYVIEW
  if (fix && sky) {
    if (sky->ttff_ms)
      snprintf(buf, sizeof(buf), "HDOP %.1f TTFF %lus",
               sky->hdop > 0 ? sky->hdop : 0,
               (unsigned long)(sky->ttff_ms / 1000));
    else if (sky->start_ms)
      snprintf(buf, sizeof(buf), "HDOP %.1f Wait %lus",
               sky->hdop > 0 ? sky->hdop : 0,
               (unsigned long)((millis() - sky->start_ms) / 1000));
    else
      snprintf(buf, sizeof(buf), "HDOP %.1f", sky->hdop > 0 ? sky->hdop : 0);
    c.drawText(fontCaption(), 3, cy, buf, DisplayDriver::LIGHT);
  }
#endif
  return 1000;
}

int PositioningApplet::renderWaypoints(Canvas& c, int y, int h) {
  int w = c.width();
  if (_acting) {
    Waypoint wp;
    char title[32] = "";
    if (_store.get(_sel, wp)) copyStr(title, sizeof(title), wp.name);
    const Font* body = fontBody();
    int rowH = c.lineHeight(body);
    c.drawTextEllipsized(body, 2, y, w - 4, title, DisplayDriver::LIGHT);
    int actionsH = h - rowH - 2;
    if (actionsH < 0) actionsH = 0;
    _actions.draw(c, 0, y + rowH + 2, w, actionsH);
    if (_confirming) _confirm.draw(c, 0, y, w, h);
    return _actions.needsAnimation() ? ListMenu::TICK_MS : 1000;
  }
  _list.draw(c, 0, y, w, h);
  return _list.needsAnimation() ? ListMenu::TICK_MS : 1000;
}

int PositioningApplet::renderTrail(Canvas& c, int y, int h) {
  _trailList.draw(c, 0, y, c.width(), h);
  return _trailList.needsAnimation() ? ListMenu::TICK_MS : 1000;
}

int PositioningApplet::renderShare(Canvas& c, int y, int h) {
  int w = c.width();
  if (_picking) {
    int titleH = c.lineHeight(fontBody());
    c.drawText(fontBody(), 2, y, "Share to...", DisplayDriver::LIGHT);
    int pickH = h - titleH - 2;
    if (pickH < 0) pickH = 0;
    _pick.draw(c, 0, y + titleH + 2, w, pickH);
    return _pick.needsAnimation() ? ListMenu::TICK_MS : 1000;
  }
  _shareList.draw(c, 0, y, w, h);
  return _shareList.needsAnimation() ? ListMenu::TICK_MS : 1000;
}

// --- Input ---

bool PositioningApplet::onInput(InputEvent ev) {
  // Confirm dialog takes priority — blocks TabBar from stealing Left/Right
  if (_tab == TAB_WAYPTS && _confirming) {
    if (_confirm.onInput(ev)) {
      ConfirmResult r = _confirm.result();
      if (r != ConfirmResult::None) {
        _confirming = false;
        if (r == ConfirmResult::Confirmed) {
          _store.remove(_sel);
          _acting = false; _sel = -1;
          refreshPos(); rebuild();
          _list.resetSelection();
          if (_host) _host->postToast("Waypoint deleted");
        }
      }
    }
    return true;
  }

  if (_tabs.onInput(ev)) { _tab = (Tab)_tabs.selected(); return true; }

  // --- Waypoints tab ---
  if (_tab == TAB_WAYPTS) {
    if (_acting) {
      if (ev == InputEvent::Back) { _acting = false; return true; }
      if (_actions.onInput(ev)) return true;
      if (ev == InputEvent::Select) {
        Waypoint wp;
        if (!_store.get(_sel, wp)) { _acting = false; return true; }
        switch (_actions.selected()) {
          case ACT_NAVIGATE:
            navigateApplet().setTarget(wp.name, wp.lat1e6, wp.lon1e6);
            if (_host) _host->push(&navigateApplet());
            return true;
          case ACT_RENAME:
            copyStr(_renameBuf, sizeof(_renameBuf), wp.name);
            keypadApplet().configure(_renameBuf, WaypointStore::NAME_LEN, "Rename",
                                     &PositioningApplet::onRenameDone, this);
            if (_host) _host->push(&keypadApplet());
            return true;
          case ACT_DELETE:
            _confirm.configure("Delete waypoint?", 0);
            _confirming = true;
            return true;
        }
        return true;
      }
      return false;
    }

    if (_list.onInput(ev)) return true;
    if (ev == InputEvent::Select) {
      int s = _list.selected();
      if (s == 0) { markHere(); return true; }
      if (s == 1) {
        gpsAlerts().setNearbyIndex((gpsAlerts().nearbyIndex() + 1) % GpsAlerts::OPTIONS);
        return true;
      }
      if (s >= 2 && s <= _orderN + 1) {
        _sel = _order[s - 2];
        _acting = true;
        _actions.resetSelection();
      }
      return true;
    }
    return false;
  }

  // --- Trail tab ---
  if (_tab == TAB_TRAIL) {
    if (_trailList.onInput(ev)) return true;
    if (ev == InputEvent::Select) {
      int s = _trailList.selected();
      auto& tr = trailRecorder();
      if (s == 0) {
        if (tr.recording()) {
          tr.stop();
          if (_host) _host->postToast("Trail stopped");
        } else {
          tr.start();
          if (_host) _host->postToast("Trail started");
        }
      } else if (s == 1) {
        tr.clear();
        if (_host) _host->postToast("Trail cleared");
      }
      return true;
    }
    return false;
  }

  // --- Share tab ---
  if (_tab == TAB_SHARE) {
    auto& ls = liveShare();

    if (_picking) {
      if (ev == InputEvent::Back) { _picking = false; return true; }
      if (_pick.onInput(ev)) return true;
      if (ev == InputEvent::Select && _svc) {
        ConvoView cv;
        if (_svc->getConvo(_pick.selected(), cv)) {
          ls.setTarget(cv.key, cv.name);
          if (_host) _host->postToast("Target set");
        }
        _picking = false;
      }
      return true;
    }

    if (_shareList.onInput(ev)) return true;
    if (ev == InputEvent::Select) {
      int s = _shareList.selected();
      switch (s) {
        case 0:  // Status: START/STOP
          if (ls.active()) {
            ls.stop();
            if (_host) _host->postToast("Share stopped");
          } else if (ls.hasTarget()) {
            if (!_app || !_app->gpsSupported()) {
              if (_host) _host->postToast("GPS not available");
            } else {
              if (!_app->gpsEnabled()) _app->setGpsEnabled(true);
              ls.start(0);
              if (_host) _host->postToast("Share started");
            }
          } else {
            if (_host) _host->postToast("Pick a target");
          }
          return true;
        case 1:  // Target: open picker
          if (ls.active()) {
            if (_host) _host->postToast("Stop sharing first");
          } else {
            _picking = true;
            _pick.resetSelection();
          }
          return true;
        case 2:  // Duration: cycle (only when not active)
          if (!ls.active()) ls.cycleDuration();
          return true;
        case 3:  // Interval: cycle (only when not active)
          if (!ls.active()) ls.cycleInterval();
          return true;
      }
      return true;
    }
    // Left/Right: cycle value on Duration/Interval
    if (!ls.active()) {
      int s = _shareList.selected();
      if (ev == InputEvent::NavLeft || ev == InputEvent::NavRight) {
        if (s == 2) ls.cycleDuration();
        else if (s == 3) ls.cycleInterval();
        return true;
      }
    }
    return false;
  }

  // --- GPS tab ---
  if (_tab == TAB_GPS) {
    if (ev == InputEvent::Select && _app && _app->gpsSupported()) {
      _app->setGpsEnabled(!_app->gpsEnabled());
      return true;
    }
    return false;
  }

  return false;   // Back bubbles → host pops
}

PositioningApplet& positioningApplet() {
  static PositioningApplet a;
  return a;
}

MISHMESH_REGISTER_APPLET_ICON(&positioningApplet(), Placement::AppMenu, "Positioning", 2,
                              (uint16_t)Icon::Gps);

}  // namespace mishmesh