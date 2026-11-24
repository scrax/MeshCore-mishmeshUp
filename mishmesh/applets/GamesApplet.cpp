#include <mishmesh/applets/GamesApplet.h>
#include <mishmesh/core/AppletHost.h>
#include <mishmesh/core/Canvas.h>
#include <mishmesh/core/Metrics.h>
#include <mishmesh/text/Fonts.h>

namespace mishmesh {

GamesApplet::GamesApplet() : Applet("Games") {}

void GamesApplet::onStart(AppletContext& ctx) {
  _host = ctx.host;
  _app = ctx.app;
  _count = 0;
  for (const AppletRegistration* r = registeredApplets(); r; r = r->next) {
    if (r->placement != Placement::GamesMenu || _count >= MAX_ENTRIES) continue;
    int i = _count++;
    while (i > 0 && _entries[i - 1]->order > r->order) {
      _entries[i] = _entries[i - 1];
      i--;
    }
    _entries[i] = r;
  }
  _list.setRowHeight(14);
  _list.setModel(this);
  _list.resetSelection();
  _tabs.clear();
  _tabs.addTab("Games", (uint16_t)Icon::Radio);
  _tabs.setSelected(0);
}

int GamesApplet::onRender(Canvas& c) {
  int w = c.width(), h = c.height();
  _tabs.setBattery(_app ? _app->batteryMillivolts() : 0);
  const int barH = barHeight(c, 13);
  _tabs.draw(c, 0, 0, w, barH);
  int bodyY = barH + 1;
  int bodyH = h - bodyY;
  _list.draw(c, 0, bodyY, w, bodyH);
  return _list.needsAnimation() ? ListMenu::TICK_MS : 500;
}

bool GamesApplet::onInput(InputEvent ev) {
  if (_tabs.onInput(ev)) { _tab = _tabs.selected(); return true; }
  if (_list.onInput(ev)) return true;
  if (ev == InputEvent::Select && _count > 0 && _host) {
    _host->push(_entries[_list.selected()]->applet);
    return true;
  }
  return false;
}

GamesApplet& gamesApplet() {
  static GamesApplet s;
  return s;
}

MISHMESH_REGISTER_APPLET_ICON(&gamesApplet(), Placement::AppMenu, "Games", 3,
                              (uint16_t)Icon::Tomato);

}  // namespace mishmesh   