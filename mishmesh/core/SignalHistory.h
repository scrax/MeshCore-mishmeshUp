#pragma once
#include <stdint.h>

namespace mishmesh {

class AppletStorage;

// 24h signal quality at 5-min resolution.
// Each bucket stores the BEST (strongest) RSSI and SNR seen in that window.
// RSSI: higher dBm = stronger (e.g. -67 > -90).
// SNR:  stored ×10 for 1 decimal (e.g. 85 = 8.5 dB).
// RAM: 288 × (2 + 2) = 1152 B.
class SignalHistory {
public:
  static constexpr uint32_t BUCKET_SECS = 300;
  static constexpr int      N = (24 * 3600) / BUCKET_SECS;  // 288

  void tick(uint32_t epochSecs, int16_t rssiDbm, int16_t snrX10);

  bool primed() const { return _count > 0; }
  int  bucketCount() const { return _count; }
  int16_t rssi(int i) const;
  int16_t snr(int i) const;

  void save(AppletStorage* storage, const char* key) const;
  void load(AppletStorage* storage, const char* key);

private:
  int16_t  _rssi[N] = {};
  int16_t  _snr[N]  = {};
  uint16_t _head  = 0;
  uint16_t _count = 0;

  uint32_t _curBucket = 0;
  int16_t  _bestRssi  = 0;
  int16_t  _bestSnr   = 0;
  bool     _bucketActive = false;
};

SignalHistory& signalHistory();

}  // namespace mishmesh