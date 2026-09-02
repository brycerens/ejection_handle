# F-16C Ejection Handle

Connects a physical cockpit ejection handle to a Windows PC as a 1-button native USB joystick for DCS World using an ESP32-S2 or ESP32-S3.

## Quick Wiring
* **Eject Switch:** Connect between **GPIO 14** and **GND** (Uses internal pull-up resistor).
* **Simulator Connection:** When playing DCS World, your USB cable must be plugged into the port labeled **"USB"** (Native USB) on the ESP32.

## How It Works
1. Sends 3 rapid button press/release cycles (50ms each)
2. Holds third button press down until the handle is released

---

## Flashing Options

Open your ESP-IDF terminal in VS Code, navigate to your project folder, and choose one of the options below.

### Option A: UART Port
1. Plug your cable into the port labeled **"UART"**.
2. Run these commands:
```cmd
idf.py set-target esp32s3
idf.py build
idf.py -p COM3 flash monitor
```
*(Replace `COM3` with your actual COM port)*

### Option B: Native USB Port
1. Plug your cable into the port labeled **"USB"**.
2. **Hold down the BOOT button** on the board, **press the RESET button once**, then **let go of BOOT**.
3. Run these commands:
```cmd
idf.py set-target esp32s3
idf.py build
idf.py -p COM4 flash monitor
```
*(Replace `COM4` with your actual COM port)*