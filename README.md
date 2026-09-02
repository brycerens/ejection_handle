# F-16C Ejection Handle Interface

This project configures an ESP32 to act as a native USB 1-button joystick. It connects a physical cockpit ejection handle to a Windows PC for use in Digital Combat Simulator (DCS World).

## Hardware Specifications

* **Microcontroller:** ESP32-S2 or ESP32-S3 (boards with native USB-OTG support).
* **USB Stack:** ESP-IDF TinyUSB component.
* **USB Device Name:** F-16C Ejection Handle (Manufacturer: Bryce Rensberger)
* **USB IDs:** VID 0xF16C / PID 0x0001

## Wiring and Pin Assignment

| Component | Pin | Mode | Connection |
| :--- | :--- | :--- | :--- |
| **Handle Switch** | **GPIO 14** | `INPUT_PULLUP` | Connect switch terminals between GPIO 14 and GND. |

* **Handle at rest:** Switch is open (Pin reads HIGH via internal resistor).
* **Handle pulled:** Switch closes (Pin driven LOW to ground).

## Folder Structure

```text
eject_handle/
├── main/
│   ├── CMakeLists.txt        # Local build rules
│   ├── idf_component.yml    # Downloads the TinyUSB driver dependency
│   └── main.c               # Main code and USB descriptors
├── .gitignore                # Prevents Git from uploading the build folder
├── CMakeLists.txt            # Global project build configuration
└── README.md                 # This file
```

## How the Code Works

To make sure DCS never misses an ejection command due to frame rate drops, the code uses a specific pulse sequence:

1. **Debounce Filter:** A hardware interrupt on GPIO 14 catches the handle pull and applies a 20ms lockout window to stop physical switch bounce.
2. **The Triple Pulse:** Once a true pull is detected, the ESP32 automatically sends two rapid button presses (Press -> Release -> Press -> Release, 50ms each) to clear any stuck simulator inputs.
3. **Continuous Hold:** Right after the pulses, it holds Joystick Button 1 down for as long as you keep the physical handle pulled.
4. **Release:** When you release the handle and the switch opens, the joystick button releases back to zero.

## How to Build and Flash

Open your ESP-IDF terminal in VS Code and run these commands from the project root directory (`eject_handle/`):

```cmd
:: Set your target chip (use esp32s2 or esp32s3)
idf.py set-target esp32s3

:: Compile the code
idf.py build

:: Flash the code and open the serial monitor (Replace COM3 with your actual port)
idf.py -p COM3 flash monitor
```
