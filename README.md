# Guard Tour Check-in Point

A small battery box for the wall that you can print and build yourself. A guard presses the button and holds up a card, and the box reports by radio that this card was here. It also reports when nobody came for too long.

| How to check in | Inside, with the lid off |
|---|---|
| ![The check-in point on a wall: press the button, then hold the card on the ring](docs/images/how_to_check_in.png) | ![The case without its lid: circuit board, push switch, light, buzzer, radio boards and battery pack](docs/images/inside.png) |

The case is 84 × 123 × 30 mm. It needs no wires, so it can go where the round goes.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.

## Contents

[What it is for](#what-it-is-for) · [How it fits together](#how-it-fits-together) · [Checking in](#checking-in) · [Cards and people](#cards-and-people) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Wiring](#wiring) · [Circuit board](#circuit-board) · [Firmware](#loading-the-firmware) · [Putting it together](#putting-it-together) · [On the wall](#putting-it-on-the-wall) · [Setting it up](#setting-it-up) · [LoRaWAN](#using-a-lorawan-gateway) · [Battery](#battery) · [Limits](#limits) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## What it is for

- **Records rounds.** Each check-in sends the card's number and a running count, with its age if it had to wait.
- **Tells you when a round was missed.** You set how long is too long.
- **Tells the guard at once** with light and sound whether the check-in arrived, was kept for later, or was not noted.
- **Keeps up to 16 check-ins** while the receiver is away, and sends them later in order.
- **Runs for most of a year on one charge.** The battery pack snaps out and charges from a USB charger. [More below](#battery).
- **Uses the home receiver or LoRaWAN.** It reports to the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass the check-ins on to [Boodskap](https://boodskap.io), an IoT platform, or to a LoRaWAN gateway. You can switch later without opening it.

**Industries:** security companies, housing societies and offices, warehouses, factories, schools, hotels and building services. Cleaning, maintenance and meter-reading rounds work the same way.

```mermaid
flowchart LR
  C[Guard's card] -- held on the ring --> S[Check-in point]
  S -- LoRa --> R[Home receiver]
  S -- LoRaWAN --> G[Gateway and network server]
  R -- Wi-Fi --> B[Boodskap]
  G --> B
```

> [!CAUTION]
> **What it must not be used for**
> - **Access control.** It opens no door and must not decide who gets in. Card numbers can be copied, and any readable card is accepted.
> - **The safety of a guard who works alone.** It is no panic button and no lone-worker alarm. A missed round is noticed hours later.
> - **Fire patrols or other checks that the law asks for,** unless the authority accepts it. It is not certified.
> - **Pay or punishment on its record alone.** A check-in shows that a card was there, not who held it, and a missing one can be a radio or battery fault.
> - **Secret tracking.** Tell the people concerned. [More below](#cards-and-people).
> - **Explosive areas,** such as fuel stores, gas filling plants, paint booths, or places with flour or grain dust. It is not certified for them.

## How it fits together

![Cutaway of the check-in point on a wall, with a card in front of the reader](docs/images/cutaway.png)

![Exploded view of the check-in point with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model. Small details on the bought boards are simplified. Screws and most wires are left out.

## Checking in

1. **Press the button.** A short beep, and the green light stays on.
2. **Hold one card flat on the ring** within 8 seconds, until the higher beep.
3. **Wait a few seconds** for the answer:

| You hear | You see | It means |
|---|---|---|
| Two rising tones | The light stays on for 3 seconds | The receiver has your check-in |
| Two equal tones | Short light | No answer yet. It is kept and sent later. You can go |
| One long low tone | Four quick flashes | **Nothing was noted. Try again** |

"Nothing was noted" comes when no card was held up in time, when two cards were held up together, when the reader has a fault, when the memory for 16 check-ins is full, or when the battery is empty. The same card within one minute counts once: you hear only the beep for "read".

With the buzzer switched off, only the light answers. Print these three lines and hang them beside the unit.

## Cards and people

**Which cards.** Cards, stickers and key fobs of the type ISO 14443 A, 13.56 MHz: MIFARE Classic, MIFARE Ultralight, NTAG213 and similar. The reader boards are often sold with one card and one fob. The older 125 kHz cards do not work. Phones and some bank cards make up a new number each time, so the unit refuses those it can recognise.

**The number.** The unit reads only the number that a card gives to every reader. It reads nothing that is stored on the card. It sends the last six hexadecimal digits of that number, written as a decimal number, such as 11386607 for a card ending in `AD BE EF`. To make your list, check in once with each card and write down the number that arrives. With this shortening, two cards have the same number about once in 16 million pairs, so look for doubles in your list.

**What it proves.** Anyone who has the card can check in with it, and a card's number can be copied with cheap tools. Treat the record as a help for honest teams, not as evidence.

> [!IMPORTANT]
> **Privacy.** A record of rounds is a record of people's movements.
> - Tell every guard and any workers' representative what is recorded, why, for how long, and who can see it. Do this before you start, and put a notice at the unit.
> - Never write a name into a card's number, the unit's name or a radio message. Keep the list of who has which card apart, where few people can see it.
> - Delete old records. In India, look at the Digital Personal Data Protection Act, 2023, and in Europe at the GDPR. This is not legal advice.
> - Check-ins to the home receiver are signed, so they cannot be forged without your key, but they are **not encrypted**: someone near with a suitable radio can read the card numbers. LoRaWAN encrypts them.

## Parts and cost

About **₹2,450** for one point, before delivery. The kit, cell, charger, contacts and reader were on Indian shops' pages in December 2026, and those marked "est." are our estimates. The receiver is separate and costs about ₹3,100. One receiver serves up to 32 units. The list is for the hand-wired version. The [circuit board](#circuit-board) and its small parts come on top, and we have no price for them yet.

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| RC522 card reader board, 60 × 39.5 mm, 3.3 V ([Robocraze](https://robocraze.com/products/rfid-rc522-mfrc)). Buy it **without its pin header soldered on** | 89 |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, at most 50.5 mm long over everything ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which nobody has made or tested yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| Push switch, 12 × 12 × 7.3 mm, with a square stem | 5 (est.) |
| **Passive** piezo buzzer, 12 mm, pins 7.6 mm apart. Not an "active" one and not a magnetic one | 20 (est.) |
| Green LED, 3 mm, with long legs | 2 (est.) |
| Resistors: four 100 Ω, two 470 Ω, one 10 kΩ, one 100 kΩ. Capacitors: one 100 nF, one 10 µF | 15 (est.) |
| M2.5 screws: four 8 mm countersunk for the lid, three 8 mm pan head for the pack, two 6 mm pan head for the reader frame | 40 (est.) |
| M3 × 16 mm screw with a security head, such as a pin-in-Torx, for the pack lock | 10 (est.) |
| Three M2 × 5 mm screws for the board | 10 (est.) |
| Wall screws: two 4 mm pan head, two 3.5 mm countersunk | 10 (est.) |
| About 110 g of PETG or ASA filament | 120 (est.) |
| Perfboard, wire, heat-shrink tube, 1 mm foam tape, glue | 110 (est.) |
| One card or fob for each guard | 15 each (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

The makers' own data sheets could not be opened from where this was designed. The figures for the reader's chip (MFRC522) come from search excerpts of an older edition of [NXP's data sheet](https://www.nxp.com/docs/en/data-sheet/MFRC522.pdf), so check them. RC522 boards are made by many makers and are not all the same.

## Printing

> [!TIP]
> Measure the reader board, the spring contacts, the charger board and the battery cell before you print. If yours differ, change `reader_l` and `reader_w` in [`lid.part.txt`](hardware/source/lid.part.txt), `contact_l` and `contact_w` in [`case.part.txt`](hardware/source/case.part.txt) and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). The pack is made for a cell of 50 × 34 × 10 mm and leaves about 2 mm above it, because these cells vary and swell a little with age. Do not press in a larger one.

Use PETG or ASA with 0.2 mm layers. Nothing needs supports, and the files already lie the right way up. PLA is not a good choice, because the charger gets warm and the latch bends often. Print one battery pack first and try its latch.

| File in [`hardware/stl`](hardware/stl) | Copies | Walls and infill |
|---|---|---|
| `case.stl` | 1 | **6 walls, 50% infill** |
| `lid.stl` | 1 | **4 walls, 60% infill** |
| `reader_frame.stl` | 1 | 4 walls, 40% infill |
| `button.stl` | 1, in another colour | 4 walls |
| `pack_lock.stl` | 1 | 4 walls, 60% infill |
| `pack_shell.stl`, `pack_cover.stl` | 1 each, and 1 more of each for a spare pack | 4 walls |

Do not print with metal-filled or carbon-filled plastic: it can block the card reader and the radio.

[`tour_point_plate.3mf`](hardware/tour_point_plate.3mf) holds the parts together, and [`tour_point.step`](hardware/tour_point.step) is for changing them in a CAD program.

## Wiring

![Wiring diagram with every part named](docs/images/wiring.png)

It is also there [as a PDF](docs/wiring_diagram.pdf).

| From | To |
|---|---|
| Battery pack +, − | XIAO BAT+, BAT− pads |
| Reader 3.3V, GND | XIAO 3V3, GND, with 10 µF between them close to the reader |
| Reader RST | 3V3 through 10 kΩ |
| Reader SCK, MISO, MOSI | XIAO D8, D9, D10, each through its own 100 Ω |
| Reader SDA (chip select) | XIAO D7 through 100 Ω |
| 100 kΩ | Between D7 and 3V3 |
| Reader IRQ | Stays free |
| Push switch | Between D0 and GND, with 100 nF across it |
| Piezo buzzer | Between D6 and GND, through 470 Ω |
| Green LED, long leg | D6 through its own 470 Ω. Short leg to GND |

> [!WARNING]
> **Take the red power light off the reader board.** On most RC522 boards a red LED glows as long as there is power, and draws 1 to 2 mA all the time. That would empty the battery in a few weeks. Unsolder it, or carefully cut the trace to it.

**Cut the XIAO's D0 pin before you join the two boards.** The radio board has its own button and a 10 kΩ resistor on D0, which would disturb ours and drain the battery. Cut the pin flush with its black strip, so that it cannot enter the radio board, and solder the switch's wire to D0 on the XIAO itself. Then check with a meter, with power off: D0 to 3V3 must not measure about 10 kΩ or less.

The radio board uses D1 to D5 and D8 to D10. The reader shares D8 to D10 with it, and the program makes sure that only one of the two speaks at a time. Leave D1 to D5 free. The BAT pads are under the XIAO: solder that lead before the radio board covers them.

**The switch, the light and the buzzer have to sit under their openings in the lid.** For hand wiring, cut a piece of perfboard to the outline in the [assembly drawing](hardware/pcb/fabrication/tour_point_assembly_drawing.pdf), and copy the places of these three parts and of the three screw holes from it.

## Circuit board

The pictures of the board are [at the top of this page](#guard-tour-check-in-point).

The board replaces the wiring above. The radio boards and the card reader are the same bought ones, and the program does not change. The pictures leave out the push switch, and show the green LED in red.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/tour_point_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

**Differences from the hand wiring.** A transistor protects the XIAO against a reversed battery. The XIAO and the LoRa board lie side by side, so never plug them onto each other here. The LoRa board's D0 is left open on the board, so no pin has to be cut.

**Ordering.** Everything is in [`hardware/pcb`](hardware/pcb): the KiCad 9 project, and in [`fabrication`](hardware/pcb/fabrication) the Gerber files, parts list, placement file, schematic and assembly drawing. Order 2 layers, 1.6 mm, with a lead-free finish. The shop's part numbers are left empty, because we could not check them. Look at the maker's preview for each part's direction.

| Socket | What plugs in |
|---|---|
| BATTERY, JST PH, 2 pins | The lead from the case's spring contacts, + and − as marked |
| READER, JST XH, 7 pins | The card reader, name to name: SDA, SCK, MOSI, MISO, GND, RST, 3V3. The reader's own row has IRQ between MISO and GND, so **one wire position is skipped** |

1. Solder the small parts, or have the board maker do it. Then solder the switch, the buzzer and the two sockets. Give the LED its long legs, so that its tip stands 16 mm above the board.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on with these wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and the two wires, and cut them short.
3. Solder two 1 × 7 pin rows for the LoRa board. Cut all soldered pins to 2 mm or less, because there is only 2.5 mm under the board.
4. Check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. Plug the LoRa board on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna. Power it from USB only, without the battery, and load the program. Then take USB off.
6. Screw the board to the three small posts in the case with **M2 × 5 mm screws**. Longer ones can come through the floor.
7. Check the battery wires' polarity with a meter, and only then plug them in, without USB.

The height of the LoRa board's sockets (8.5 mm) and the thickness of both radio boards (1.2 mm) are our estimates. Measure yours before you order.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**. The card reader needs no library.
3. Open `firmware/tour_point`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could make up check-ins. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

The light on the XIAO blinks green once when the radio works, and red five times when it does not.

**Test it on the table:** press the button and hold a card on the reader. The receiver's page should show `checked_in` and the card's number. If you get the long low tone with a good card, look at the reader's wiring first.

**Measure the sleeping current** before you close the case, with a meter in the battery's lead and no USB. It should be well below 0.2 mA between reports. About 1 mA or more means that the red light is still on, or that D0 was not cut.

## Putting it together

First load the firmware and try everything on the table.

1. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening.
2. Solder 12 cm wires to the reader board, from its parts side. **Do not solder in the pin header:** its pins would keep the board off the lid. Cut all joints on the back flat.
3. Lay the reader into the fence inside the lid, with its flat back against the lid and its antenna under the ring. Stick thin strips of 1 mm foam tape on the reader frame, lay it on the board, and fix it with the two 6 mm screws. Turn them only until the foam is pressed a little.
4. Drop the button into its hole from inside. It has a rim that keeps it in.
5. Solder everything as in the wiring diagram, or use the [circuit board](#circuit-board). Insulate every joint. Stick the radio's antenna flat along the right side wall, beside the LoRa board and away from the reader and the battery. **Finish all soldering before the battery goes in.**
6. Wire the pack: cell red to B+, black to B−, OUT+ and OUT− to the flat half of the contacts. Keep the cell's bare wires apart all the time, do not solder onto the cell itself, and if it has a plug that has to go, change it **one wire at a time**. Hold the cell with one strip of thin foam tape, so that it has room to swell a little.
7. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover with the three pan head screws.

## Putting it on the wall

1. **Ask first.** Get the owner's permission, and look for cables and pipes behind the place where you drill.
2. **Choose the place.** Indoors, dry, out of the sun and about 1.2 m above the floor, so that everybody reaches it. **Not on or beside metal:** a steel wall or cabinet weakens the radio, and can stop the reader.
3. **Try the radio there** before you drill. Hold the unit in place and check in: you should hear two rising tones.
4. Take the lid and the pack off and use **four screws**: two 4 mm pan head screws behind the pack, and two 3.5 mm countersunk ones at the sides of the electronics bay. With only the two behind the pack, a pull at the lid can crack the floor.
5. Put the lid on with its four screws, and the pack in: its two tabs into the slots first, then press the other end down until it clicks.
6. Turn the pack lock over the pack and tighten its M3 screw. It must not press on the pack.

The lock slows down someone who wants to pull the battery. It does not stop a person with a tool. If the unit goes silent, the receiver says so.

In simulations with PETG at 40 °C, the weakest case was a push of 100 N (about 10 kg) on the ring, 2.2 times below what breaks the lid. A pull of 30 N on the pack stayed 4.7 times below, and a pull of 50 N at the lid 3.9 times. These are estimates for well-printed parts under one short load, not tests. **A badly printed lid could break at that push,** so press yours hard with a thumb before you hang it up. A blow with a hammer or a kick has not been looked at.

## Setting it up

Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The check-in point has its own card there. Give it the name of its place, such as "Gate 2", and change these if you like:

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 3600 | Seconds between "still here" reports. Check-ins are sent at once |
| `round_min` | 1440 | A round was missed when nobody checked in for this many minutes, 10 to 10080 |
| `buzzer` | 1 | 0 switches the sound off. The light still answers |

It reports:

| Name | Meaning |
|---|---|
| `checked_in` | 1 when this report brings a check-in, 0 in the hourly ones |
| `card` | The card's number, only with a check-in |
| `count` | Which check-in at this point it was. It shows whether one is missing, or arrived twice |
| `reading_age_min` | How many minutes ago the check-in was, if it had to wait |
| `round_missed` | 1 when nobody came for `round_min`. The receiver treats it as an alarm |
| `sensor_fault` | 1 when the card reader does not answer |
| `battery_mv`, `battery_low` | Its battery |

**Rounds only at night.** The unit has no clock. With `round_min` at 120 for a round every two hours, it would report a missed round every morning, when the shift is over. Either set it longer than the daytime pause, or leave it at 1440 and make a rule in Boodskap that looks for check-ins between the hours of the shift.

**A tour with several points** needs one unit at each point. The order and the times are judged where the reports arrive, in Boodskap or your own program, not in the unit.

Settings can also be changed over LoRaWAN, or by USB: connect the XIAO, open the Arduino IDE's Serial Monitor with line ending "New Line", and type `help`. Closing the Serial Monitor starts the unit again. A setting sent by radio arrives with the unit's next report.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. Over USB, type `show` to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"round_min": 180}`. `{"link": "receiver"}` goes back to the home receiver.

With each check-in the unit asks the network for an answer, so the two rising tones mean that the network has it. LoRaWAN allows only a little sending each hour. At a busy point, or far from the gateway, check-ins are therefore kept and sent later, and the guard hears the two equal tones.

## Battery

**Expected life: about 10 months on one charge with 30 check-ins a day, and about 6 months with 100.** This is a calculation and not a measurement, from about 1500 usable mAh:

| Use | mAh a day |
|---|---|
| The cell's own loss | 1.5 |
| Sleeping, and looking at the button ten times a second | 1.6 |
| The card reader asleep | 0.3 |
| 24 reports | 0.2 |
| 30 check-ins, with the reader on for 2 seconds each | 1.3 |
| **Together** | **about 4.9** |

Sums like these tend to be hopeful, and a weak radio link or a red light left on the reader shortens the life a lot. Expect less until you have measured it. There is no solar panel, because most of these places are too dark for one. To charge:

1. Loosen the lock's screw and turn the lock aside. Press the button at the pack's end toward the pack, and lift that end out. The unit stays on the wall.
2. Plug a standard USB cable and charger into the pack. It takes two to three hours.
3. Tabs in first, then press the other end down until it clicks. Turn the lock back.

**Charge it in its place if check-ins are waiting:** those not yet sent are lost when the pack comes out. With a spare pack the unit is off for only a minute. The receiver says when the battery is low. It cannot show that the pack is charging: the light on the charger board does that.

> [!WARNING]
> - Charge where you can see it, on a hard surface, at room temperature. The charger gets warm, so keep its slots open.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.
> - Do not use a swollen, dented or unprotected cell.

## Limits

- **It knows cards, not people.** Any readable card counts as a check-in and ends "round missed", also one that is not on your list. Compare the numbers where they arrive.
- **The button comes first.** The reader sleeps to save the battery, so a card alone does not wake it.
- **What can get lost.** Check-ins that wait are kept in memory and through a restart by a setting, but not when the battery is taken out or runs empty.
- **The count can jump.** After the battery was out it may go on up to 16 higher. It never uses a number twice, unless its memory is damaged and it starts again at 0.
- **Times.** The unit has no clock. The receiver or the server adds the time, and `reading_age_min` says how much to take off, to the minute.
- **Range of the reader.** Expect about 1 to 3 cm through the lid. That is an estimate and depends on the card. Metal behind the card or the wall makes it less.
- **Dry indoor places only.** The case has open slots.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. The card reader uses 13.56 MHz. Other countries have other rules.

## Packaging

![The open box from above, with the check-in point and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 230 x 220 x 75 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

**Untested so far:** the print and its snap fit, the wiring, reading cards through the lid, the reader and the radio on the same wires, the sleeping current, the battery life, the radio range in stairwells and basements, and how guards get along with the signals.

**What to improve**

- **Cards that cannot be copied,** such as MIFARE DESFire or NTAG 424 DNA, which prove themselves with a secret key.
- **A reader chip that wakes by itself** when a card comes near, such as ST25R3916 or PN7160. Then no button is needed. [NXP marks the MFRC522 as not recommended for new designs](https://www.nxp.com/products/rfid-nfc/nfc-hf/nfc-readers/standard-performance-mifare-and-ntag-frontend:MFRC52202HN1) and points to the CLRC663 plus instead.
- **A list of allowed cards in the unit,** so that a wrong card is refused on the spot.
- **A clock,** so that it knows the shift and keeps exact times.
- **Permanent memory for waiting check-ins,** so that nothing is lost when the battery is out.
- **A tamper switch** that reports when the unit is opened or taken off the wall, and a stronger, closed case, IP54 or better.
- The next step after the [circuit board](#circuit-board) here: one board with its own certified radio module, the reader's antenna and the charger.
- A battery and charger with a temperature sensor, and a USB-C socket that works with every cable.
- A different key in each unit, set at the factory, and encryption on the home link too.
- Signals that also work for people who do not see or hear well, such as a vibrating button and raised signs.

**What to look at for approval** (a starting point, not legal advice, so ask a test laboratory)

| For | Look at |
|---|---|
| Radio in India | Equipment Type Approval (ETA) from the WPC wing, for the LoRa radio and for the 13.56 MHz reader |
| Battery in India | BIS registration, IS 16046, which follows IEC 62133 |
| Sending batteries | UN 38.3 |
| Europe | CE marking under the Radio Equipment Directive, with EN 300 220 for the LoRa radio and EN 300 330 for the card reader |
| Safety of electronic equipment | IEC 62368-1 |
| Cards | ISO/IEC 14443, parts 1 to 3 for the type A cards used here |
| Personal data | India's Digital Personal Data Protection Act, 2023, and in Europe the GDPR |
| Explosive areas | IEC 60079. It would need another design |

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/tour_point`](firmware/tour_point) | The program. `tour_point.ino`, `tour_logic.h` and `card_reader.h` are about check-ins. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, and the circuit board in `pcb` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The 3D models of the board's standard parts come from KiCad's library (CC BY-SA 4.0 with an exception for designs). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT licence too.
