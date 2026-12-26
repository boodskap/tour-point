// NXP's MFRC522 card reader chip (RC522 board) on SPI. It shares its wires with the radio.
// It only asks a card for its number. It reads and writes nothing else on it.
// Register names and values are those of NXP's data sheet. Include it after sensor_node.h, which has
// the board's clock.
#pragma once
#include <Arduino.h>
#include <SPI.h>

#include "tour_logic.h"

class CardReader {
 public:
  explicit CardReader(uint8_t chipSelect) : cs_(chipSelect) {}

  // Keeps the chip off the bus that it shares with the radio. Call it before anything else.
  void release() {
    digitalWrite(cs_, HIGH);
    pinMode(cs_, OUTPUT);
    digitalWrite(cs_, HIGH);
  }

  // Wakes the chip and sets it up, with its field still off. False if no reader answers.
  bool wake() {
    write(COMMAND, 0x00);  // out of its sleep; the clock crystal needs a moment
    const uint32_t start = millis();
    while (read(COMMAND) & POWER_DOWN) {
      if (millis() - start > 50) return false;
      delay(1);
    }
    write(COMMAND, SOFT_RESET);
    delay(2);
    while (read(COMMAND) & POWER_DOWN) {
      if (millis() - start > 100) return false;
      delay(1);
    }
    // Copies of the chip give other version numbers, but never all zeros or all ones
    const uint8_t version = read(VERSION);
    if (version == 0x00 || version == 0xFF) return false;
    write(T_MODE, 0x80);       // the timer starts by itself after sending
    write(T_PRESCALER, 0xA9);  // 25 us a step
    write(T_RELOAD_H, 0x00);
    write(T_RELOAD_L, 200);    // 5 ms: a card answers within 1 ms
    write(TX_ASK, 0x40);
    write(MODE, 0x3D);
    // Read one back, to know that the wires work in both directions
    return read(T_PRESCALER) == 0xA9 && read(TX_ASK) == 0x40;
  }

  void field(bool on) {
    const uint8_t old = read(TX_CONTROL);
    write(TX_CONTROL, on ? old | 0x03 : old & ~0x03);
  }

  // Field off and chip asleep. Its few microamperes are the reason why it needs no switch.
  void rest() {
    field(false);
    write(COMMAND, POWER_DOWN);
  }

  // Asks once whether a card is there, and for its whole number. Takes 5 to 20 ms.
  bool look(CardId& card) {
    uint8_t answer[8], size = sizeof(answer);
    const uint8_t wakeAll = 0x52;  // also answers when it was asked a moment ago
    write(COLLISION, 0x00);
    if (!talk(&wakeAll, 1, 7, answer, size) || size != 2) return false;
    card.size = 0;
    for (uint8_t level = 0; level < 3; level++) {
      const uint8_t select = 0x93 + 2 * level;
      uint8_t part[9] = {select, 0x20};
      size = sizeof(answer);
      if (!talk(part, 2, 0, answer, size) || size != 5) return false;  // also when two cards answer at once
      if ((answer[0] ^ answer[1] ^ answer[2] ^ answer[3]) != answer[4]) return false;
      const uint8_t skip = answer[0] == 0x88 ? 1 : 0;  // 0x88: there is more of the number to come
      if (card.size + 4 - skip > static_cast<int>(sizeof(card.bytes))) return false;
      for (uint8_t i = skip; i < 4; i++) card.bytes[card.size++] = answer[i];
      part[1] = 0x70;
      for (uint8_t i = 0; i < 5; i++) part[2 + i] = answer[i];
      const uint16_t check = crcA(part, 7);
      part[7] = check & 0xFF;
      part[8] = check >> 8;
      size = sizeof(answer);
      if (!talk(part, 9, 0, answer, size) || size != 3) return false;
      if (crcA(answer, 1) != (answer[1] | answer[2] << 8)) return false;
      if (!(answer[0] & 0x04)) return skip == 0;  // complete
      if (!skip) return false;
    }
    return false;
  }

  static uint16_t crcA(const uint8_t* data, size_t size) {
    uint16_t crc = 0x6363;
    for (size_t i = 0; i < size; i++) {
      uint8_t b = data[i] ^ (crc & 0xFF);
      b ^= b << 4;
      crc = (crc >> 8) ^ (static_cast<uint16_t>(b) << 8) ^ (static_cast<uint16_t>(b) << 3) ^ (b >> 4);
    }
    return crc;
  }

 private:
  enum Register : uint8_t {
    COMMAND = 0x01, COM_IRQ = 0x04, ERROR = 0x06, FIFO_DATA = 0x09, FIFO_LEVEL = 0x0A, BIT_FRAMING = 0x0D,
    COLLISION = 0x0E, MODE = 0x11, TX_CONTROL = 0x14, TX_ASK = 0x15, T_MODE = 0x2A, T_PRESCALER = 0x2B,
    T_RELOAD_H = 0x2C, T_RELOAD_L = 0x2D, VERSION = 0x37,
  };
  static constexpr uint8_t POWER_DOWN = 0x10, SOFT_RESET = 0x0F, TRANSCEIVE = 0x0C;

  // Sends bytes to the card and takes its answer. lastBits: how many bits of the last byte count, 0 for all.
  bool talk(const uint8_t* out, uint8_t outSize, uint8_t lastBits, uint8_t* in, uint8_t& inSize) {
    write(COMMAND, 0x00);
    write(COM_IRQ, 0x7F);     // forget old news
    write(FIFO_LEVEL, 0x80);  // empty its memory
    for (uint8_t i = 0; i < outSize; i++) write(FIFO_DATA, out[i]);
    write(BIT_FRAMING, lastBits);
    write(COMMAND, TRANSCEIVE);
    write(BIT_FRAMING, 0x80 | lastBits);
    const uint32_t start = millis();
    uint8_t news;
    do {
      if (millis() - start > 20) return false;
      delay(1);
      news = read(COM_IRQ);
    } while (!(news & 0x31));            // an answer, the end, or its timer
    if (!(news & 0x20)) return false;    // no answer
    if (read(ERROR) & 0x1B) return false;  // disturbed, or two cards at once
    const uint8_t size = read(FIFO_LEVEL);
    if (size > inSize) return false;
    for (uint8_t i = 0; i < size; i++) in[i] = read(FIFO_DATA);
    inSize = size;
    return true;
  }

  uint8_t read(uint8_t reg) {
    uint8_t d[2] = {static_cast<uint8_t>(0x80 | reg << 1), 0};
    transfer(d);
    return d[1];
  }
  void write(uint8_t reg, uint8_t value) {
    uint8_t d[2] = {static_cast<uint8_t>(reg << 1), value};
    transfer(d);
  }
  // The chip takes 10 MHz. 4 MHz is quick enough and kinder to the loose wires.
  void transfer(uint8_t (&d)[2]) {
    SPI.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
    digitalWrite(cs_, LOW);
    SPI.transfer(d, d, 2);
    digitalWrite(cs_, HIGH);
    SPI.endTransaction();
  }

  uint8_t cs_;
};
