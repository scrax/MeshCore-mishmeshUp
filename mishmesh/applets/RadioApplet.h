#pragma once

#include <mishmesh/core/Applet.h>
#include <mishmesh/widgets/TabBar.h>
#include <mishmesh/widgets/ListMenu.h>
#include <mishmesh/widgets/ConfirmDialog.h>
#include <mishmesh/core/AirtimeHistory.h>
#include <mishmesh/core/BatteryHistory.h>
#include <mishmesh/core/NoiseFloorHistory.h>
#include <mishmesh/core/SignalHistory.h>
#include <mishmesh/core/ContactsService.h>
#include <mishmesh/sound/SoundEngine.h>

namespace mishmesh {

class Canvas;

class RadioApplet : public Applet {
public:
  RadioApplet();

  void onStart(AppletContext& ctx) override;
  int  onRender(Canvas& c) override;
  bool onInput(InputEvent ev) override;

private:
  enum { TAB_BATTERY = 0, TAB_AIRTIME, TAB_SIGNAL, TAB_TRAFFIC, TAB_SONAR, TAB_COUNT };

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

  // Sonar tab state
  ContactsService* _contacts = nullptr;
  sound::SoundEngine* _sound = nullptr;
  int  _sonarTarget = 0;          // 0=Auto, 1..N=repeater
  uint8_t _sonarPub[32] = {};
  uint32_t _sonarNextPing = 0;
  uint32_t _sonarDeadline = 0;
  uint32_t _sonarRingStart = 0;
  uint32_t _sonarPingCount = 0;
  uint32_t _sonarMissCount = 0;
  bool _sonarAwaiting = false;
  bool _sonarEchoed = false;
  bool _sonarLocked = false;
  int  _sonarConsecMiss = 0;
  int  _sonarAutoList[16] = {};
  int  _sonarAutoListN = 0;
  int  _sonarAutoTry = 0;
  bool _sonarAutoBuilt = false;
  bool _sonarSkip[16] = {};
  PingView _sonarLast = {};
  bool _sonarPicking = false;
  ListMenu _sonarPick;

  struct SonarRows : ListModel {
    RadioApplet* a;
    int count() const override;
    const char* label(int i) const override;
    uint16_t icon(int i) const override;
  } _sonarRows;

  int renderSonar(Canvas& c, int y, int h);
  void sonarPing();
  void sonarCheckReply();
  void sonarResolve(uint8_t* out) const;
  int  sonarRepeaterCount() const;
  bool sonarRepeaterAt(int i, ContactView& out) const;
  const char* sonarRepeaterName(int i) const;
  void sonarBuildAuto();
  void sonarAdvance();
};

RadioApplet& radioApplet();

}  // namespace mishmesh