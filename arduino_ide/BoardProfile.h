#pragma once

// Dr. Passwords board target: LILYGO T-Display-S3 1.9 inch
// MCU: ESP32-S3
// Display: ST7789 / ST7789V, 170x320, 8-bit parallel TFT_eSPI Setup206 mapping
// This package is intentionally locked to this board only.

#define DRP_PROFILE_NAME "LILYGO T-Display-S3 1.9"
#define DRP_BOARD_NAME "LILYGO T-Display-S3 1.9 inch ESP32-S3/ST7789"

// Physical buttons on the T-Display-S3 family.
#define DRP_BTN_OK_PIN 0
#define DRP_BTN_BACK_PIN 14

// Landscape UI for the 170x320 panel: width 320, height 170.
#define DRP_TFT_ROTATION 1

// Display power/backlight pins. GPIO15 enables display power when running from battery.
#define DRP_BACKLIGHT_PIN 38
#define DRP_BACKLIGHT_POWER_PIN 15

// TFT_eSPI Setup206_LilyGo_T_Display_S3 pin mapping.
#define DRP_TFT_WIDTH 170
#define DRP_TFT_HEIGHT 320
#define DRP_TFT_CS 6
#define DRP_TFT_DC 7
#define DRP_TFT_RST 5
#define DRP_TFT_WR 8
#define DRP_TFT_RD 9
#define DRP_TFT_D0 39
#define DRP_TFT_D1 40
#define DRP_TFT_D2 41
#define DRP_TFT_D3 42
#define DRP_TFT_D4 45
#define DRP_TFT_D5 46
#define DRP_TFT_D6 47
#define DRP_TFT_D7 48
#define DRP_TFT_BL 38
