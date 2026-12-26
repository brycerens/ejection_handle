# Ejection Handle

Connects a physical button to DCS World using an ESP32-S2 or ESP32-S3 via native USB.

[![3D Printed F-16 Ejection Handle - How It Works](https://img.youtube.com/vi/Lbc3bzeiGhE/maxresdefault.jpg)](https://www.youtube.com/watch?v=Lbc3bzeiGhE)

## Wiring
* **Button:** Connect between **GPIO 14** and **GND** (Uses internal pull-up resistor).
* **DCS World:** When using it, your USB cable must be plugged into the port labeled **"USB"** (Native USB) on the ESP32.

## What It Does
1. Sends 3 rapid button press/release cycles (50ms each)
2. Holds third button press down until the handle is released

---

## Flashing
### Option A: UART Port
1. Plug your cable into the **UART** port.
2. Run these commands:
```cmd
idf.py set-target esp32s2
idf.py build
idf.py -p COM3 flash monitor
```
*(Replace `COM3` with your actual COM port)*

### Option B: Native USB Port
1. Plug your cable into the **USB** port.
2. **Hold down the BOOT button** on the board, **press the RESET button**, then **let go of BOOT**.
3. Run these commands:
```cmd
idf.py set-target esp32s2
idf.py build
idf.py -p COM4 flash monitor
```
*(Replace `COM4` with your actual COM port)*
