#include <Arduino.h>
#include <mishmesh/applets/PositioningApplet.h>
#include <mishmesh/core/AppletRegistry.h>
#include <mishmesh/core/Canvas.h>
#include <mishmesh/core/Metrics.h>
#include <mishmesh/core/Geo.h>
#include <mishmesh/core/StrUtil.h>
#include <mishmesh/text/Fonts.h>
#include <mishmesh/applets/gps/NavTarget.h>
#include <mishmesh/applets/gps/NavigateApplet.h>
#include <mishmesh/applets/gps/TrailRecorder.h>
#include <mishmesh/applets/gps/LiveShare.h>
#include <mishmesh/applets/gps/GpsAlerts.h>
#include <mishmesh/applets/KeypadApplet.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace mishmesh {

// --- Action model for waypoint context menu ---
enum { ACT_NAVIGATE, ACT_RENAME, ACT_DELETE, ACT_COUNT };
static const char* const ACTION_LABELS[ACT_COUNT] = {"Navigate", "Rename", "Delete"};
static const StaticListModel& actionModel() {
  static const StaticListModel m(ACTION_LABELS, ACT_COUNT);
  return m;
}

// --- WptRows ---
int PositioningApplet::WptRows::count() const {
  return a->_orderN + 2;
}

const char* PositioningApplet::WptRows::label(int i) const {
  static Waypoint w;
  if (i == 0) return "+ Mark here";
  if (i == a->_orderN + 1) return "Nearby alert";
  if (i < 1 || i > a->_orderN || !a->_store.get(a->_order[i - 1], w)) return "";
  return w.name;
}

uint16_t PositioningApplet::WptRows::icon(int i) const {
  if (i == a->_orderN + 1) return (uint16_t)Icon::Bell;
  return (uint16_t)(i == 0 ? Icon::Plus : Icon::Gps);
}

