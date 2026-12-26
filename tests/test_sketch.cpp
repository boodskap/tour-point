// Runs the sketch itself against a pretend card reader and cards. Runs on a computer: tests/run.sh
#include <cstdio>
#include <string>

#include "tour_point.ino"

uint32_t fakeMs = 4294000000u;  // the clock starts again a quarter of an hour after the start, to test that too
bool fakePin[32] = {}, fakeButton = false, fakeLatch = false;
char fakeTones[256] = "";
FakePwm HwPWM2;
FakeSpi SPI;
FakeReader fakeReader;
FakeSettings settings;
uint16_t silentUplinks = 0, failuresInARow = 0, fakeBatteryMv = 4000;
std::vector<uint8_t> fakeFile;
int fakeWrites = 0;

// Written another way than the sketch's own, so that a mistake in one shows
uint16_t testCrc(const std::vector<uint8_t>& d) {
  uint16_t crc = 0x6363;
  for (uint8_t b : d)
    for (int i = 0; i < 8; i++, b >>= 1) crc = (crc ^ b) & 1 ? crc >> 1 ^ 0x8408 : crc >> 1;
  return crc;
}

static uint32_t cardComesAt = 0;
static FakeCard* comingCard = nullptr;
void fakeTime(uint32_t now) {
  if (fakeReader.there && fakeReader.field()) fakeReader.fieldMs++;
  if (comingCard && now == cardComesAt) fakeReader.card = comingCard;
}

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static bool receiverThere = true, networkAnswers = true;
static sensorlink::Report last;
static std::vector<sensorlink::Report> arrived;
static uint32_t roundAt = 0;
static int rounds = 0;
static int32_t get(uint8_t code) { return last.values.get(code, -1); }

static void round() {
  last = sensorlink::Report();
  last.batteryMv = fakeBatteryMv;
  measure(last, 25);
  CHECK(!fakeReader.there || fakeReader.asleep());  // never awake while the radio works
  delay(300);
  if (settings.link == kLorawan) {
    // As in the shared file: the network's answer sets this to 1, silence counts up
    if (silentUplinks % LINK_CHECK_EVERY == 0 && networkAnswers && receiverThere) silentUplinks = 1;
    else silentUplinks++;
    if (receiverThere) arrived.push_back(last);
    reported(true);
  } else {
    if (receiverThere) arrived.push_back(last);
    failuresInARow = receiverThere ? 0 : failuresInARow + 1;
    reported(receiverThere);
  }
  roundAt = millis();
  rounds++;
}
// Waits as sensor_node.h does, with its pause between early reports
static void wait(uint32_t ms) {
  const uint32_t start = millis();
  while (millis() - start < ms) {
    const uint32_t pause = failuresInARow < 3 ? 5000 : failuresInARow < 10 ? 60000 : 600000;
    if ((reportNow() && millis() - roundAt >= pause) || millis() - roundAt >= static_cast<uint32_t>(setting(sensorlink::kPeriodS)) * 1000) round();
    delay(SLEEP_STEP_MS);
  }
}
// A short press between two looks, and a card that comes `after` ms later and is then taken away
static std::string press(FakeCard* card, uint32_t after = 700, uint32_t listen = 12000) {
  fakeTones[0] = 0;
  fakeLatch = true;
  comingCard = card;
  cardComesAt = millis() + after;
  if (after == 0) fakeReader.card = card;
  wait(listen);
  fakeReader.card = comingCard = nullptr;
  if (card) card->awake = false, card->level = 0;
  return fakeTones;
}
static void powerCut(bool planned) {
  if (planned) beforeRestart();
  tour = Tour();
  stateLoaded = false;
  countCeiling = 0;
  freshCount = 0;
  missedTold = faultTold = false;
  finder = PressFinder(ONE_PRESS_MS);
}

