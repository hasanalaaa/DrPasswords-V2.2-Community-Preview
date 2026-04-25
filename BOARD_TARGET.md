# Board Target

This package is locked to:

**LILYGO T-Display-S3 1.9 inch ESP32-S3/ST7789**

## Display Mapping

The firmware uses the TFT_eSPI Setup206 mapping for the LilyGo T-Display-S3:

- Driver: ST7789
- Width: 170
- Height: 320
- Bus: 8-bit parallel
- CS: GPIO6
- DC: GPIO7
- RST: GPIO5
- WR: GPIO8
- RD: GPIO9
- D0: GPIO39
- D1: GPIO40
- D2: GPIO41
- D3: GPIO42
- D4: GPIO45
- D5: GPIO46
- D6: GPIO47
- D7: GPIO48
- Backlight: GPIO38
- Display power enable: GPIO15

## Buttons

- OK / upper button: GPIO0
- BACK / lower button: GPIO14

## Notes

This build intentionally removes multi-board profile selection. It is easier for end users because the default configuration is already correct for the T-Display-S3 1.9 inch board.
