/*
   MIT License

  Copyright (c) 2025 Felix Biego

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
  SOFTWARE.

  ______________  _____
  ___  __/___  /_ ___(_)_____ _______ _______
  __  /_  __  __ \__  / _  _ \__  __ `/_  __ \
  _  __/  _  /_/ /_  /  /  __/_  /_/ / / /_/ /
  /_/     /_.___/ /_/   \___/ _\__, /  \____/
                              /____/

*/

#include <Arduino.h>
#include <Preferences.h>
#include <cstdint>
#include <stdlib.h>
#include <timber.h>

#include "display/lvgl_port.hpp"
#include "globals.hpp"
#include "main.h"
#include "network/wifi_connection.hpp"
#include "themes/theme_selector.hpp"

#include <LittleFS.h>

#include "lv_xml/lv_xml.h"

#include "xml_thermostat.h"

Preferences prefs;

static void set_screen_brightness_level(uint8_t value) {
#if BOARD_HAS_CUSTOM_BRIGHTNESS == 1
  board::set_brightness(value);
#else
  tft.setBrightness(value);
#endif
}

void brightness_observer_cb(lv_observer_t * observer, lv_subject_t * subject) {
  if (subject == nullptr) {
    return;
  }
  const uint32_t brightness = lv_subject_get_int(subject);
  set_screen_brightness_level(brightness);
}

void setup() {

  Serial.begin(115200);

  prefs.begin("my-app");

  board::before_display_init();

  const bool filesystem_ready = LittleFS.begin(true);
  Serial.println(filesystem_ready ? "LittleFS initialized" : "LittleFS init failed");

  tft.init();
  tft.initDMA();
  tft.startWrite();
  tft.fillScreen(0x0000);
  set_screen_brightness_level(150);
  board::after_display_init();

#if BOARD_ROTATION_LOCKED == 1 && BOARD_ROTATION_VALUE >= 0
  tft.setRotation(BOARD_ROTATION_VALUE);
#endif

  lvgl_port_init();

  lv_xml_init();

  xml_thermostat_init("");

  lv_subject_add_observer(subject_brightness, brightness_observer_cb, NULL);
  lv_obj_t * screen_main = screen_default_create();
  lv_obj_t * screen_selector = screen_selector_create();
  theme_selector::init(screen_main, screen_selector, filesystem_ready);
  wifi_connection::init(lv_obj_find_by_name(screen_selector, "wifi_state"));

  board::after_ui_init();

  Serial.println("Setup complete");
}

void loop() {
  board::loop();
  if (board::screen_toggle_requested()) {
    theme_selector::toggle();
  }
  if (board::selector_next_requested()) {
    theme_selector::focus_next();
  }
  if (board::selector_select_requested()) {
    theme_selector::select_focused();
  }
  wifi_connection::update();
  theme_selector::update();
  lv_timer_handler();
  delay(5);
}
