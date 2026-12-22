#ifndef BOARD_PINS_HPP
#define BOARD_PINS_HPP

// Pins of the Cheap Yellow Display (ESP32-2432S028R) with the ST7789 panel.
// The panel is on the IO_MUX pins of HSPI, the touch controller on pins of
// its own. The same as the ILI9341 unit's (starter/cyd), and as in the
// LovyanGFX setting this board runs with (lgfx_ESP32_2432S028R_ST7789.h).

namespace board::pins {

constexpr int LCD_SCK = 14;
constexpr int LCD_MOSI = 13;
constexpr int LCD_CS = 15;
constexpr int LCD_DC = 2;
constexpr int LCD_BACKLIGHT = 21;  // on when high

constexpr int TOUCH_SCK = 25;
constexpr int TOUCH_MOSI = 32;
constexpr int TOUCH_MISO = 39;  // input only
constexpr int TOUCH_CS = 33;
constexpr int TOUCH_IRQ = 36;  // input only; low while pressed

constexpr int LED_R = 4;  // on when low
constexpr int LED_G = 16;
constexpr int LED_B = 17;

}  // namespace board::pins

#endif
