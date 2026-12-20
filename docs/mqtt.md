# MQTT messages

Topics and field names are the same as in the 2025 version.

| Topic | Direction | Message |
|---|---|---|
| `home/sensors` | From device, every 3 s | `{"gas_value": 120, "temperature": 21.5, "humidity": 48, "luminousity": 310.8}` |
| `eneida/01/power` | From device, every 2 s | `{"airms": 1.235, ..., "VaRMS": 230.1, ..., "Awatt": 284.1, ...}` |
| `esp32/blind/set` | To device | `UP`, `DOWN` or `STOP` |
| `esp32/blind/state` | From device | `{"blind_state": "UP"}` or `"DOWN"` |
| `esp32/appliance/set` | To device | `ON` or `OFF` |
| `esp32/appliance/state` | From device | `{"appliance_state": "ON"}` or `"OFF"` |

## Notes

- **Sensor readings:** if a sensor can't be read, its fields are left out of the message. `gas_value` is a raw reading from 0 to 1023, and `luminousity` (original spelling) is in lux.
- **Power readings:** there is one field per phase (A, B and C). Current (`airms`, `birms`, `cirms`) is in amps, voltage (`VaRMS`, `VbRMS`, `VcRMS`) in volts and power (`Awatt`, `Bwatt`, `Cwatt`) in watts.
- **Blind state:** it is sent only when the blind reaches an end, or when a button is pressed while it is already there. Stopping part-way sends nothing.
- **Appliance state:** it is sent after every change and each time the device reconnects.
