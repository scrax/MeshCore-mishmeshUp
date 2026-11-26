#pragma once
#include <stdint.h>
#include <string.h>

namespace mishmesh {

// Fixed-size ring buffer for periodic sensor samples.
// T = sample type, N = capacity (power of 2 preferred for fast indexing).
// RAM: N * sizeof(T) + 16 bytes metadata. No dynamic allocation.
template <typename T, uint8_t N>
class RingHistory {
  T       _buf[N];
  uint8_t _count = 0;
  uint8_t _head  = 0;
  uint32_t _firstAt = 0;
  uint32_t _lastAt  = 0;

public:
  void push(T val, uint32_t nowMs) {
    _buf[_head] = val;
    if (_count < N) {
      if (_count == 0) _firstAt = nowMs;
      _count++;
    } else {
      _firstAt = nowMs;  // oldest sample overwritten
    }
    _head = (_head + 1) % N;
    _lastAt = nowMs;
  }

  uint8_t count() const { return _count; }
  bool    empty() const { return _count == 0; }
  uint32_t firstTime() const { return _firstAt; }
  uint32_t lastTime()  const { return _lastAt; }

  // Index 0 = oldest, N-1 = newest
  T at(uint8_t i) const {
    if (i >= _count) return T{};
    uint8_t idx = (_head - _count + i + N) % N;
    return _buf[idx];
  }

  T min() const {
    if (_count == 0) return T{};
    T m = _buf[(_head - 1 + N) % N];
    for (uint8_t i = 1; i < _count; i++) {
      T v = at(i);
      if (v < m) m = v;
    }
    return m;
  }

  T max() const {
    if (_count == 0) return T{};
    T m = _buf[(_head - 1 + N) % N];
    for (uint8_t i = 1; i < _count; i++) {
      T v = at(i);
      if (v > m) m = v;
    }
    return m;
  }

  // Integer average (works for both signed and unsigned)
  T avg() const {
    if (_count == 0) return T{};
    // Use int64_t to avoid overflow on uint32_t types
    int64_t sum = 0;
    for (uint8_t i = 0; i < _count; i++) sum += at(i);
    return (T)(sum / _count);
  }

  void clear() { _count = 0; _head = 0; _firstAt = _lastAt = 0; }
};

}  // namespace mishmesh   