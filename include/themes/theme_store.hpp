#pragma once

#include <Arduino.h>
#include <vector>

namespace theme_store {

constexpr size_t max_screen_size = 65536;

struct Theme {
  String id;
  String name;
  size_t total_size;
};

struct Assets {
  std::vector<String> fonts;
  std::vector<String> images;
};

enum class Result { Idle, Running, Success, Failed };

bool init();
bool read_catalog(std::vector<Theme> & themes);
bool accept_catalog(std::vector<Theme> & themes);
bool fetch_catalog();
bool fetch_theme(const Theme & theme);
Result result();
int progress();
bool valid_id(const String & id);
bool installed(const String & id);
String screen_path(const String & id);
bool read_assets(const String & id, Assets & assets);
void remove_theme(const String & id);
bool remove_downloaded_themes();

} // namespace theme_store
