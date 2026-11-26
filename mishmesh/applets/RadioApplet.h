#pragma once

#include <mishmesh/core/Applet.h>
#include <mishmesh/widgets/TabBar.h>
#include <mishmesh/widgets/ListMenu.h>
#include <mishmesh/widgets/ConfirmDialog.h>
#include <mishmesh/core/AirtimeHistory.h>
#include <mishmesh/core/BatteryHistory.h>
#include <mishmesh/core/NoiseFloorHistory.h>
#include <mishmesh/core/SignalHistory.h>

namespace mishmesh {

class Canvas;

class RadioApplet : public Applet {
public:
  RadioApplet();

  void onStart(AppletContext& ctx) override;
  int  onRender(Canvas& c) override;
  bool onInput(InputEvent ev) override;

private:
  enum { TAB_BATTERY = 0, TAB_AIRTIME, TAB_SIGNAL, TAB_TRAFFIC, TAB_COUNT };

  class SigRows : public ListModel {
  public:
    RadioApplet* a = nullptr;
    int count() const override;
    const char* label(int i) const override;
    uint16_t icon(int i) const override;
    const char* value(int i) const override;
  };

  class AirRows : public ListModel {
  public:
    RadioApplet* a = nullptr;
    int count() const override;
    const char* label(int i) const override;
    uint16_t icon(int i) const override;
    const char* value(int i) const override;
  };

  int renderAirtime(Canvas& c, int y, int h);
  int renderSignal(Canvas& c, int y, int h);
  int renderBattery(Canvas& c, int y, int h);
  int renderTraffic(Canvas& c, int y, int h);
  int renderChartFullScreen(Canvas& c, int idx);

  AppServices* _app = nullptr;
  AppletHost*  _host = nullptr;
  TabBar       _tabs;
  int          _tab = 0;
  int _chartIdx = -1;   // -1 = not full-screen, 0-5 = what chart   

  SigRows  _sigRows;
  ListMenu _sigList;

  AirRows  _airRows;
  ListMenu _airList;

  ConfirmDialog _confirm;
  int _confirmRow = -1;
};

RadioApplet& radioApplet();

}  // namespace mishmesh