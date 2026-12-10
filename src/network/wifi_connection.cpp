#include "network/wifi_connection.hpp"

#include <Arduino.h>
#include <WiFi.h>
#include <initializer_list>

namespace {

struct WifiNetwork {
  const char * ssid;
  const char * password;
};

#if __has_include("wifi_networks.hpp")
#include "wifi_networks.hpp"
#else
const std::initializer_list<WifiNetwork> wifi_networks{};
#endif

constexpr uint32_t connect_timeout_ms = 12000;
constexpr uint32_t retry_delay_ms = 15000;
constexpr uint32_t poll_interval_ms = 250;

enum class State { Unconfigured, Connecting, Connected, WaitingToRetry };

State state = State::Unconfigured;
lv_obj_t * label = nullptr;
size_t network_index = 0;
size_t failed_attempts = 0;
uint32_t state_since = 0;
uint32_t last_poll = 0;

const WifiNetwork & current_network() {
  return wifi_networks.begin()[network_index];
}

void connect(uint32_t now, bool reconnecting = false) {
  const WifiNetwork & network = current_network();
  state = State::Connecting;
  state_since = now;
  if (label) {
    lv_label_set_text_fmt(label, reconnecting ? "Wi-Fi: Reconnecting to %s" : "Wi-Fi: Connecting to %s",
                          network.ssid);
  }
  WiFi.begin(network.ssid, network.password);
}

} // namespace

namespace wifi_connection {

void init(lv_obj_t * status_label) {
  label = status_label;
  if (wifi_networks.size() == 0) {
    if (label) {
      lv_label_set_text(label, "Wi-Fi: No networks configured");
    }
    return;
  }

  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.mode(WIFI_STA);
  connect(millis());
}

void update() {
  const uint32_t now = millis();
  if (state == State::Unconfigured || now - last_poll < poll_interval_ms) {
    return;
  }
  last_poll = now;

  switch (state) {
    case State::Connecting:
      if (WiFi.isConnected() && WiFi.SSID() == current_network().ssid) {
        state = State::Connected;
        failed_attempts = 0;
        if (label) {
          lv_label_set_text_fmt(label, "Wi-Fi: Connected to %s", current_network().ssid);
        }
      } else if (now - state_since >= connect_timeout_ms) {
        WiFi.disconnect();
        if (++network_index == wifi_networks.size()) {
          network_index = 0;
        }
        if (++failed_attempts == wifi_networks.size()) {
          state = State::WaitingToRetry;
          state_since = now;
          if (label) {
            lv_label_set_text(label, "Wi-Fi: Disconnected. Retrying soon");
          }
        } else {
          connect(now);
        }
      }
      break;

    case State::Connected:
      if (!WiFi.isConnected()) {
        WiFi.disconnect();
        connect(now, true);
      }
      break;

    case State::WaitingToRetry:
      if (now - state_since >= retry_delay_ms) {
        failed_attempts = 0;
        connect(now);
      }
      break;

    case State::Unconfigured:
      break;
  }
}

} // namespace wifi_connection
