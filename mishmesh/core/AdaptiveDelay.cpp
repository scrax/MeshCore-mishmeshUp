#include "AdaptiveDelay.h"
#include <math.h>

namespace mishmesh {

uint32_t AdaptiveDelay::noteReactive(uint32_t airtimeMs) {
  uint32_t backoff = (uint32_t)(airtimeMs * BACKOFF_MULT);
  if (backoff < 1) backoff = 1;
  uint32_t cap = MAX_REACTIVE_MS;
  uint32_t airCap = 12 * airtimeMs;
  if (airCap < cap) cap = airCap;
  if (_reactiveAccum + backoff > cap) {
    backoff = (cap > _reactiveAccum) ? cap - _reactiveAccum : 0;
  }
  _reactiveAccum += backoff;
  return backoff;
}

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

// SNR → contention window (Meshtastic/FieldMesh style)
// CW 3 = far/weak (relay early), CW 8 = near/strong (relay late)
static int snrToCw(float snrDb) {
  if (snrDb < -10) return 3;
  if (snrDb < -5)  return 4;
  if (snrDb < 0)   return 5;
  if (snrDb < 5)   return 6;
  if (snrDb < 10)  return 7;
  return 8;
}

uint32_t AdaptiveDelay::retransmitDelay(uint32_t airtimeMs, uint32_t rng, float snrDb, uint32_t nowMs, bool isCompanion) {
  _reactiveAccum = 0;

  // EMA window decay: update even with 0 dupes so it fades out
  if (_windowStart != 0 && nowMs - _windowStart >= WINDOW_MS) {
    float rate = (float)_dupeCount;
    _ema = ALPHA * rate + (1.0f - ALPHA) * _ema;
    _dupeCount = 0;
    _windowStart = nowMs;
  }

  float f = factor();

  int cw = snrToCw(snrDb);
  // CW3→0.25x, CW4→0.5x, CW5→1.0x, CW6→2.0x, CW7→4.0x, CW8→8.0x
  static const float snrMults[6] = {0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f};
  float snrMult = snrMults[cw - 3];

  uint32_t base = (uint32_t)(airtimeMs * f * snrMult);
  if (base < 1) base = 1;

  uint32_t maxJitter = 5 * base + 1;
  uint32_t cap = isCompanion ? MAX_JITTER_COMPANION : MAX_JITTER_REPEATER;
  uint32_t airCap = (isCompanion ? 3 : 6) * airtimeMs;
  if (airCap < cap) cap = airCap;
  if (maxJitter > cap) maxJitter = cap;
  return (rng % maxJitter);
}

AdaptiveDelay& adaptiveDelay() {
    static AdaptiveDelay instance;
    return instance;
}

}  // namespace mishmesh