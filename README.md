# RFID Time Tracker - Scanner Component

The scanner reads an RFID card's unique ID and sends it with the scanner ID to the time-tracking server over Wi-Fi. The OLED shows the user's name, check-in or check-out status and hours worked. An RGB LED and an MP3 player provide visual and audio feedback.

Part of the 2025–26 RTT - RFID Time Tracker subproject.

## ESP32 board

The reference board for this wiring guide is the **38-pin NodeMCU-32S** with an ESP32-WROOM-32 module, 19 header pins per side and a Micro-USB port for power and programming. The main firmware targets the original ESP32 and uses ESP-IDF 5.5.2.

**Use the GPIO labels printed on the board.** For example, GPIO 21 may be marked `P21`, `IO21` or `21`. Physical pin numbers vary between diagrams. See the [Ai-Thinker NodeMCU-32S pin diagram](https://www.e-komponent.com/Data/EditorFiles/Datasheet/AI-THINKER/NodeMCU-32S_v1.3.pdf#page=10) to identify the labels.

## Connections

Disconnect power before wiring. Connect all grounds together and check the VCC and GND labels on each module. This table covers the [main ESP-IDF firmware](main/main.c). The [Arduino sketch](ArduinoRFID_code.ino) is a separate hardware test.

| Component | Component pin | ESP32 connection | Purpose |
| --- | --- | --- | --- |
| SSD1306 OLED (128×64) | VCC | 3V3 | Power for a 3.3 V compatible display |
| OLED | GND | GND | Ground |
| OLED | SDA | GPIO 21 | I²C data, address `0x3C` |
| OLED | SCL | GPIO 22 | I²C clock |
| OLED | RST | GPIO 15 | Reset, leave GPIO 15 free on four-pin displays |
| RC522 RFID reader | 3.3V | 3V3 | Reader power |
| RC522 | GND | GND | Ground |
| RC522 | SDA / SS | GPIO 5 | SPI chip select, separate from OLED SDA |
| RC522 | SCK | GPIO 18 | SPI clock |
| RC522 | MOSI | GPIO 23 | Data from ESP32 to reader |
| RC522 | MISO | GPIO 19 | Data from reader to ESP32 |
| RC522 | RST | GPIO 17 | Reader reset |
| RC522 | IRQ | Leave disconnected | Unused |
| Common-cathode RGB LED | Red | GPIO 16 | Red channel |
| RGB LED | Green | GPIO 2 | Green channel |
| RGB LED | Blue | GPIO 4 | Blue channel |
| RGB LED | Common cathode | GND | Ground |
| UART MP3 player | RX | GPIO 25 (TX) | Commands from ESP32 |
| MP3 player | TX | GPIO 26 (RX) | Replies to ESP32 |
| MP3 player | GND | GND | Ground |
| MP3 player | VCC | See module datasheet | Supply voltage depends on the module |

Use a separate current-limiting resistor for each colour of a bare RGB LED. The repository does not specify the MP3 player model. Check its supply voltage, 3.3 V UART compatibility and speaker connections before wiring it.

### Pin assignments in the firmware

- [OLED settings](sdkconfig#L444-L446) and [display initialization](components/ui_manager/ui_manager.c#L22-L28)
- [RC522 SPI and reset pins](components/scanner/include/scanner_pins.h)
- [RGB LED pins](components/ui_manager/ui_manager.c#L10-L12)
- [MP3 player UART pins](components/mp3_player/mp3_player.c#L9-L11)
