# Wiring Guide – Servo Pan-Tilt Desktop Pet

## Pin Mapping (ESP32-D / HW-394)

| Component | Pin / Wire | ESP32 GPIO | Notes |
| :--- | :--- | :--- | :--- |
| Pan Servo (`MS18`) | Signal (Orange/Yellow) | `GPIO 25` (`D25`) | `< 90°` = Left, `> 90°` = Right |
| Tilt Servo (`MS18`) | Signal (Orange/Yellow) | `GPIO 26` (`D26`) | `< 90°` = Down, `> 90°` = Up |
| OLED `0.96"` (`128x64`, I2C `0x3C`) | `SDA` | `GPIO 21` (`D21`) | I2C data line |
| OLED `0.96"` (`128x64`, I2C `0x3C`) | `SCL` | `GPIO 22` (`D22`) | I2C clock line |
| OLED `0.96"` (`128x64`, I2C `0x3C`) | `VCC` / `GND` | `3V3` / `GND` | `3.3V` logic/power |
| Servos (`Pan` & `Tilt`) | `VCC` (Red) / `GND` (Brown/Black) | `5V` supply / `GND` | Use a dedicated/sufficient supply & common `GND` |

## Power & Mechanical Notes
- **Common Ground (`GND`):** Connect `GND` of the ESP32-D, OLED display, servos, and power supply together.
- **Avoid `3V3` for Servos:** Power servos from a suitable `5V` rail rather than the ESP32's `3.3V` pin.
- **Cardboard Base:** Because the prototype uses a lightweight cardboard body, holding the base down (or weighting it) keeps panning torque from shifting the base.
