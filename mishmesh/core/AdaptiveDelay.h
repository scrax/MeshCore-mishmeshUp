#pragma once
#include <stdint.h>

namespace mishmesh {

// Self-tuning retransmit delay (ZephCore ADR 0007, strati 1+2).
// Replaces fixed tx_delay_factor with observed dupe contention.
class AdaptiveDelay {
public:
  // Call when a dupe of a pending retransmit is received during the wait.
  // Returns additional backoff in ms to extend the timer.
  uint32_t noteReactive(uint32_t airtimeMs);

  // Call when you hear a dupe of a packet you already forwarded.
  void noteDupe(uint32_t nowMs);

  // Returns the jitter delay for a retransmit.
  // snrDb: received SNR in dB (negative = weak/far, positive = strong/near).
  // nowMs: current time in ms (used for EMA window decay).
  uint32_t retransmitDelay(uint32_t airtimeMs, uint32_t rng, float snrDb, uint32_t nowMs, bool isCompanion = false);

  // Diagnostics (for CLI "get txdelay")
  float    ema() const { return _ema; }
  float    factor() const;
  uint16_t currentWindowDupes() const { return _dupeCount; }

  void reset() { _ema = 0; _dupeCount = 0; _windowStart = 0; _reactiveAccum = 0; }

private:
  uint32_t _windowStart = 0;
  uint16_t _dupeCount = 0;
  float    _ema = 0.0f;
  uint32_t _reactiveAccum = 0;

  static constexpr float    ALPHA = 0.3f;
  static constexpr float    BACKOFF_MULT = 0.2f;
  static const uint32_t WINDOW_MS = 10000;
  static const uint32_t MAX_JITTER_REPEATER = 2000;
  static const uint32_t MAX_JITTER_COMPANION = 1000;
  static const uint32_t MAX_REACTIVE_MS = 2000;
};

AdaptiveDelay& adaptiveDelay();

}  // namespace mishmesh