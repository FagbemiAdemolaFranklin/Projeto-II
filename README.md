# Projeto II: energy monitoring and building automation

ESP32 devices that measure a room's conditions and electricity use, and control its blind and appliances. They connect to [Home Assistant](https://www.home-assistant.io/) over MQTT.

University project, Electrical and Computer Engineering, University of Coimbra, 2025.

| Device | What it does | Hardware |
|---|---|---|
| [Room sensors](firmware/room-sensors/main.cpp) | Reports temperature, humidity, light and gas level, with a gas warning light | DHT11, BH1750, MQ-2 |
| [Blind controller](firmware/blind-controller/main.cpp) | Moves a blind from buttons or Home Assistant, and stops at each end | DC motor, motor driver, 2 limit switches |
| [Appliance relay](firmware/appliance-relay/main.cpp) | Switches an appliance from a button or Home Assistant | Relay module |
| [Power meter](firmware/power-meter/main.cpp) | Reports voltage, current and power on three phases | ADE9000 |

```mermaid
flowchart LR
    S[Room sensors] -->|readings| M[(MQTT broker)]
    P[Power meter] -->|readings| M
    M <-->|commands and state| B[Blind controller]
    M <-->|commands and state| R[Appliance relay]
    M <--> H[Home Assistant]
```

## Project status

The original code was last updated in June 2025. In December 2026 it was reorganised and several bugs were fixed, but the hardware was no longer available. **The current version compiles and its control logic is tested, but it has not been run on real devices.** The 2025 version is in the Git history.

> [!WARNING]
> The relay and power meter connect to mains electricity, which can kill. This is a student project, not a certified product. Test with the mains disconnected, and have any mains wiring checked by someone qualified.

## Getting started

You need [PlatformIO](https://platformio.org/install) and an MQTT broker, such as Home Assistant's Mosquitto add-on.

1. Copy `include/secrets.example.h` to `include/secrets.h` and fill it in. Git ignores this file.
2. Wire the device as shown in [docs/wiring.md](docs/wiring.md).
3. Build and upload it, using `room-sensors`, `blind-controller` or `appliance-relay`:

   ```
   pio run -e blind-controller -t upload
   ```

4. Join the Wi-Fi network you named in `secrets.h`, open `http://192.168.4.1` and enter your own Wi-Fi details.

The power meter needs one extra step first, to download Analog Devices' library:

```
./scripts/get-ade9000-library.sh
pio run -e power-meter -t upload
```

Check the board type and the calibration notes in [docs/wiring.md](docs/wiring.md#power-meter) before using it.

**To change the Wi-Fi network,** hold the reset button for 3 seconds while the device powers up. If the saved network can't be reached for 30 seconds, the setup page also opens by itself.

## How it works

- **Shared network code.** [`DeviceNetwork`](lib/DeviceNetwork/src) handles Wi-Fi, the setup page and MQTT for all four devices, and reconnects in the background.
- **The blind stops without the network.** The motor runs in its own task, which checks the limit switches every 10 ms even while the network is down.
- **Testable logic.** The blind and button rules in [`ControlLogic`](lib/ControlLogic/src) contain no hardware code, so they are tested on a computer with `pio test -e native`.

## Folders

| Folder | Contents |
|---|---|
| `firmware/` | One program per device |
| `lib/` | Code the devices share |
| `examples/` | Small Arduino sketches for testing one part at a time |
| `home-assistant/` | Example Home Assistant configuration |
| `docs/` | [Wiring](docs/wiring.md), [MQTT messages](docs/mqtt.md) and the [original project idea](docs/original-idea.md) |
| `test/` | Tests for the control logic |

## Known limits

- MQTT messages are not encrypted, so use the devices only on a network you trust.
- Any device that can log in to the broker can control the blind and relay.
- The gas reading is a raw sensor value, not a concentration. **It is not a safety alarm.**
- The blind has no time limit on its movement, so a broken limit switch would not be detected.