const char* PositioningApplet::WptRows::value(int i) const {
  static Waypoint w;
  static char buf[12];
  if (i == a->_orderN + 1) return GpsAlerts::nearbyLabel(gpsAlerts().nearbyIndex());
  if (i < 1 || i > a->_orderN || !a->_havePos || !a->_store.get(a->_order[i - 1], w))
    return nullptr;
  geoFormatDistance(buf, sizeof(buf), geoDistanceKm(a->_lat, a->_lon, w.lat1e6, w.lon1e6));
  return buf;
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

// --- Lifecycle ---

void PositioningApplet::onStart(AppletContext& ctx) {
  _app  = ctx.app;
  _host = ctx.host;
  _svc  = ctx.messages;

  _tabs.clear();
  _tabs.addTab("GPS",   (uint16_t)Icon::Gps);
  _tabs.addTab("Wpts",  (uint16_t)Icon::Star);
  _tabs.addTab("Trail", (uint16_t)Icon::Hourglass);
  _tabs.addTab("Share", (uint16_t)Icon::Message);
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
  refreshPos();
  if (_tab == TAB_WAYPTS && !_acting && !_confirming) rebuild();
}

void PositioningApplet::refreshPos() {
  _havePos = _app && _app->gpsSupported() && _app->gpsEnabled() && _app->gpsHasFix() &&
             _app->gpsPosition1e6(_lat, _lon);
}

void PositioningApplet::rebuild() {
  _orderN = _store.count();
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
  int rowH = c.lineHeight(fontBody());
  char v[24];

  if (!_app || !_app->gpsSupported()) {
    c.drawText(fontBody(), w / 2, y + h / 2 - c.fontHeight(fontBody()) / 2,
               "GPS not available", DisplayDriver::LIGHT, TextAlign::Center);
    return 1000;
  }

  if (!_app->gpsEnabled()) {
    c.drawText(fontBody(), w / 2, y + h / 2 - c.fontHeight(fontBody()) / 2,
               "GPS is off", DisplayDriver::LIGHT, TextAlign::Center);
    c.drawText(fontCaption(), w / 2, y + h / 2 + rowH,
               "Select: turn on", DisplayDriver::LIGHT, TextAlign::Center);
    return 1000;
  }

  // Line 1: status (small, RIGHT)
  bool fix = _app->gpsHasFix();
  snprintf(v, sizeof(v), "%s Sats %d", fix ? "3D fix" : "Searching...",
           _app->gpsSatellites());
  c.drawText(fontCaption(), w, y, v, DisplayDriver::LIGHT, TextAlign::Right);
  y += c.lineHeight(fontCaption()) + 2;

  if (!fix) {
    c.drawText(fontBody(), w / 2, y + (h - c.lineHeight(fontCaption()) - 2) / 2,
               "Waiting for a fix...", DisplayDriver::LIGHT, TextAlign::Center);
    return 1000;
  }

  // Line 2: speed hero (left) + target (right, if active)
  float kmh = _app->gpsSpeedKmh();
  char spd[16];
  snprintf(spd, sizeof(spd), "%d", (int)(kmh + 0.5f));
  c.drawText(fontNum(), 3, y, spd, DisplayDriver::LIGHT);
  int nw = c.textWidth(fontNum(), spd);
  int nh = c.fontHeight(fontNum());
  c.drawText(fontBody(), 3 + nw + 2, y + nh - c.fontHeight(fontBody()), "km/h",
             DisplayDriver::LIGHT);

  auto& nav = navTarget();
  if (nav.active()) {
    float km = geoDistanceKm(_lat, _lon, nav.lat(), nav.lon());
    geoFormatDistance(v, sizeof(v), km);
    float brg = geoBearingDeg(_lat, _lon, nav.lat(), nav.lon());
    char rv[24];
    snprintf(rv, sizeof(rv), "%s Brg.: %3.0f ", v, brg);
    c.drawText(fontBody(), w - 3, y + nh - c.fontHeight(fontBody()), rv,
               DisplayDriver::LIGHT, TextAlign::Right);
  }
  y += nh + 2;

  // Line 3: coordinates (left)
  char coord[26];
  snprintf(coord, sizeof(coord), "Pos.: %.5f,%.5f", (double)_app->gpsLatitude(),
           (double)_app->gpsLongitude());
  c.drawTextEllipsized(fontBody(), 3, y, w - 6, coord, DisplayDriver::LIGHT);
  y += rowH;

  // Line 4: Alt (left) + HDG (right)
  snprintf(v, sizeof(v), "Alt.: %d m", (int)(_app->gpsAltitudeM() + 0.5f));
  c.drawText(fontBody(), 3, y, v, DisplayDriver::LIGHT);
  char hdg[20];
  if (kmh >= GEO_MIN_HEADING_KMH) {
    int heading = _app->gpsHeadingDeg();
    snprintf(hdg, sizeof(hdg), "Hdng: %03d %s ", heading, geoCompassPoint(heading));
  } else {
    snprintf(hdg, sizeof(hdg), "---");
  }
  c.drawText(fontBody(), w - 3, y, hdg, DisplayDriver::LIGHT, TextAlign::Right);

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
    _actions.draw(c, 0, y + rowH + 2, w, h - rowH - 2);
    if (_confirming) _confirm.draw(c, 0, y, w, h);
    return _actions.needsAnimation() ? ListMenu::TICK_MS : 1000;
  }
  _list.draw(c, 0, y, w, h);
  return _list.needsAnimation() ? ListMenu::TICK_MS : 1000;
}

