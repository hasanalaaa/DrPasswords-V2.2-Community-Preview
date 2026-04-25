# Arduino IDE - LILYGO T-Display-S3 1.9 Dedicated Build

PlatformIO is recommended. This folder is included for users who prefer Arduino IDE.

## Target Board

LILYGO T-Display-S3 1.9 inch ESP32-S3/ST7789 only.

## Recommended Arduino IDE Settings

- Board: ESP32S3 Dev Module or LilyGo T-Display-S3 if available
- USB CDC On Boot: Enabled for development
- CPU Frequency: 240 MHz
- Flash Size: 16MB
- Flash Mode: QIO
- PSRAM: OPI PSRAM
- Partition Scheme: 16MB flash / large app if available
- Upload Speed: 921600
- USB Mode: USB-OTG / TinyUSB for USB HID

## TFT_eSPI

The generated single-file sketches include the T-Display-S3 Setup206 TFT_eSPI macros directly, so you normally do not need to edit the TFT_eSPI library setup file.

If your Arduino IDE ignores these macros because of a local TFT_eSPI configuration, enable:

```cpp
#include <User_Setups/Setup206_LilyGo_T_Display_S3.h>
```

inside `TFT_eSPI/User_Setup_Select.h`.

## Upload Recovery

If USB HID mode makes normal upload difficult, hold BOOT, press RESET, release RESET, release BOOT, and upload again.
