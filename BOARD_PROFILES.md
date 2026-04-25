# Board Profile

This package has one hardware profile only:

```cpp
DRP_PROFILE_NAME = "LILYGO T-Display-S3 1.9"
```

GPIO mapping:

| Function | GPIO |
|---|---:|
| OK / BOOT button | 0 |
| BACK / user key | 14 |
| TFT CS | 6 |
| TFT DC | 7 |
| TFT RST | 5 |
| TFT WR | 8 |
| TFT RD | 9 |
| TFT D0 | 39 |
| TFT D1 | 40 |
| TFT D2 | 41 |
| TFT D3 | 42 |
| TFT D4 | 45 |
| TFT D5 | 46 |
| TFT D6 | 47 |
| TFT D7 | 48 |
| TFT backlight PWM | 38 |
| Display power gate | 15 |

The TFT configuration matches TFT_eSPI `Setup206_LilyGo_T_Display_S3`.
