#include <mishmesh/core/SignalHistory.h>
#include <mishmesh/core/AppletStorage.h>
#include <string.h>

namespace mishmesh {

void SignalHistory::tick(uint32_t epochSecs, int16_t rssiDbm, int16_t snrX10) {
  uint32_t b = epochSecs / BUCKET_SECS;

  if (!_bucketActive) {
    // First tick: start accumulating
    _curBucket = b;
    _bestRssi = rssiDbm;
    _bestSnr  = snrX10;
    _bucketActive = true;
    return;
  }

  if (b == _curBucket) {
    // Same bucket: keep the best (highest = strongest)
    if (rssiDbm > _bestRssi) _bestRssi = rssiDbm;
    if (snrX10  > _bestSnr)  _bestSnr  = snrX10;
    return;
  }

  // New bucket: flush previous best to the ring
  _rssi[_head] = _bestRssi;
  _snr[_head]  = _bestSnr;
  _head = (_head + 1) % N;
  if (_count < N) _count++;

  // Start new bucket
  _curBucket = b;
  _bestRssi  = rssiDbm;
  _bestSnr   = snrX10;
}

int16_t SignalHistory::rssi(int i) const {
  if (i < 0 || i >= _count) return 0;
  return _rssi[(_head - _count + (uint16_t)i + N) % N];
}

int16_t SignalHistory::snr(int i) const {
  if (i < 0 || i >= _count) return 0;
  return _snr[(_head - _count + (uint16_t)i + N) % N];
}

void SignalHistory::save(AppletStorage* storage, const char* key) const {
  if (!storage) return;
  // Format: count(2) + head(2) + rssi[N*2] + snr[N*2] = 4 + 1152 = 1156 B
  static uint8_t tmp[4 + N * 4];
  tmp[0] = _count & 0xFF;
  tmp[1] = (_count >> 8) & 0xFF;
  tmp[2] = _head & 0xFF;
  tmp[3] = (_head >> 8) & 0xFF;
  memcpy(&tmp[4], _rssi, N * 2);
  memcpy(&tmp[4 + N * 2], _snr, N * 2);
  storage->saveBlob(key, tmp, sizeof(tmp));
}

void SignalHistory::load(AppletStorage* storage, const char* key) {
  if (!storage) return;
  static uint8_t tmp[4 + N * 4];
  size_t n = storage->loadBlob(key, tmp, sizeof(tmp));
  if (n < 4) return;
  _count = (uint16_t)(tmp[0] | (tmp[1] << 8));
  _head  = (uint16_t)(tmp[2] | (tmp[3] << 8));
  if (_count > N) _count = N;
  memcpy(_rssi, &tmp[4], N * 2);
  memcpy(_snr,  &tmp[4 + N * 2], N * 2);
  _bucketActive = false;  // will re-accumulate from next tick
}

SignalHistory& signalHistory() {
  static SignalHistory h;
  return h;
}

}  // namespace mishmesh