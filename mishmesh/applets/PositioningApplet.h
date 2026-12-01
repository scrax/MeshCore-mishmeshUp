#pragma once

#include <mishmesh/core/Applet.h>
#include <mishmesh/core/AppletHost.h>
#include <mishmesh/core/Metrics.h>
#include <mishmesh/text/Fonts.h>
#include <mishmesh/widgets/TabBar.h>
#include <mishmesh/widgets/ListMenu.h>
#include <mishmesh/widgets/ConfirmDialog.h>
#include <mishmesh/applets/gps/WaypointStore.h>
#include <mishmesh/applets/gps/GpsAlerts.h>
#include <mishmesh/core/MessagesService.h>

namespace mishmesh {

class PositioningApplet : public Applet {
public:
  enum Tab { TAB_GPS, TAB_WAYPTS, TAB_TRAIL, TAB_SHARE, TAB_COUNT };

  class WptRows : public ListModel {
  public:
    PositioningApplet* a = nullptr;
    mutable char _buf[WaypointStore::CAPACITY][12];
    int count() const override;
    const char* label(int i) const override;
    uint16_t icon(int i) const override;
    const char* value(int i) const override;
  };

  class Convos : public ListModel {
  public:
    MessagesService* svc = nullptr;
    int count() const override;
    const char* label(int i) const override;
    uint16_t icon(int i) const override;
  };

  PositioningApplet() : Applet("Positioning") { _renameBuf[0] = 0; }

  void onStart(AppletContext& ctx) override;
  void onForeground() override;
  int  onRender(Canvas& c) override;
  bool onInput(InputEvent ev) override;

  static void onRenameDone(void* ctx, const char* text);

private:
  AppServices*     _app   = nullptr;
  AppletHost*      _host  = nullptr;
  MessagesService* _svc   = nullptr;
  TabBar           _tabs;
  Tab              _tab   = TAB_GPS;

  WaypointStore    _store;
  WptRows          _rows;
  ListMenu         _list;
  ListMenu         _actions;
  ConfirmDialog    _confirm;
  int              _order[WaypointStore::CAPACITY];
  int              _orderN     = 0;
  int              _sel        = -1;
  bool             _acting     = false;
  bool             _confirming = false;
  bool             _havePos    = false;
  int32_t          _lat = 0, _lon = 0;
  float            _altM = 0, _speedKmh = 0;
  int              _heading = 0;
  char             _renameBuf[WaypointStore::NAME_LEN + 1];
  int              _trailSel = 0;
 
  // Trail tab as scrollable list
  class TrailRows : public ListModel {
  public:
    PositioningApplet* a = nullptr;
    mutable char _buf[4][24];
    int count() const override;
    const char* label(int i) const override;
    uint16_t icon(int i) const override;
    const char* value(int i) const override;
  };
  TrailRows  _trailRows;
  ListMenu   _trailList;
  // Share tab as scrollable list
  class ShareRows : public ListModel {
  public:
    PositioningApplet* a = nullptr;
    mutable char _buf[4][24];
    int count() const override;
    const char* label(int i) const override;
    uint16_t icon(int i) const override;
    const char* value(int i) const override;
  };
  ShareRows  _shareRows;
  ListMenu   _shareList;

  int              _shareSel = 0;
  bool             _picking  = false;
  Convos           _convos;
  ListMenu         _pick;


  void refreshPos();
  void rebuild();
  void markHere();
  int  renderGPS(Canvas& c, int y, int h);
  int  renderWaypoints(Canvas& c, int y, int h);
  int  renderTrail(Canvas& c, int y, int h);
  int  renderShare(Canvas& c, int y, int h);
};

PositioningApplet& positioningApplet();

}  // namespace mishmesh