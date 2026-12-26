// Just enough of Arduino and of the nRF52840 to run the sketch on a computer. Time passes only in delay().
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { LOW, HIGH, INPUT, OUTPUT, D0 = 0, D4 = 4, D6 = 6, D7 = 7 };
extern uint32_t fakeMs;
extern bool fakePin[32];     // what the sketch has put on each pin
extern bool fakeButton;      // held down now
extern bool fakeLatch;       // was down at some time
void fakeTime(uint32_t ms);  // the test's own events
inline uint32_t millis() { return fakeMs; }
inline void delay(uint32_t ms) {
  for (; ms; ms--) {
    fakeMs++;
    fakeTime(fakeMs);
  }
}
inline void pinMode(uint8_t, uint8_t) {}
inline void digitalWrite(uint8_t pin, uint8_t level) { fakePin[pin] = level; }
inline int digitalRead(uint8_t pin) { return pin == D0 && fakeButton ? LOW : HIGH; }

// The chip's own memory of a press
constexpr uint32_t g_ADigitalPinMap[] = {2, 3, 28, 29, 4, 5, 43, 44};
enum { NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_SENSE_LOW };
inline void nrf_gpio_cfg_sense_input(uint32_t, int, int) {}
inline bool nrf_gpio_pin_latch_get(uint32_t) { return fakeLatch || fakeButton; }
inline void nrf_gpio_pin_latch_clear(uint32_t) { fakeLatch = false; }

// The buzzer's timer: writes down each tone
extern char fakeTones[256];
enum { PWM_PRESCALER_PRESCALER_DIV_8 };
struct FakePwm {
  uint16_t top = 0;
  void setClockDiv(int) {}
  void setMaxValue(uint16_t t) { top = t; }
  void addPin(uint8_t) {}
  void removePin(uint8_t) {}
  void begin() {}
  void stop() {}
  void writePin(uint8_t, uint16_t, bool) {
    char one[8];
    snprintf(one, sizeof(one), "%d ", static_cast<int>(2000000 / top + 50) / 100);
    if (strlen(fakeTones) + 8 < sizeof(fakeTones)) strcat(fakeTones, one);
  }
};
extern FakePwm HwPWM2;
