// What the check-in point decides, without any Arduino code, so that it is tested on a computer:
// tests/run.sh
#pragma once
#include <stddef.h>
#include <stdint.h>

// Makes single presses out of what the pin says.
class PressFinder {
 public:
  explicit PressFinder(uint32_t onePressMs) : onePressMs_(onePressMs) {}

  // latched: the pin was down at some time since the last look. down: it is down now.
  bool look(bool latched, bool down, uint32_t now) {
    const bool wasDown = down_;
    down_ = down;
    if (wasDown || !(latched || down)) return false;
    if (any_ && now - lastAt_ < onePressMs_) return false;
    any_ = true;
    lastAt_ = now;
    return true;
  }

 private:
  uint32_t onePressMs_;
  bool down_ = false, any_ = false;
  uint32_t lastAt_ = 0;
};

// A card's own number, as it says it over the air.
struct CardId {
  uint8_t bytes[10] = {};
  uint8_t size = 0;  // 4, 7 or 10

  // Phones and some bank cards make up a new number each time. Such a number says nothing.
  bool random() const { return size == 4 && bytes[0] == 0x08; }

  // The last 6 hexadecimal digits, written as a decimal number. Short enough to read out and to send.
  int32_t number() const {
    if (size < 4) return 0;
    return static_cast<int32_t>(bytes[size - 3]) << 16 | static_cast<int32_t>(bytes[size - 2]) << 8 | bytes[size - 1];
  }
};

struct CheckIn {
  int32_t card;
  uint32_t count;  // which check-in at this point it was
  uint32_t at;     // when, by this unit's clock
};

// Remembers who checked in, until the receiver knows it, and whether a round was missed.
class Tour {
 public:
  static constexpr size_t MOST_KEPT = 16;
  enum Result : uint8_t { kNew, kAgain, kFull };

  void begin(uint32_t now, uint32_t count) {
    lastAt_ = now;
    count_ = count;
  }

  Result checkIn(int32_t card, uint32_t now, uint32_t sameCardMs) {
    if (any_ && card == lastCard_ && now - lastAt_ < sameCardMs) return kAgain;
    if (kept_ == MOST_KEPT) return kFull;  // better to refuse than to lose one without a word
    any_ = true;
    lastCard_ = card;
    lastAt_ = now;
    missed_ = false;
    list_[kept_++] = {card, ++count_, now};
    return kNew;
  }

  // Has to be called at least once in some weeks, because the clock starts again after seven.
  void tick(uint32_t now, uint32_t roundMs) {
    if (now - lastAt_ >= roundMs) missed_ = true;
  }
  // The limit was changed: judge again.
  void judgeAgain() { missed_ = false; }

  bool missed() const { return missed_; }
  uint32_t count() const { return count_; }
  size_t kept() const { return kept_; }
  const CheckIn& kept(size_t i) const { return list_[i]; }

  // Puts back what was kept over a restart. The oldest comes first.
  void putBack(int32_t card, uint32_t count, uint32_t at) {
    if (kept_ < MOST_KEPT) list_[kept_++] = {card, count, at};
  }

  // The receiver has the oldest one.
  void delivered() {
    if (!kept_) return;
    kept_--;
    for (size_t i = 0; i < kept_; i++) list_[i] = list_[i + 1];
  }

 private:
  CheckIn list_[MOST_KEPT] = {};
  size_t kept_ = 0;
  uint32_t count_ = 0, lastAt_ = 0;
  int32_t lastCard_ = 0;
  bool any_ = false, missed_ = false;
};