int PositioningApplet::renderTrail(Canvas& c, int y, int h) {
  int w = c.width();
  int rowH = c.lineHeight(fontBody());
  char v[24];
  auto& tr = trailRecorder();

  // Line 1: State + START/STOP
  auto st = tr.state(*_app);
  const char* stateStr = "Idle";
  switch (st) {
    case TrailRecorder::State::Recording:    stateStr = "REC";     break;
    case TrailRecorder::State::PausedNoFix:  stateStr = "NoFix";   break;
    case TrailRecorder::State::PausedGpsOff: stateStr = "GPS off"; break;
    case TrailRecorder::State::Full:         stateStr = "Full";    break;
    default: break;
  }
  if (_trailSel == 0)
    c.fillRect(0, y - 1, w, rowH, DisplayDriver::LIGHT);
  auto ink1 = _trailSel == 0 ? DisplayDriver::DARK : DisplayDriver::LIGHT;
  c.drawText(fontBody(), 3, y, stateStr, ink1);
  c.drawText(fontBody(), w - 3, y, tr.recording() ? "STOP" : "START", ink1, TextAlign::Right);
  y += rowH;

  // Line 2: Points / capacity + %
  uint32_t cnt = tr.count();
  uint32_t cap = TrailRecorder::CAP;
  unsigned pct = cap ? (unsigned)((uint64_t)cnt * 100u / cap) : 0;
  snprintf(v, sizeof(v), "%u/%u", (unsigned)cnt, (unsigned)cap);
  c.drawText(fontBody(), 3, y, v, DisplayDriver::LIGHT);
  snprintf(v, sizeof(v), "%u%%", pct);
  c.drawText(fontBody(), w - 3, y, v, DisplayDriver::LIGHT, TextAlign::Right);
  y += rowH;

  // Line 3: Distance + duration
  snprintf(v, sizeof(v), "%.2f km", tr.lengthKm());
  c.drawText(fontBody(), 3, y, v, DisplayDriver::LIGHT);
  uint32_t durS = 0;
  if (tr.lastTime() > tr.firstTime())
    durS = tr.lastTime() - tr.firstTime();
  fmtDurLong(v, sizeof(v), durS);
  c.drawText(fontBody(), w - 3, y, v, DisplayDriver::LIGHT, TextAlign::Right);
  y += rowH;

  // Line 4: Clear Trail
  if (_trailSel == 1)
    c.fillRect(0, y - 1, w, rowH, DisplayDriver::LIGHT);
  auto ink4 = _trailSel == 1 ? DisplayDriver::DARK : DisplayDriver::LIGHT;
  c.drawText(fontBody(), 3, y, "Clear Trail", ink4);

  return tr.recording() ? 1000 : 2000;
}

