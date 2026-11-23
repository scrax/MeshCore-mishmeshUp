#pragma once
#include <stdint.h>

namespace mishmesh {

// Self-tuning retransmit delay (ZephCore ADR 0007, strati 1+2).
// Replaces fixed tx_delay_factor with observed dupe contention.
class AdaptiveDelay {
public:
  // Call when you hear a dupe of a packet you already forwarded.
  void noteDupe(uint32_t nowMs);

  // Returns the jitter delay for a retransmit.
  uint32_t retransmitDelay(uint32_t airtimeMs, uint32_t rng, bool isCompanion = false);

  // Diagnostics (for CLI "get txdelay")
  float    ema() const { return _ema; }
  float    factor() const;
  uint16_t currentWindowDupes() const { return _dupeCount; }

  void reset() { _ema = 0; _dupeCount = 0; _windowStart = 0; }

private:
  uint32_t _windowStart = 0;
  uint16_t _dupeCount = 0;
  float    _ema = 0.0f;

  static constexpr float    ALPHA = 0.3f;
  static const uint32_t WINDOW_MS = 10000;
  static const uint32_t MAX_JITTER_REPEATER = 2000;
  static const uint32_t MAX_JITTER_COMPANION = 1000;
};

AdaptiveDelay& adaptiveDelay();

}  // namespace mishmesh   