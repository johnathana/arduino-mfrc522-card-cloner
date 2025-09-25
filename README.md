# MFRC522 Card Cloner

Arduino sketch for reading, dumping, and cloning MIFARE Classic & Ultralight RFID/NFC cards using an MFRC522 reader (tested on ESP32-S2 Mini).

> **Warning / Legal:** This project demonstrates how to interact with RFID cards for educational and legitimate use (backups of your own cards, learning, testing). **Do not** use this code to clone or tamper with cards you do not own or have explicit permission to access — doing so may be illegal in your jurisdiction.

---

## Features

- Read MIFARE Classic card sectors (attempts multiple known default keys).
- Dump card contents to a local buffer and print to Serial.
- Write previously dumped data back to another card (attempts to clone Classic sectors).
- Clone MIFARE Ultralight pages (pages 4–15).
- Attempt to write a new 4-byte UID to a supported writable UID card.
- Simple serial menu to select actions.

---

## Supported hardware

- MFRC522 RFID/NFC reader (RC522 module)
- ESP32-S2 Mini (example pinout in comments)
- Any Arduino-compatible board supporting SPI and the MFRC522 library (some features — like setting UID — require special writable cards or specific hardware support)

---

## Typical wiring (as used in the sketch)

| Signal   | MFRC522 pin | ESP32-S2 Mini pin |
|---------:|:-----------:|:-----------------:|
| RST      | RST         | 5                 |
| SPI SS   | SDA(SS)     | 12                |
| MOSI     | MOSI        | 11                |
| MISO     | MISO        | 9                 |
| SCK      | SCK         | 7                 |

> Pins are configurable — change `RST_PIN` and `SS_PIN` at the top of the sketch if you use different wiring.

---

## Dependencies

- [MFRC522 Arduino library](https://github.com/miguelbalboa/rfid)
- Arduino core for your board (e.g., ESP32 Arduino core)

Install the MFRC522 library using the Arduino Library Manager or clone it into your `libraries/` folder.

---

## Sketch overview

The sketch implements a serial-driven menu (baud 9600) with the following options:

1. **Read card to buffer** — Waits for a card, attempts authentication using a list of known default keys (`knownKeys[]`) and reads blocks 0–63 into an internal `copiedBlocks` buffer when successful.
2. **Dump data from buffer** — Prints the contents of `copiedBlocks` to Serial (blocks 4–62, skipping sector trailers).
3. **Copy buffer to new card** — Waits for a target card and writes the buffered blocks to it (skips sector trailers). Uses key A/B authentication with default `0xFF` key by default.
4. **Clone ultralight** — Reads Ultralight pages 4–15 (48 bytes) into a temporary dump, then waits for a writable card and writes those pages back.
5. **Clone UID** — Reads a 4-byte UID from the first presented card, then waits for another card and attempts to set the UID using `MIFARE_SetUid`.
6. **Dump card to console** — Uses the library `PICC_DumpToSerial()` helper to print the entire card data to Serial.

Utility helper functions included:

- `waitForCard()` — prompts and blocks until a new card is detected.
- `dumpHex()` / `dumpASCII()` — helpers for printing bytes and ascii-safe characters.
- `try_key()` — attempts to authenticate and read all blocks using the provided key, storing successful reads into the buffer.

---

## How to use

1. Open the sketch in Arduino IDE or PlatformIO.
2. Configure `RST_PIN` and `SS_PIN` if your wiring differs.
3. Select the correct board and serial port. Install the MFRC522 library if you haven't already.
4. Upload the sketch.
5. Open Serial Monitor at **9600 baud**.
6. Use the serial menu to select actions. Follow prompts in the serial console (insert source card first when asked, then target card for write operations).

---

## Security and ethical notes

- Many MIFARE Classic keys are default or weak; this sketch demonstrates that vulnerability for educational/testing purposes.
- Only use this code on cards you own or with explicit permission.
- If your goal is legitimate card cloning for migration or backup, make sure you understand the security implications and reprogram access keys appropriately.

---

## Troubleshooting

- **No card detected**: Check wiring and power. Ensure the MFRC522 module is getting 3.3V (do not power with 5V on many ESP32 boards).
- **Authentication failures**: The sketch tries a set of common default keys; if your card uses custom keys you will not be able to read/write without them.
- **Writing UID fails**: Most genuine cards have locked UIDs — only special writable UID cards or Chinese UID-changeable clones will allow `MIFARE_SetUid` to succeed.
- **Use with other boards**: If you're using an AVR (Uno/Nano) or other ESP32 variants, update pin defines and board selection accordingly.

---

## Contributing

Pull requests and issues are welcome. If you add support for additional boards, add tests, or improve the keylist/fallback behavior, please open a PR.

When contributing, please respect the legal/ethical guidance above.

---

## Acknowledgements

- Based on the MFRC522 library by Miguel Balboa.
