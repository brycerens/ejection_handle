# F-16C Ejection Handle

Connects a physical cockpit ejection handle to DCS World using an ESP32-S2 or ESP32-S3.

## Wiring
* **Eject Switch:** Connect between **GPIO 14** and **GND** (Uses internal pull-up resistor).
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
idf.py set-target esp32s3
idf.py build
idf.py -p COM flash monitor
```
*(Replace `COM` with your actual COM port)*

### Option B: Native USB Port
1. Plug your cable into the **USB** port.
2. **Hold down the BOOT button** on the board, **press the RESET button**, then **let go of BOOT**.
3. Run these commands:
```cmd
idf.py set-target esp32s3
idf.py build
idf.py -p COM flash monitor
```
*(Replace `COM` with your actual COM port)*