int PositioningApplet::renderShare(Canvas& c, int y, int h) {
  int w = c.width();
  int rowH = c.lineHeight(fontBody());
  char v[24];
  auto& ls = liveShare();

  // Picking mode: conversation list
  if (_picking) {
    c.drawText(fontBody(), 2, y, "Share to...", DisplayDriver::LIGHT);
    _pick.draw(c, 0, y + rowH + 2, w, h - rowH - 2);
    return _pick.needsAnimation() ? ListMenu::TICK_MS : 1000;
  }

  // Line 1: Target
  if (_shareSel == 0)
    c.fillRect(0, y - 1, w, rowH, DisplayDriver::LIGHT);
  auto ink1 = _shareSel == 0 ? DisplayDriver::DARK : DisplayDriver::LIGHT;
  c.drawText(fontBody(), 3, y, "Target", ink1);
  if (ls.hasTarget())
    c.drawText(fontBody(), w - 3, y, ls.targetName(), ink1, TextAlign::Right);
  else
    c.drawText(fontCaption(), w - 3, y, "None", ink1, TextAlign::Right);
  y += rowH;

  // Line 2: Duration
  if (_shareSel == 1)
    c.fillRect(0, y - 1, w, rowH, DisplayDriver::LIGHT);
  auto ink2 = _shareSel == 1 ? DisplayDriver::DARK : DisplayDriver::LIGHT;
  c.drawText(fontBody(), 3, y, "Duration", ink2);
  if (ls.active()) {
    uint32_t dur = LiveShare::durationSecs(ls.durationIdx());
    if (dur == 0) snprintf(v, sizeof(v), "Always");
    else {
    uint32_t rem = ls.remainingSecs(millis());
    snprintf(v, sizeof(v), "%um%02us", (unsigned)(rem / 60), (unsigned)(rem % 60));     }
  } else {
    snprintf(v, sizeof(v), "%s", LiveShare::durationLabel(ls.durationIdx()));
  }
  c.drawText(fontBody(), w - 3, y, v, ink2, TextAlign::Right);
  y += rowH;

  // Line 3: Interval
  if (_shareSel == 2)
    c.fillRect(0, y - 1, w, rowH, DisplayDriver::LIGHT);
  auto ink3 = _shareSel == 2 ? DisplayDriver::DARK : DisplayDriver::LIGHT;
  c.drawText(fontBody(), 3, y, "Interval", ink3);
  c.drawText(fontBody(), w - 3, y, LiveShare::intervalLabel(ls.intervalIdx()), ink3, TextAlign::Right);
  y += rowH;

  // Line 4: Status
  if (_shareSel == 3)
    c.fillRect(0, y - 1, w, rowH, DisplayDriver::LIGHT);
  auto ink4 = _shareSel == 3 ? DisplayDriver::DARK : DisplayDriver::LIGHT;
  c.drawText(fontBody(), 3, y, "Status", ink4);
  c.drawText(fontBody(), w - 3, y, ls.active() ? "STOP" : "START", ink4, TextAlign::Right);

  return ls.active() ? 1000 : 2000;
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
      if (s == _orderN + 1) {
        gpsAlerts().setNearbyIndex((gpsAlerts().nearbyIndex() + 1) % GpsAlerts::OPTIONS);
        return true;
      }
      if (s >= 1 && s <= _orderN) {
        _sel = _order[s - 1];
        _acting = true;
        _actions.resetSelection();
      }
      return true;
    }
    return false;
  }

  // --- Trail tab ---
  if (_tab == TAB_TRAIL) {
    if (ev == InputEvent::NavUp)   { _trailSel = 0; return true; }
    if (ev == InputEvent::NavDown) { _trailSel = 1; return true; }
    if (ev == InputEvent::Select) {
      auto& tr = trailRecorder();
      if (_trailSel == 0) {
        if (tr.recording()) {
          tr.stop();
          if (_host) _host->postToast("Trail stopped");
        } else {
          tr.start();
          if (_host) _host->postToast("Trail started");
        }
      } else {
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

    // Picking mode: select a conversation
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

    // Navigate: Target(0), Duration(1), Interval(2), Status(3)
    if (ev == InputEvent::NavUp)   { _shareSel = (_shareSel + 3) % 4; return true; }
    if (ev == InputEvent::NavDown) { _shareSel = (_shareSel + 1) % 4; return true; }

    // Left/Right: cycle value on selected line (only when not active)
    if (!ls.active()) {
      if (ev == InputEvent::NavLeft || ev == InputEvent::NavRight) {
        if (_shareSel == 1) ls.cycleDuration();
        else if (_shareSel == 2) ls.cycleInterval();
        return true;
      }
    }

    // Select: action on selected line
    if (ev == InputEvent::Select) {
      switch (_shareSel) {
        case 0:
          // Target: open conversation picker
          if (ls.active()) {
            if (_host) _host->postToast("Stop sharing first");
          } else {
            _picking = true;
            _pick.resetSelection();
          }
          return true;
        case 1:
          if (!ls.active()) { ls.cycleDuration(); return true; }
          break;
        case 2:
          if (!ls.active()) { ls.cycleInterval(); return true; }
          break;
        case 3:
          if (ls.active()) {
            ls.stop();
            if (_host) _host->postToast("Share stopped");
          } else if (ls.hasTarget()) {
            if (!_app || !_app->gpsSupported()) {
              if (_host) _host->postToast("GPS not available");
            } else {
              if (!_app->gpsEnabled()) _app->setGpsEnabled(true);
              ls.start(millis());
              if (_host) _host->postToast("Share started");
            }
          } else {
            if (_host) _host->postToast("Pick a target");
          }
          return true;
      }
      return true;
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