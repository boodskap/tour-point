// Stands in for the shared sensor_node.h: settings, a flash with one file, and no radio.
#pragma once
#include <vector>

#include "Arduino.h"
#include "SPI.h"
#include "config.h"
#include "sensor_link.h"

#define LOG(...) do {} while (0)
constexpr uint8_t PIN_LORA_CS = D4;
constexpr uint16_t LINK_CHECK_EVERY = 24;
enum Link : uint8_t { kHomeReceiver = 0, kLorawan = 1 };
struct FakeSettings {
  uint8_t link = kHomeReceiver;
  sensorlink::Items<sensorlink::kMaxSettings> product;
};
extern FakeSettings settings;
extern uint16_t silentUplinks, failuresInARow, fakeBatteryMv;
extern std::vector<uint8_t> fakeFile;
extern int fakeWrites;

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);
void beforeRestart();

inline int32_t setting(uint8_t code) { return settings.product.get(code, 0); }
inline uint16_t readBatteryMv() { return fakeBatteryMv; }
inline bool readFile(const char*, void* data, size_t size) {
  if (fakeFile.size() != size) return false;
  memcpy(data, fakeFile.data(), size);
  return true;
}
inline bool writeFile(const char*, const void* data, size_t size) {
  fakeFile.assign(static_cast<const uint8_t*>(data), static_cast<const uint8_t*>(data) + size);
  fakeWrites++;
  return true;
}
inline void beginNode() {
  prepareSensor();
  for (const sensorlink::Item& i : PRODUCT_SETTINGS) settings.product.add(i.code, i.value);
}
inline void runNode() {}
