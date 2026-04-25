#pragma once

#include <Arduino.h>
#include <TFT_eSPI.h>

namespace drp {

struct ThemePalette {
  uint16_t bg;
  uint16_t panel;
  uint16_t panelAlt;
  uint16_t text;
  uint16_t muted;
  uint16_t accent;
  uint16_t accent2;
  uint16_t danger;
  uint16_t success;
  uint16_t border;
  uint16_t selection;
};

inline ThemePalette getTheme(uint8_t index) {
  switch (index % 3) {
    case 1:  // Neon cyan
      return {0x0008, 0x08A3, 0x10C5, TFT_WHITE, 0xBDF7, 0x36DF, 0x865F, 0xF965, 0x3FE8, 0x31A6, 0x18E5};
    case 2:  // Warm amber
      return {0x0820, 0x10A2, 0x2104, TFT_WHITE, 0xC638, 0xFDA0, 0xFEA0, 0xF8A5, 0x57E8, 0x4208, 0x2925};
    case 0:
    default:  // Graphite pro
      return {0x0000, 0x0862, 0x10A4, TFT_WHITE, 0xBDF7, 0x7F0F, 0x4E9F, 0xF8A5, 0x3FE8, 0x31A6, 0x18E4};
  }
}

}  // namespace drp
