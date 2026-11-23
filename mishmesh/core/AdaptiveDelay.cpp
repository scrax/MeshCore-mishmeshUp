#include <mishmesh/core/AdaptiveDelay.h>
#include <math.h>

namespace mishmesh {

void AdaptiveDelay::noteDupe(uint32_t nowMs) {
  if (_windowStart == 0) _windowStart = nowMs;
  if (nowMs - _windowStart >= WINDOW_MS) {
    float rate = (float)_dupeCount;
    _ema = ALPHA * rate + (1.0f - ALPHA) * _ema;
    _dupeCount = 0;
    _windowStart = nowMs;
  }
  if (_dupeCount < 0xFFFF) _dupeCount++;
}

float AdaptiveDelay::factor() const {
  if (_ema < 0.5f) return 0.05f;
  float f = sqrtf(_ema / 15.0f);
  return f > 1.0f ? 1.0f : f;
}

uint32_t AdaptiveDelay::retransmitDelay(uint32_t airtimeMs, uint32_t rng, bool isCompanion) {
  float f = factor();
  uint32_t base = (uint32_t)(airtimeMs * f);
  if (base < 1) base = 1;

  uint32_t maxJitter = 5 * base + 1;
  uint32_t cap = isCompanion ? MAX_JITTER_COMPANION : MAX_JITTER_REPEATER;
  uint32_t airCap = (isCompanion ? 3 : 6) * airtimeMs;
  if (airCap < cap) cap = airCap;
  if (maxJitter > cap) maxJitter = cap;
  return (rng % maxJitter);
}

AdaptiveDelay& adaptiveDelay() {
  static AdaptiveDelay s;
  return s;
}

}  // namespace mishmesh   