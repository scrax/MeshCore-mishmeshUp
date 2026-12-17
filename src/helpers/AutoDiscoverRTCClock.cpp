#include "AutoDiscoverRTCClock.h"
#include "RTClib.h"

#ifdef ENABLE_RTC_DS3231
#include "RTClib.h"
static RTC_DS3231 rtc_3231;
static bool ds3231_success = false;
#define DS3231_ADDRESS   0x68
#endif

#ifdef ENABLE_RTC_RV3028
#include <Melopero_RV3028.h>
static Melopero_RV3028 rtc_rv3028;
static bool rv3028_success = false;
#define RV3028_ADDRESS   0x52
#endif

#ifdef ENABLE_RTC_PCF8563
#include "RTClib.h"
static RTC_PCF8563 rtc_8563;
static bool rtc_8563_success = false;
#define PCF8563_ADDRESS  0x51
#endif

#ifdef ENABLE_RTC_RX8130CE
#include "RTC_RX8130CE.h"
static RTC_RX8130CE rtc_8130;
static bool rtc_8130_success = false;
#define RX8130CE_ADDRESS 0x32
#endif

bool AutoDiscoverRTCClock::i2c_probe(TwoWire& wire, uint8_t addr) {
  wire.beginTransmission(addr);
  uint8_t error = wire.endTransmission();
  return (error == 0);
}

void AutoDiscoverRTCClock::begin(TwoWire& wire) {
#ifdef ENABLE_RTC_DS3231
  if (i2c_probe(wire, DS3231_ADDRESS)) {
    ds3231_success = rtc_3231.begin(&wire);
  }
#endif

#ifdef ENABLE_RTC_RV3028
  if (i2c_probe(wire, RV3028_ADDRESS)) {
    rtc_rv3028.initI2C(wire);
    rtc_rv3028.writeToRegister(0x35, 0x00);
    rtc_rv3028.writeToRegister(0x37, 0xB4);
    rtc_rv3028.set24HourMode();
    rv3028_success = true;
  }
#endif

#ifdef ENABLE_RTC_PCF8563
  if (i2c_probe(wire, PCF8563_ADDRESS)) {
    MESH_DEBUG_PRINTLN("PCF8563: Found");
    rtc_8563_success = rtc_8563.begin(&wire);
  }
#endif

#ifdef ENABLE_RTC_RX8130CE
  if (i2c_probe(wire, RX8130CE_ADDRESS)) {
    MESH_DEBUG_PRINTLN("RX8130CE: Found");
    rtc_8130.begin(&wire);
    rtc_8130_success = true;
    MESH_DEBUG_PRINTLN("RX8130CE: Initialized");
  }
#endif
}

uint32_t AutoDiscoverRTCClock::getCurrentTime() {
#ifdef ENABLE_RTC_DS3231
  if (ds3231_success) {
    return rtc_3231.now().unixtime();
  }
#endif

#ifdef ENABLE_RTC_RV3028
  if (rv3028_success) {
    return DateTime(
        rtc_rv3028.getYear(),
        rtc_rv3028.getMonth(),
        rtc_rv3028.getDate(),
        rtc_rv3028.getHour(),
        rtc_rv3028.getMinute(),
        rtc_rv3028.getSecond()
    ).unixtime();
  }
#endif

#ifdef ENABLE_RTC_PCF8563
  if (rtc_8563_success) {
    return rtc_8563.now().unixtime();
  }
#endif

#ifdef ENABLE_RTC_RX8130CE
  if (rtc_8130_success) {
    MESH_DEBUG_PRINTLN("RX8130CE: Reading time");
    return rtc_8130.now().unixtime();
  }
#endif

  return _fallback->getCurrentTime();
}

void AutoDiscoverRTCClock::setCurrentTime(uint32_t time) {
#ifdef ENABLE_RTC_DS3231
  if (ds3231_success) {
    rtc_3231.adjust(DateTime(time));
    return;
  }
#endif

#ifdef ENABLE_RTC_RV3028
  if (rv3028_success) {
    auto dt = DateTime(time);
    uint8_t weekday = (dt.day() + (uint16_t)((2.6 * dt.month()) - 0.2) - (2 * (dt.year() / 100)) + dt.year() + (uint16_t)(dt.year() / 4) + (uint16_t)(dt.year() / 400)) % 7;
    rtc_rv3028.setTime(dt.year(), dt.month(), weekday, dt.day(), dt.hour(), dt.minute(), dt.second());
    return;
  }
#endif

#ifdef ENABLE_RTC_PCF8563
  if (rtc_8563_success) {
    rtc_8563.adjust(DateTime(time));
    return;
  }
#endif

#ifdef ENABLE_RTC_RX8130CE
  if (rtc_8130_success) {
    MESH_DEBUG_PRINTLN("RX8130CE: Setting time");
    rtc_8130.adjust(DateTime(time));
    return;
  }
#endif

  _fallback->setCurrentTime(time);
}