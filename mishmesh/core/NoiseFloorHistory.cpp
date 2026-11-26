#include <mishmesh/core/NoiseFloorHistory.h>
#include <mishmesh/core/AppletStorage.h>
#include <string.h>

namespace mishmesh {

void NoiseFloorHistory::tick(uint32_t epochSecs, int16_t val) {
  uint32_t bucket = epochSecs / BUCKET_SECS;
  if (_count > 0 && bucket == _lastBucketSec) return;
  _buf[_head] = val;
  _head = (_head + 1) % N;
  if (_count < N) _count++;
  _lastBucketSec = bucket;
}

int16_t NoiseFloorHistory::bucket(int i) const {
  if (i < 0 || i >= _count) return 0;
  return _buf[(_head - _count + (uint16_t)i + N) % N];
}

int16_t NoiseFloorHistory::minVal() const {
  if (!_count) return 0;
  int16_t m = bucket(0);
  for (int i = 1; i < _count; i++) { int16_t v = bucket(i); if (v < m) m = v; }
  return m;
}

int16_t NoiseFloorHistory::maxVal() const {
  if (!_count) return 0;
  int16_t m = bucket(0);
  for (int i = 1; i < _count; i++) { int16_t v = bucket(i); if (v > m) m = v; }
  return m;
}

int16_t NoiseFloorHistory::avgVal() const {
  if (!_count) return 0;
  int32_t s = 0;
  for (int i = 0; i < _count; i++) s += bucket(i);
  return (int16_t)(s / _count);
}

void NoiseFloorHistory::save(AppletStorage* storage, const char* key) const {
  if (!storage) return;
  static uint8_t tmp[4 + N * 2];
  tmp[0] = _count & 0xFF;
  tmp[1] = (_count >> 8) & 0xFF;
  tmp[2] = _head & 0xFF;
  tmp[3] = (_head >> 8) & 0xFF;
  memcpy(&tmp[4], _buf, N * 2);
  storage->saveBlob(key, tmp, sizeof(tmp));
}

void NoiseFloorHistory::load(AppletStorage* storage, const char* key) {
  if (!storage) return;
  static uint8_t tmp[4 + N * 2];
  size_t n = storage->loadBlob(key, tmp, sizeof(tmp));
  if (n < 4) { clear(); return; }
  _count = (uint16_t)(tmp[0] | (tmp[1] << 8));
  _head  = (uint16_t)(tmp[2] | (tmp[3] << 8));
  if (_count > N) _count = N;
  memcpy(_buf, &tmp[4], N * 2);
  _lastBucketSec = 0;
}

void NoiseFloorHistory::clear() {
  memset(_buf, 0, sizeof(_buf));
  _head = 0; _count = 0; _lastBucketSec = 0;
}

NoiseFloorHistory& noiseFloorHistory() {
  static NoiseFloorHistory h;
  return h;
}

}  // namespace mishmesh