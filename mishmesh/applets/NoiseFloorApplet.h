#pragma once

#include <mishmesh/core/Applet.h>
#include <mishmesh/widgets/TabBar.h>
#include <stdint.h>
#include <mishmesh/core/Metrics.h>

namespace mishmesh {

class Canvas;

class NoiseFloorApplet : public Applet {
public:
  NoiseFloorApplet();

  void onStart(AppletContext& ctx) override;
  int  onRender(Canvas& c) override;
  bool onInput(InputEvent ev) override;

  void sample(uint32_t now);

  static const int SAMPLES = 30;
  static const uint32_t SAMPLE_INTERVAL_MS = 2000;

private:
  AppServices* _app = nullptr;
  int16_t _samples[SAMPLES] = {};
  int _head = 0;
  int _count = 0;
  uint32_t _lastSampleAt = 0;
  bool _primed = false;

  TabBar _tabs;
  int    _tab = 0;
};

NoiseFloorApplet& noiseFloorApplet();

}  // namespace mishmesh   