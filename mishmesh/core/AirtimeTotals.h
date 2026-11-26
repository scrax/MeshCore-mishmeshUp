#pragma once
#include <stdint.h>

namespace mishmesh {

class AppletStorage;

// Persisted cumulative airtime (survives reboots).
// Saved every 60s to flash. RAM: 8 bytes.
class AirtimeTotals {
public:
  uint32_t txMs = 0;
  uint32_t rxMs = 0;

  void save(AppletStorage* s, const char* key) const;
  void load(AppletStorage* s, const char* key);
  void reset();
};

AirtimeTotals& airtimeTotals();

}  // namespace mishmesh