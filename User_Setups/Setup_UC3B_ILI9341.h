// Reference assembly confirmed by the owner on 2026-12-03. Logical indices.
#define USER_SETUP_INFO "UC3Bduino ILI9341 12MHz"
#define ILI9341_DRIVER
#define TFT_WIDTH 240
#define TFT_HEIGHT 320
#ifndef TFT_MOSI
#define TFT_MOSI MOSI
#endif
#ifndef TFT_MISO
#define TFT_MISO MISO // May be -1 for a write-only assembly.
#endif
#ifndef TFT_SCLK
#define TFT_SCLK SCK
#endif
#ifndef TFT_CS
#define TFT_CS SS
#endif
#ifndef TFT_DC
#define TFT_DC A0
#endif
#ifndef TFT_RST
#define TFT_RST A1
#endif
// Backlight circuitry unspecified, left unmanaged by this setup.
// A custom setup can define TFT_BL and TFT_BACKLIGHT_ON for confirmed wiring.
#ifndef SPI_FREQUENCY
#define SPI_FREQUENCY 1000000
#endif
#define SPI_READ_FREQUENCY 1000000
#define LOAD_GLCD
#define DISABLE_ALL_LIBRARY_WARNINGS

#ifndef UC3B_TFT_ROTATION
#define UC3B_TFT_ROTATION 0
#endif
