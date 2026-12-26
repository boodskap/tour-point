"""Tour point board for its own case. x and y are the case's own (as in case.part.txt)."""
from boardkit import Board, run
b = Board("tour_point", "Tour point board", date="2026-12-26",
          outline=[(-32.4, 41.7), (-31.2, 41.7, .5), (-31.2, 44.2), (-25.2, 44.2), (-25.2, 41.7, .5), (19.0, 41.7), (19.0, 51.2), (32.4, 51.2), (32.4, 76.25), (-33.4, 76.25), (-33.4, 49.0), (-32.4, 49.0)],
          radius=0.6, holes=[(-22.6, 44.0, 2.2), (16.0, 44.9, 2.2), (-23.9, 73.4, 2.2)],
          notes=["Pins as in tour_point.ino: D0 push switch to GND (pull-up inside the XIAO), D6 light and buzzer, D7 chip select of the card reader.",
                 "The card reader shares the radio's SPI lines behind 100 ohm resistors. R9 keeps the reader switched on: it is put to sleep by its own command.",
                 "Take the red power light off the bought reader board, or it empties the battery."])
b.core(xiao=(4.5, 63.0), wio=(23.1, 63.0), rot=0, d0="BUTTON", d6="SIGNAL", d7="CS_IN")
b.battery(plug=(-29.9, 48.0), fet=(19.6, 70.2), res=(24.4, 70.2))
b.radio_caps(c10u=(19.6, 66.4), c100n=(24.4, 66.4))
B = "Card reader (bought RC522 board) in the lid"
b.jst("J2", "XH", 7, "READER", {1: "READER_CS", 2: "READER_SCK", 3: "READER_MOSI", 4: "READER_MISO", 5: "GND", 6: "READER_RST", 7: "+3V3"}, (-30.4, 55.0), 90,
      {1: "SDA", 2: "SCK", 3: "MOSI", 4: "MISO", 5: "GND", 6: "RST", 7: "3V3"}, B, ref_at=(-22.2, 57.6))
b.res("R4", "100", {1: "CS_IN", 2: "READER_CS"}, (-5.7, 56.0), 90, block=B)
b.res("R5", "100", {1: "LORA_SCK", 2: "READER_SCK"}, (-5.7, 60.4), 90, block=B)
b.res("R6", "100", {1: "LORA_MOSI", 2: "READER_MOSI"}, (-5.7, 64.8), 90, block=B)
b.res("R7", "100", {1: "LORA_MISO", 2: "READER_MISO"}, (-5.7, 69.2), 90, block=B)
b.res("R8", "100k", {1: "+3V3", 2: "CS_IN"}, (0.6, 48.4), 90, block=B)
b.res("R9", "10k", {1: "+3V3", 2: "READER_RST"}, (11.8, 48.4), 90, block=B)
b.cap("C4", "10uF", {1: "+3V3", 2: "GND"}, (-22.25, 67.0), 90, kind="X5R 10 V", block=B)
b.cap("C5", "100nF", {1: "+3V3", 2: "GND"}, (-22.25, 62.2), 90, block=B)
B = "Push switch"
b.add("SW1", "Switch:SW_Push", "Button_Switch_THT:SW_PUSH-12mm", "PRESS", {1: "BUTTON", 2: "GND"}, (-16.5, 61.75), 90, "12 x 12 mm tactile switch", "Push switch 12 x 12 mm, 7.3 mm high, square stem", B)
b.cap("C3", "100nF", {1: "BUTTON", 2: "GND"}, (4.4, 48.4), 90, block=B)
B = "Light and buzzer on one pin"
b.res("R2", "470", {1: "SIGNAL", 2: "BUZZER"}, (-3.2, 48.4), 90, block=B)
b.add("BZ1", "Device:Buzzer", "Buzzer_Beeper:Buzzer_12x9.5RM7.6", "Passive piezo", {1: "BUZZER", 2: "GND"}, (-17.8, 49.0), 0, "Passive piezo buzzer, 12 mm, pins 7.6 mm apart", "Passive piezo buzzer, 12 mm", B)
b.res("R3", "470", {1: "SIGNAL", 2: "LIGHT"}, (8.2, 48.4), 90, block=B)
b.add("D1", "Device:LED", "LED_THT:LED_D3.0mm", "Green", {1: "GND", 2: "LIGHT"}, (-15.27, 57.6), 0, "LED 3 mm green", "Green light, 3 mm, on long legs up to the lid", B)
run(b)
