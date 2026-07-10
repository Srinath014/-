// =============================================================================
// User_Setup.h  —  TFT_eSPI configuration for ILI9488 3.5" SPI TFT on ESP32
// =============================================================================
// INSTALLATION INSTRUCTIONS:
// 1. Locate your TFT_eSPI library folder, normally at:
//      Windows: Documents\Arduino\libraries\TFT_eSPI
//      Mac/Linux: ~/Arduino/libraries/TFT_eSPI
// 2. Open the file "User_Setup_Select.h" inside that folder.
// 3. Comment out the line that includes the default setup:
//      // #include <User_Setup.h>
// 4. Replace the existing "User_Setup.h" in the TFT_eSPI folder with THIS file
//    (back up the original first if you want to keep it).
// 5. Re-compile. No changes are needed elsewhere in the library.
// =============================================================================

#define USER_SETUP_INFO "User_Setup - ILI9488 ESP32 Machine Health Monitor"

// ---------------- Driver ----------------
#define ILI9488_DRIVER

// ---------------- Display resolution ----------------
#define TFT_WIDTH  320
#define TFT_HEIGHT 480

// ---------------- ESP32 pin mapping ----------------
#define TFT_MISO 19
#define TFT_MOSI 23
#define TFT_SCLK 18
#define TFT_CS   15   // Chip select
#define TFT_DC    2   // Data/Command
#define TFT_RST   4   // Reset
// TFT_LED is wired directly to 3.3V (always on), no GPIO control pin needed

// ---------------- Touch (XPT2046) ----------------
// Touch chip select only — touch shares the same SPI bus (MOSI23/MISO19/SCK18)
#define TOUCH_CS 33

// ---------------- Fonts ----------------
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF
#define SMOOTH_FONT

// ---------------- SPI frequency ----------------
#define SPI_FREQUENCY       27000000
#define SPI_READ_FREQUENCY  20000000
#define SPI_TOUCH_FREQUENCY  2500000

// ---------------- SPI port ----------------
#define USE_HSPI_PORT