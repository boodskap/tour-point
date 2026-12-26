// Stands in for the bus, with an MFRC522 card reader chip and a card on it. The chip's part follows
// NXP's data sheet as far as the sketch uses it, and the card's part ISO 14443-3 type A.
#pragma once
#include <vector>

#include "Arduino.h"

struct FakeCard {
  std::vector<uint8_t> uid;
  int level = 0;      // how far the reader has got
  bool awake = false;
  bool broken = false;  // answers with a wrong check byte
};

uint16_t testCrc(const std::vector<uint8_t>& d);

struct FakeReader {
  bool there = true;
  FakeCard* card = nullptr;
  bool twoCards = false;
  uint8_t reg[64] = {};
  std::vector<uint8_t> fifo;
  size_t fieldMs = 0;
  bool asleep() const { return reg[0x01] & 0x10; }
  bool field() const { return !asleep() && (reg[0x14] & 0x03) == 0x03; }

  void reset() {
    memset(reg, 0, sizeof(reg));
    reg[0x01] = 0x20;
    reg[0x14] = 0x80;
    reg[0x37] = 0x92;
    fifo.clear();
  }
  uint8_t read(uint8_t r) {
    if (r == 0x09) {
      if (fifo.empty()) return 0;
      const uint8_t b = fifo.front();
      fifo.erase(fifo.begin());
      return b;
    }
    if (r == 0x0A) return fifo.size();
    return reg[r];
  }
  void write(uint8_t r, uint8_t v) {
    if (asleep() && r != 0x01) return;
    if (r == 0x01 && (v & 0x0F) == 0x0F) return reset();
    if (r == 0x04) {
      reg[4] = v & 0x80 ? reg[4] | (v & 0x7F) : reg[4] & ~v;
      return;
    }
    if (r == 0x09) return fifo.push_back(v);
    if (r == 0x0A) { if (v & 0x80) fifo.clear(); return; }
    reg[r] = v;
    if (r == 0x0D && v & 0x80 && (reg[0x01] & 0x0F) == 0x0C) send(v & 0x07);
  }
  void send(uint8_t lastBits) {
    const std::vector<uint8_t> out = fifo;
    fifo.clear();
    std::vector<uint8_t> in;
    if (field() && card) in = ask(out, lastBits);
    reg[0x06] = twoCards && out.size() == 2 && !in.empty() ? 0x08 : 0;
    reg[0x04] |= in.empty() ? 0x01 : 0x30;
    fifo = in;
  }
  std::vector<uint8_t> ask(const std::vector<uint8_t>& out, uint8_t lastBits) {
    if (out.size() == 1 && lastBits == 7 && out[0] == 0x52) {
      const bool wasActive = card->awake && card->level < 0;
      card->awake = !wasActive;  // an active card is put off by this, and answers the next time
      card->level = 0;
      if (wasActive) return {};
      return {static_cast<uint8_t>(card->uid.size() == 4 ? 0x04 : card->uid.size() == 7 ? 0x44 : 0x84), 0x00};
    }
    if (!card->awake || card->level < 0 || lastBits || out.size() < 2 || out[0] != 0x93 + 2 * card->level) return {};
    const int levels = card->uid.size() == 4 ? 1 : card->uid.size() == 7 ? 2 : 3;
    std::vector<uint8_t> part;
    const bool last = card->level == levels - 1;
    if (!last) part.push_back(0x88);
    for (size_t i = card->level * 3; part.size() < 4; i++) part.push_back(card->uid[i]);
    part.push_back(part[0] ^ part[1] ^ part[2] ^ part[3]);
    if (out[1] == 0x20 && out.size() == 2) {
      if (card->broken) part[4] ^= 1;
      return part;
    }
    if (out[1] != 0x70 || out.size() != 9) return {};
    std::vector<uint8_t> want = {out[0], 0x70};
    want.insert(want.end(), part.begin(), part.end());
    const uint16_t c = testCrc(want);
    want.push_back(c & 0xFF);
    want.push_back(c >> 8);
    if (want != out) return {};
    std::vector<uint8_t> sak = {static_cast<uint8_t>(last ? 0x08 : 0x04)};
    const uint16_t s = testCrc(sak);
    sak.push_back(s & 0xFF);
    sak.push_back(s >> 8);
    card->level = last ? -1 : card->level + 1;
    return sak;
  }
};
extern FakeReader fakeReader;

enum { MSBFIRST = 1, SPI_MODE0 = 0 };
struct SPISettings { SPISettings(uint32_t, int, int) {} };
struct FakeSpi {
  void begin() {}
  void beginTransaction(SPISettings) {}
  void endTransaction() {}
  void transfer(void* tx, void* rx, size_t size) {
    uint8_t* out = static_cast<uint8_t*>(tx);
    uint8_t* in = static_cast<uint8_t*>(rx);
    if (fakePin[D7] != LOW || fakePin[D4] != HIGH || size != 2) { printf("The bus is used wrongly\n"); return; }
    if (!fakeReader.there) { in[0] = in[1] = 0xFF; return; }
    if (out[0] & 0x80) in[1] = fakeReader.read(out[0] >> 1 & 0x3F);
    else fakeReader.write(out[0] >> 1 & 0x3F, out[1]);
  }
};
extern FakeSpi SPI;
