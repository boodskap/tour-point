// Guard tour check-in point: press the button, hold up a card, and the home receiver or a LoRaWAN
// gateway knows that this card was here. It also tells when nobody came for too long.
// For a Seeed XIAO nRF52840 with a Wio-SX1262 radio and an RC522 card reader. Sleeping, radio,
// LoRaWAN and settings are in sensor_node.h, which every sensor product shares.
//
// It sends a card's number and never a name. A card's number can be copied, so this is a record of
// rounds and not a lock.
#include "sensor_node.h"

#include "card_reader.h"
#include "tour_logic.h"

constexpr uint8_t PIN_BUTTON = D0;     // the switch to GND, with 100 nF across it
constexpr uint8_t PIN_SIGNAL = D6;     // 470 ohm and a green LED to GND, and 470 ohm and a passive piezo buzzer to GND
constexpr uint8_t PIN_READER_CS = D7;  // the reader's other wires are shared with the radio

CardReader reader(PIN_READER_CS);
PressFinder finder(ONE_PRESS_MS);
Tour tour;

bool readerMissing = false;
bool missedTold = false, faultTold = false;  // as the receiver knows it
bool missedInReport = false, faultInReport = false;
uint32_t countInReport = 0;                  // the check-in that is in the report, 0 for none
uint32_t freshCount = 0, freshAt = 0;        // the check-in whose guard may still stand here, 0 for none
uint32_t lightSince = 0, lightForMs = 0;
uint16_t silentBefore = 0;                   // LoRaWAN: reports without a word from the network
bool askedNetwork = false;

// ---------- Light and sound ----------

void light(bool on) { digitalWrite(PIN_SIGNAL, on ? HIGH : LOW); }

// The light glows along with every tone. With the buzzer switched off only the light is left.
void beep(uint16_t hz, uint32_t ms) {
  if (!setting(sensorlink::kBuzzer)) {
    light(true);
    delay(ms);
    light(false);
    return;
  }
  const uint16_t top = 2000000UL / hz;
  HwPWM2.setClockDiv(PWM_PRESCALER_PRESCALER_DIV_8);  // 2 MHz
  HwPWM2.setMaxValue(top);
  HwPWM2.addPin(PIN_SIGNAL);
  HwPWM2.begin();
  HwPWM2.writePin(PIN_SIGNAL, top / 2, false);
  delay(ms);
  HwPWM2.stop();
  HwPWM2.removePin(PIN_SIGNAL);
  pinMode(PIN_SIGNAL, OUTPUT);
  light(false);
}

void signalReady() { beep(3000, 60); }  // hold up the card
void signalRead() { beep(4000, 150); }  // the card was read
void signalReceived() {                 // the receiver has it
  beep(3000, 120);
  beep(4000, 250);
  lightSince = millis();
  lightForMs = 3000;
  light(true);
}
void signalKept() {                     // no answer yet: it is kept and sent later
  beep(3000, 200);
  delay(150);
  beep(3000, 200);
}
void signalNotRead() {                  // nothing was noted: try again
  beep(1500, 700);
  for (int i = 0; i < 4; i++) {
    delay(80);
    light(true);
    delay(80);
    light(false);
  }
}

// ---------- What is kept when the unit starts again ----------

struct Saved {
  uint32_t version;
  uint32_t clean;      // 1: written just before a planned restart, so that the rest is still true
  uint32_t count;      // clean: the count. Otherwise a number that the count has not passed yet
  uint32_t sinceLast;  // ms
  uint32_t kept;
  struct {
    int32_t card;
    uint32_t count, age;  // ms
  } list[Tour::MOST_KEPT];
  uint32_t check;

  uint32_t sum() const {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(this);
    uint32_t s = 2166136261u;
    for (size_t i = 0; i < offsetof(Saved, check); i++) s = (s ^ p[i]) * 16777619u;
    return s;
  }
};
constexpr const char* TOUR_FILE = "/tour";
constexpr uint32_t COUNT_AHEAD = 16;  // one writing for so many check-ins, to spare the flash
bool stateLoaded = false;
uint32_t countCeiling = 0, lastCheckInAt = 0;

void saveState(bool clean) {
  static Saved s;
  memset(static_cast<void*>(&s), 0, sizeof(s));
  s.version = 1;
  s.clean = clean;
  s.count = clean ? tour.count() : tour.count() + COUNT_AHEAD;
  if (clean) {
    s.sinceLast = millis() - lastCheckInAt;
    s.kept = tour.kept();
    for (size_t i = 0; i < tour.kept(); i++) s.list[i] = {tour.kept(i).card, tour.kept(i).count, static_cast<uint32_t>(millis() - tour.kept(i).at)};
  }
  s.check = s.sum();
  if (writeFile(TOUR_FILE, &s, sizeof(s)) && !clean) countCeiling = s.count;
}

void loadState() {
  if (stateLoaded) return;
  stateLoaded = true;
  static Saved s;
  const uint32_t now = millis();
  lastCheckInAt = now;
  if (readFile(TOUR_FILE, &s, sizeof(s)) && s.version == 1 && s.check == s.sum()) {
    if (s.clean) lastCheckInAt = now - s.sinceLast;
    tour.begin(lastCheckInAt, s.count);
    if (s.clean) {
      for (uint32_t i = 0; i < s.kept && i < Tour::MOST_KEPT; i++) tour.putBack(s.list[i].card, s.list[i].count, now - s.list[i].age);
    }
  } else {
    tour.begin(now, 0);
  }
  saveState(false);  // from here on only the count is sure, whenever the battery is taken out
}

// ---------- A check-in ----------

