# Compatibility

This package is compatible only with:

**LILYGO T-Display-S3 1.9 inch ESP32-S3/ST7789 170x320**

Expected hardware:

- ESP32-S3R8
- 16MB flash
- 8MB OPI PSRAM
- ST7789 / ST7789V display
- 170x320 resolution
- 8-bit parallel TFT bus
- BOOT button on GPIO0
- User key on GPIO14
- Backlight PWM on GPIO38
- Display power gate on GPIO15

Not supported by this package:

- ESP32 boards without native USB HID
- ESP32-C3 boards
- Older T-PicoC3 RP2040 + ESP32-C3 boards
- 1.14 inch T-Display boards
- AMOLED T-Display variants
- Boards with different TFT pins or display controller
