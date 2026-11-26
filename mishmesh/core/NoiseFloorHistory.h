#pragma once
#include <stdint.h>

namespace mishmesh {

class AppletStorage;

// 24h noise floor at 5-min resolution: 288 samples × int16_t = 576 B RAM.
// Sampled in UITask::loop() (background, screen-independent), persisted via
// AppletStorage across reboots. Same pattern as BatteryHistory.
class NoiseFloorHistory {
public:
  static constexpr uint32_t BUCKET_SECS = 60;   // 5 min
  static constexpr int      N = (24 * 3600) / BUCKET_SECS;  // 288

  void tick(uint32_t epochSecs, int16_t val);
  bool primed() const { return _count > 0; }
  int  bucketCount() const { return _count; }
  int16_t bucket(int i) const;
  int16_t minVal() const;
  int16_t maxVal() const;
  int16_t avgVal() const;
  void save(AppletStorage* storage, const char* key) const;
  void load(AppletStorage* storage, const char* key);
  void clear();
private:
  int16_t  _buf[N] = {};
  uint16_t _head  = 0;
  uint16_t _count = 0;
  uint32_t _lastBucketSec = 0;   // epoch of last written bucket (dedup)
};

NoiseFloorHistory& noiseFloorHistory();

}  // namespace mishmesh   