int main() {
  using namespace sensorlink;
  fakeReader.reset();
  setup();
  CHECK(fakeReader.asleep() && !readerMissing);
  // Known check values: ISO 14443-3 gives A0 1E for 00 00, and the usual HALT command is 50 00 57 CD
  const uint8_t halt[] = {0x50, 0x00}, zeros[] = {0, 0};
  CHECK(CardReader::crcA(halt, 2) == 0xCD57 && CardReader::crcA(zeros, 2) == 0x1EA0);

  roundAt = millis();
  round();
  CHECK(get(kCheckedIn) == 0 && get(kCount) == 0 && get(kRoundMissed) == 0 && get(kSensorFault) == 0);
  CHECK(last.values.list[0].code == kCheckedIn && !last.values.find(kCard));
  const size_t fieldBefore = fakeReader.fieldMs;
  wait(3601000);
  CHECK(rounds == 2 && fakeReader.fieldMs == fieldBefore);  // nothing happens by itself

  // Three guards, with the three lengths of card number
  FakeCard anna{{0xDE, 0xAD, 0xBE, 0xEF}}, bala{{0x04, 0xA2, 0x3B, 0x1A, 0x2C, 0x5E, 0x80}}, chitra{{0x04, 1, 2, 3, 4, 5, 6, 0x07, 0x08, 0x09}};
  CHECK(press(&anna) == "30 40 30 40 ");  // ready, read, and received
  CHECK(arrived.back().values.get(kCard, 0) == 0xADBEEF && arrived.back().values.get(kCheckedIn, 0) == 1);
  CHECK(arrived.back().values.get(kCount, 0) == 1 && !arrived.back().values.find(kReadingAge));
  CHECK(tour.kept() == 0 && fakeReader.asleep());
  press(&bala);
  CHECK(arrived.back().values.get(kCard, 0) == 0x2C5E80 && arrived.back().values.get(kCount, 0) == 2);
  press(&chitra, 0);  // the card is there before the button is pressed
  CHECK(arrived.back().values.get(kCard, 0) == 0x070809 && arrived.back().values.get(kCount, 0) == 3);
  // The next usual report says that nobody has just checked in
  wait(3600000);
  CHECK(get(kCheckedIn) == 0 && get(kCount) == 3 && !last.values.find(kCard));

  // Not read: no card, one that makes up its number, two at once, a disturbed one, and one that comes too late
  size_t before = arrived.size();
  FakeCard phone{{0x08, 0x12, 0x34, 0x56}}, bad{{1, 2, 3, 4}};
  bad.broken = true;
  CHECK(press(nullptr) == "30 15 ");
  CHECK(press(&phone) == "30 15 ");
  fakeReader.twoCards = true;
  CHECK(press(&anna) == "30 15 ");
  fakeReader.twoCards = false;
  CHECK(press(&bad) == "30 15 ");
  CHECK(press(&anna, 9500, 9000) == "30 15 ");
  CHECK(arrived.size() == before && tour.count() == 3);

  // The same card twice within a minute is one check-in. Later it is a new one
  wait(100000);
  before = arrived.size();
  press(&anna);
  CHECK(press(&anna) == "30 40 ");
  CHECK(tour.count() == 4 && arrived.size() == before + 1);
  wait(61000);
  press(&anna);
  CHECK(tour.count() == 5);

  // Holding the button down is one press
  fakeButton = true;
  const std::string tones = press(&bala, 700, 60000);
  fakeButton = false;
  CHECK(tones == "30 40 30 40 " && tour.count() == 6);

  // The receiver is away: the guard is told so once, and later it gets every check-in in order, with its age
  wait(100000);
  receiverThere = false;
  before = arrived.size();
  CHECK(press(&anna, 700, 20000) == "30 40 30 30 ");
  wait(1200000);
  CHECK(press(&bala, 700, 20000) == "30 40 30 30 ");
  CHECK(tour.kept() == 2 && arrived.size() == before);
  wait(1800000);
  receiverThere = true;
  fakeTones[0] = 0;
  wait(1300000);
  CHECK(tour.kept() == 0 && fakeTones[0] == 0);  // nobody stands there any more, so no sound
  CHECK(arrived.size() >= before + 2);
  if (arrived.size() >= before + 2) {
    const Report &a = arrived[before], &b = arrived[before + 1];
    CHECK(a.values.get(kCard, 0) == 0xADBEEF && b.values.get(kCard, 0) == 0x2C5E80);
    CHECK(a.values.get(kCount, 0) == 7 && b.values.get(kCount, 0) == 8);
    CHECK(a.values.get(kReadingAge, 0) - b.values.get(kReadingAge, 0) >= 19 && b.values.get(kReadingAge, 0) >= 29);
  }

  // A full memory refuses, so that no check-in is lost without a word
  receiverThere = false;
  FakeCard many{{9, 9, 9, 0}};
  for (int i = 0; i < 16; i++) many.uid[3] = i, press(&many);
  CHECK(tour.kept() == Tour::MOST_KEPT);
  many.uid[3] = 99;
  CHECK(press(&many) == "30 15 " && tour.count() == 24);
  // A planned restart keeps them all
  powerCut(true);
  wait(1000);
  CHECK(tour.kept() == Tour::MOST_KEPT && tour.count() == 24 && tour.kept(0).card == 0x090900);
  receiverThere = true;
  before = arrived.size();
  failuresInARow = 0;
  wait(120000);
  CHECK(arrived.size() == before + 16 && tour.kept() == 0 && arrived.back().values.get(kCount, 0) == 24);

  // The battery is pulled out: the count goes on from a higher number and never repeats one
  powerCut(false);
  round();
  CHECK(tour.count() >= 24 && tour.count() <= 24 + COUNT_AHEAD && tour.kept() == 0);
  const uint32_t from = tour.count();
  // A damaged file is not believed
  fakeFile[8] ^= 1;
  powerCut(false);
  round();
  CHECK(tour.count() == 0);
  // The flash is written seldom
  int writes = fakeWrites;
  for (int i = 0; i < 40; i++) many.uid[3] = i, press(&many);
  CHECK(tour.count() == 40 && fakeWrites - writes <= 3 && from > 0);

  // Nobody comes for longer than a round: told at once, once, and over with the next check-in
  settings.product.change(kRoundMin, 120);
  wait(110 * 60000);
  CHECK(arrived.back().values.get(kRoundMissed, -1) == 0);
  wait(11 * 60000);
  CHECK(arrived.back().values.get(kRoundMissed, -1) == 1);
  const int told = rounds;
  wait(600000);
  CHECK(rounds == told);
  press(&anna);
  CHECK(arrived.back().values.get(kRoundMissed, -1) == 0 && arrived.back().values.get(kCheckedIn, 0) == 1);
  // A longer limit is judged at once
  wait(125 * 60000);
  CHECK(arrived.back().values.get(kRoundMissed, -1) == 1);
  settings.product.change(kRoundMin, 10080);
  wait(10000);
  CHECK(arrived.back().values.get(kRoundMissed, -1) == 0);

  // The reader fails: the guard hears it, and the receiver is told within seconds, and again when it works
  fakeReader.there = false;
  CHECK(press(&anna) == "30 15 " && arrived.back().values.get(kSensorFault, -1) == 1);
  fakeReader.there = true;
  wait(3601000);
  CHECK(arrived.back().values.get(kSensorFault, -1) == 0);
  // It also shows without a press
  fakeReader.there = false;
  wait(3601000);
  CHECK(arrived.back().values.get(kSensorFault, -1) == 1);
  fakeReader.there = true;
  wait(3601000);

  // An empty battery refuses, and with the buzzer off only the light answers
  fakeBatteryMv = 3250;
  const uint32_t count = tour.count();
  CHECK(press(&anna) == "15 " && tour.count() == count);
  fakeBatteryMv = 4000;
  settings.product.change(kBuzzer, 0);
  CHECK(press(&anna) == "" && tour.count() == count + 1 && !fakePin[D6]);
  settings.product.change(kBuzzer, 1);

  // LoRaWAN: only an answer from the network counts as received
  settings.link = kLorawan;
  silentUplinks = 5;
  wait(100000);
  CHECK(press(&bala) == "30 40 30 40 " && tour.kept() == 0);
  networkAnswers = false;
  CHECK(press(&anna, 700, 6000) == "30 40 30 30 " && tour.kept() == 1);
  networkAnswers = true;
  wait(20000);
  CHECK(tour.kept() == 0 && silentUplinks == 1);

  // The light goes off, and the reader sleeps
  wait(10000);
  CHECK(!fakePin[D6] && fakeReader.asleep());
  std::printf(failures ? "%d checks FAILED\n" : "All checks passed\n", failures);
  return failures != 0;
}