// Waits for one card. The radio is quiet meanwhile, so the two never draw their current together.
bool readCard(CardId& card) {
  readerMissing = !reader.wake();
  if (readerMissing) return false;
  reader.field(true);
  light(true);
  const uint32_t start = millis();
  bool found = false;
  while (!found && millis() - start < CARD_WAIT_MS) {
    delay(40);
    found = reader.look(card);
  }
  reader.rest();
  light(false);
  return found;
}

void checkIn() {
  if (readBatteryMv() < BATTERY_STOP_MV) return signalNotRead();
  signalReady();
  CardId card;
  if (!readCard(card) || card.random()) {
    LOG(readerMissing ? "No card reader\n" : "No card, or one that changes its number\n");
    return signalNotRead();
  }
  const Tour::Result result = tour.checkIn(card.number(), millis(), SAME_CARD_MS);
  LOG("Card %ld\n", static_cast<long>(card.number()));
  if (result == Tour::kFull) return signalNotRead();
  signalRead();
  if (result == Tour::kAgain) return;
  freshCount = tour.count();
  freshAt = lastCheckInAt = millis();
  failuresInARow = 0;  // sent at once, however long the receiver was away
  if (tour.count() >= countCeiling) saveState(false);
}

// Whether the button was down at any time since the last call. The chip keeps this by itself, also
// while the radio is busy, and it costs no battery.
bool buttonLatched() {
  const uint32_t pin = g_ADigitalPinMap[PIN_BUTTON];
  const bool latched = nrf_gpio_pin_latch_get(pin);
  nrf_gpio_pin_latch_clear(pin);
  return latched;
}

void lookAtButton() {
  const bool latched = buttonLatched();
  const bool down = digitalRead(PIN_BUTTON) == LOW;
  if (!finder.look(latched, down, millis())) return;
  checkIn();
  buttonLatched();  // presses while it was already looking for a card are not new ones
}

// ---------- What sensor_node.h asks for ----------

void prepareSensor() {
  // The reader shares its wires with the radio, so it has to be quiet before the radio starts
  reader.release();
  digitalWrite(PIN_LORA_CS, HIGH);
  pinMode(PIN_LORA_CS, OUTPUT);
  digitalWrite(PIN_LORA_CS, HIGH);
  pinMode(PIN_SIGNAL, OUTPUT);
  light(false);
  SPI.begin();
  delay(20);
  readerMissing = !reader.wake();
  reader.rest();
  nrf_gpio_cfg_sense_input(g_ADigitalPinMap[PIN_BUTTON], NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_SENSE_LOW);
  delay(5);  // until the capacitor is charged
  buttonLatched();
}

void lookAtRound() {
  static int32_t roundMin = 0;
  const int32_t wanted = setting(sensorlink::kRoundMin);
  if (wanted != roundMin) tour.judgeAgain();
  roundMin = wanted;
  tour.tick(millis(), static_cast<uint32_t>(wanted) * 60000UL);
}

// Asked every SLEEP_STEP_MS while the unit sleeps.
bool reportNow() {
  loadState();
  lookAtButton();
  lookAtRound();
  if (lightForMs && millis() - lightSince >= lightForMs) {
    lightForMs = 0;
    light(false);
  }
  if (freshCount && millis() - freshAt >= TELL_KEPT_MS) {
    freshCount = 0;
    signalKept();
  }
  return tour.kept() > 0 || tour.missed() != missedTold || readerMissing != faultTold;
}

void measure(sensorlink::Report& report, float) {
  loadState();
  lookAtRound();
  if (tour.kept() == 0) {  // a guard at the button doesn't have to wait for this
    readerMissing = !reader.wake();
    reader.rest();
  }
  countInReport = 0;
  if (tour.kept() > 0) {
    // One check-in in each report, the oldest first
    const CheckIn& c = tour.kept(0);
    countInReport = c.count;
    report.values.add(sensorlink::kCheckedIn, 1);
    report.values.add(sensorlink::kCard, c.card);
    report.values.add(sensorlink::kCount, c.count);
    const uint32_t minutes = (millis() - c.at) / 60000UL;
    if (minutes > 0) report.values.add(sensorlink::kReadingAge, minutes);
  } else {
    report.values.add(sensorlink::kCheckedIn, 0);
    report.values.add(sensorlink::kCount, tour.count());
  }
  missedInReport = tour.missed();
  faultInReport = readerMissing;
  report.values.add(sensorlink::kRoundMissed, missedInReport);
  report.values.add(sensorlink::kSensorFault, faultInReport);
  // Over LoRaWAN a sent message says nothing about whether it arrived. So ask the network to answer
  // when it matters.
  askedNetwork = settings.link == kLorawan && countInReport;
  if (askedNetwork) {
    silentBefore = silentUplinks;
    silentUplinks = LINK_CHECK_EVERY;
  }
}

void reported(bool delivered) {
  bool heard = delivered;
  if (askedNetwork) {
    heard = delivered && silentUplinks == 1;  // sensor_node.h sets it to 1 when the network answered
    if (!heard) silentUplinks = silentBefore + 1;
    askedNetwork = false;
  }
  if (heard) {
    missedTold = missedInReport;
    faultTold = faultInReport;
    if (!countInReport) return;
    tour.delivered();
    if (countInReport != freshCount) return;
    freshCount = 0;
    LOG("Received\n");
    signalReceived();
  } else if (countInReport && freshCount) {  // also when an older one went first: the new one waits behind it
    freshCount = 0;
    LOG("Not received yet\n");
    signalKept();
  }
}

void beforeRestart() {
  if (stateLoaded) saveState(true);
}

void setup() { beginNode(); }
void loop() { runNode(); }
