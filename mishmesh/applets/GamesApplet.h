#pragma once

#include <mishmesh/core/Applet.h>
#include <mishmesh/core/AppletRegistry.h>
#include <mishmesh/widgets/TabBar.h>
#include <mishmesh/widgets/ListMenu.h>

namespace mishmesh {

class Canvas;
class AppletHost;

class GamesApplet : public Applet, public ListModel {
public:
  GamesApplet();

  void onStart(AppletContext& ctx) override;
  int  onRender(Canvas& c) override;
  bool onInput(InputEvent ev) override;

  int count() const override { return _count; }
  const char* label(int i) const override { return _entries[i]->label; }
  uint16_t icon(int i) const override { return _entries[i]->icon; }
  bool isRadio(int) const override { return false; }

private:
  static const int MAX_ENTRIES = 8;
  const AppletRegistration* _entries[MAX_ENTRIES];
  int _count = 0;
  ListMenu _list;
  AppletHost* _host = nullptr;
  AppServices* _app = nullptr;
  TabBar _tabs;
  int _tab = 0;
};

GamesApplet& gamesApplet();

}  // namespace mishmesh   