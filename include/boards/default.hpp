#pragma once

/*********************
 *      DEFINES
 *********************/
// screen configs
#define SCREEN_WIDTH 240
#define SCREEN_HEIGHT 240
#define OFFSET_X 0
#define OFFSET_Y 0
#define RGB_ORDER false

// touch
#define TOUCH_SDA 21
#define TOUCH_SCL 22
#define TOUCH_IRQ 14
#define TOUCH_RST 5

// display
#define TFT_SPI_HOST VSPI_HOST

#define TFT_SCLK 18
#define TFT_MOSI 23
#define TFT_MISO -1
#define TFT_DC 4
#define TFT_CS 15
#define TFT_RST 13

#define TFT_BL 2


#define LV_BUFFER_SIZE (SCREEN_WIDTH * 100)
#define LV_BUFFER_COUNT 2


#define USE_DYNAMIC_BUFFERS 0
#define BUFFER_FLAGS -1

#define BOARD_OEM "Guition"
#define BOARD_NAME "Generic"
#define DISPLAY_TYPE "LCD"
#define BOARD_HAS_TOUCH 1

/*********************
 *      INCLUDES
 *********************/
#include "displays/display_wrapper.hpp"
#include "displays/panels/gc9a01_spi.hpp"
#include "displays/touch/lovyan_cst816s.hpp"

/*********************
 *      TYPEDEFS
 *********************/
using BoardDisplay =
    display::DisplayWrapper<GC9A01SpiPanel, LovyanCST816STouch>;
extern BoardDisplay tft;

#include "boards/common.hpp"

/*********************
 *      BOARD HOOKS
 *********************/
namespace board {
inline void before_display_init(void) {}
inline void after_display_init(void) {}
inline void after_ui_init(void) {}
inline bool wakeup_activity(void) { return false; }
inline bool screen_toggle_requested(void) { return false; }
inline bool selector_next_requested(void) { return false; }
inline bool selector_select_requested(void) { return false; }
inline void loop(void) {}
} // namespace board
