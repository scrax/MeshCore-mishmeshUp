#include <mishmesh/core/AirtimeTotals.h>
#include <mishmesh/core/AppletStorage.h>
#include <string.h>

namespace mishmesh {

void AirtimeTotals::save(AppletStorage* s, const char* key) const {
  if (!s) return;
  uint8_t buf[8];
  buf[0] = txMs & 0xFF;
  buf[1] = (txMs >> 8) & 0xFF;
  buf[2] = (txMs >> 16) & 0xFF;
  buf[3] = (txMs >> 24) & 0xFF;
  buf[4] = rxMs & 0xFF;
  buf[5] = (rxMs >> 8) & 0xFF;
  buf[6] = (rxMs >> 16) & 0xFF;
  buf[7] = (rxMs >> 24) & 0xFF;
  s->save(key, buf, 8);
}

void AirtimeTotals::load(AppletStorage* s, const char* key) {
  if (!s) return;
  uint8_t buf[8] = {};
  uint8_t n = s->load(key, buf, 8);
  if (n < 8) { txMs = 0; rxMs = 0; return; }
  txMs = (uint32_t)buf[0] | ((uint32_t)buf[1] << 8) |
         ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 24);
  rxMs = (uint32_t)buf[4] | ((uint32_t)buf[5] << 8) |
         ((uint32_t)buf[6] << 16) | ((uint32_t)buf[7] << 24);
}

void AirtimeTotals::reset() { txMs = 0; rxMs = 0; }

AirtimeTotals& airtimeTotals() {
  static AirtimeTotals t;
  return t;
}

}  // namespace mishmesh