# Wiring

These pins come from the code. The original wiring diagrams were not kept, so check each connection against your own parts.

Buttons and limit switches connect between the pin and GND. The ESP32's internal pull-up resistors are used. ESP32 pins accept 3.3 V at most.

## Every device

| Part | Pin |
|---|---|
| Wi-Fi reset button | GPIO 5 |

## Room sensors

| Part | Pin |
|---|---|
| DHT11 data | GPIO 4 |
| MQ-2 analog output | GPIO 32 |
| BH1750 SDA | GPIO 21 |
| BH1750 SCL | GPIO 22 |
| Red LED (gas warning) | GPIO 15 |
| Green LED (gas normal) | GPIO 16 |

- MQ-2 modules usually run on 5 V, so their output may need a voltage divider.
- Connect the BH1750's ADDR pin to GND. If it goes to VCC, change the address in the code to `0x5C`.

## Blind controller

| Part | Pin |
|---|---|
| Motor driver IN3 | GPIO 14 |
| Motor driver IN4 | GPIO 27 |
| Motor driver ENB | GPIO 26 |
| Up button | GPIO 22 |
| Down button | GPIO 21 |
| Top limit switch | GPIO 32 |
| Bottom limit switch | GPIO 25 |

The motor needs its own power supply, with its ground joined to the ESP32's ground. Before fitting the blind, check that UP turns the motor the right way and that pressing each limit switch by hand stops it.

## Appliance relay

| Part | Pin |
|---|---|
| Relay input | GPIO 22 |
| Switch button | GPIO 27 |

The code expects a relay that switches on when its input is HIGH. Many modules work the other way round, so check yours before connecting an appliance.

## Power meter

| Part | Pin |
|---|---|
| ADE9000 chip select | GPIO 17 |
| ADE9000 reset | GPIO 18 |
| ADE9000 PM0 | GPIO 3 |
| ADE9000 PM1 | GPIO 8 |
| ADE9000 SPI clock, data in and data out | The board's default SPI pins |

**Check the board type.** GPIO 8 is used by the flash memory on classic ESP32 modules, so the original board must have been another type. Which one was not recorded. `platformio.ini` assumes an ESP32-S3. If yours is different, change `board` there and confirm its default SPI pins.

**Calibrate it.** The scaling values in the code belong to the original current and voltage sensors. Other sensors will give wrong readings until those values are changed.
