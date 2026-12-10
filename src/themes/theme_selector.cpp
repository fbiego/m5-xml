#include "themes/theme_selector.hpp"

#include <LittleFS.h>
#include <WiFi.h>
#include <memory>

#include "globals.hpp"
#include "themes/theme_store.hpp"
#include "xml_thermostat.h"

namespace theme_selector {
namespace {

constexpr char default_id[] = "default";
constexpr char preference_key[] = "theme";
constexpr size_t no_row = static_cast<size_t>(-1);
constexpr uint32_t catalog_retry_ms = 30000;

enum class Job { None, Catalog, Download };
enum class Activation { Success, LoadFailed, SaveFailed };

struct ThemeRow {
  lv_obj_t * button;
  lv_obj_t * status;
};

lv_obj_t * builtin_screen;
lv_obj_t * home;
lv_obj_t * selector;
lv_obj_t * list;
lv_obj_t * catalog_label;
std::vector<theme_store::Theme> themes;
std::vector<ThemeRow> rows;
String active_id = default_id;
String active_scope;
size_t focused = no_row;
size_t downloading = no_row;
int shown_progress = -1;
Job job = Job::None;
bool storage_ready;
bool catalog_attempted;
bool catalog_current;
bool was_online;
uint32_t last_catalog_attempt;

void navigate(bool show_selector) {
  lv_screen_load_anim(show_selector ? selector : home,
                      show_selector ? LV_SCR_LOAD_ANIM_MOVE_LEFT : LV_SCR_LOAD_ANIM_MOVE_RIGHT,
                      300, 0, false);
}

void on_gesture(lv_event_t * event) {
  if (!lv_indev_active()) {
    return;
  }
  const bool on_selector = lv_event_get_current_target(event) == selector;
  const lv_dir_t direction = lv_indev_get_gesture_dir(lv_indev_active());
  if ((!on_selector && direction == LV_DIR_LEFT) || (on_selector && direction == LV_DIR_RIGHT)) {
    navigate(!on_selector);
  }
}

String id_for_row(size_t row) {
  if (!row) {
    return default_id;
  }
  return themes[row - 1].id;
}

void set_row_status(size_t row, const char * status) {
  if (row < rows.size()) {
    lv_label_set_text(rows[row].status, status);
  }
}

void refresh_statuses() {
  for (size_t i = 0; i < rows.size(); ++i) {
    const String id = id_for_row(i);
    if (id == active_id) {
      set_row_status(i, "Selected");
    } else {
      set_row_status(i, !i || theme_store::installed(id) ? "Local" : "Download");
    }
  }
}

const char * screen_body(const char * xml) {
  const char * start = strncmp(xml, "\xef\xbb\xbf", 3) == 0 ? xml + 3 : xml;
  for (;;) {
    start += strspn(start, " \t\r\n");
    if (strncmp(start, "<!--", 4) == 0) {
      const char * end = strstr(start + 4, "-->");
      if (!end) return nullptr;
      start = end + 3;
    } else if (strncmp(start, "<?", 2) == 0) {
      const char * end = strstr(start + 2, "?>");
      if (!end) return nullptr;
      start = end + 2;
    } else {
      break;
    }
  }
  if (strncmp(start, "<screen", 7) != 0 || !start[7] || !strchr(" \t\r\n>", start[7])) {
    return nullptr;
  }
  char quote = 0;
  for (const char * c = start + 7; *c; ++c) {
    if (quote) {
      if (*c == quote) quote = 0;
    } else if (*c == '\'' || *c == '"') {
      quote = *c;
    } else if (*c == '>') {
      return c + 1;
    }
  }
  return nullptr;
}

bool add_asset_tags(String & output, const std::vector<String> & files, bool fonts) {
  if (files.empty()) {
    return true;
  }
  if (!output.concat(fonts ? "<fonts>" : "<images>")) {
    return false;
  }
  for (const String & file : files) {
    const int dot = file.lastIndexOf('.');
    if (!output.concat(fonts ? "<bin as_file=\"true\" name=\"" : "<file name=\"") ||
        !output.concat(file.c_str(), dot) || !output.concat("\" src_path=\"") ||
        !output.concat(file) || !output.concat("\"/>")) {
      return false;
    }
  }
  return output.concat(fonts ? "</fonts>" : "</images>");
}

lv_obj_t * load_cached_screen(const String & id, const String & scope) {
  const String path = theme_store::screen_path(id);
  File file = LittleFS.open(path.c_str());
  if (!file || !file.size() || file.size() > theme_store::max_screen_size) {
    return nullptr;
  }
  const size_t size = file.size();
  std::unique_ptr<char[]> xml(new (std::nothrow) char[size + 1]);
  if (!xml || file.readBytes(xml.get(), size) != size) {
    return nullptr;
  }
  file.close();
  xml[size] = '\0';
  if (strlen(xml.get()) != size) {
    return nullptr;
  }

  theme_store::Assets assets;
  if (!theme_store::read_assets(id, assets)) {
    return nullptr;
  }
  String definition;
  const char * screen_xml = xml.get();
  if (!assets.fonts.empty() || !assets.images.empty()) {
    // Register packaged assets in the screen's own scope before its styles are parsed.
    const char * body = screen_body(xml.get());
    if (!body || !definition.concat(xml.get(), body - xml.get()) ||
        !add_asset_tags(definition, assets.fonts, true) ||
        !add_asset_tags(definition, assets.images, false) || !definition.concat(body)) {
      return nullptr;
    }
    screen_xml = definition.c_str();
  }

  const String asset_path = String("C:") + path.substring(0, path.lastIndexOf('/') + 1);
  lv_xml_set_default_asset_path(asset_path.c_str());
  const lv_result_t registered = lv_xml_register_component_from_data(scope.c_str(), screen_xml);
  lv_obj_t * screen = nullptr;
  if (registered == LV_RESULT_OK &&
      lv_xml_component_scope_is_screen(lv_xml_component_get_scope(scope.c_str()))) {
    screen = lv_xml_create_screen(scope.c_str());
  }
  lv_xml_set_default_asset_path("");
  if (!screen && registered == LV_RESULT_OK) {
    lv_xml_unregister_component(scope.c_str());
  }
  return screen;
}

Activation activate(const String & id, bool save) {
  if (id == active_id) {
    if (save && !prefs.putString(preference_key, id.c_str())) {
      return Activation::SaveFailed;
    }
    lv_screen_load(home);
    return Activation::Success;
  }
  const bool builtin = id == default_id;
  const String scope = builtin ? String() : String("downloaded_theme_") + id;
  lv_obj_t * screen = builtin ? builtin_screen : load_cached_screen(id, scope);
  if (!screen) {
    return Activation::LoadFailed;
  }
  if (save && !prefs.putString(preference_key, id.c_str())) {
    if (!builtin) {
      lv_obj_delete(screen);
      lv_xml_unregister_component(scope.c_str());
    }
    return Activation::SaveFailed;
  }

  if (!builtin) {
    lv_obj_add_event_cb(screen, on_gesture, LV_EVENT_GESTURE, nullptr);
  }
  lv_obj_t * previous = home;
  home = screen;
  lv_screen_load(home);
  if (previous != builtin_screen) {
    lv_obj_delete(previous);
    lv_xml_unregister_component(active_scope.c_str());
  }
  active_id = id;
  active_scope = scope;
  return Activation::Success;
}

void activate_row(size_t row) {
  const String id = id_for_row(row);
  switch (activate(id, true)) {
    case Activation::Success:
      refresh_statuses();
      break;
    case Activation::LoadFailed:
      theme_store::remove_theme(id);
      set_row_status(row, "Load failed");
      break;
    case Activation::SaveFailed:
      set_row_status(row, "Save failed");
      break;
  }
}

void select_row(size_t row) {
  if (row >= rows.size() || job == Job::Download) {
    return;
  }
  const String id = id_for_row(row);
  if (!row || theme_store::installed(id)) {
    activate_row(row);
    return;
  }
  if (!storage_ready) {
    set_row_status(row, "No storage");
  } else if (!WiFi.isConnected()) {
    set_row_status(row, "Offline");
  } else if (job == Job::Catalog) {
    set_row_status(row, "Updating list");
  } else if (theme_store::fetch_theme(themes[row - 1])) {
    downloading = row;
    shown_progress = -1;
    job = Job::Download;
    set_row_status(row, "Starting");
  } else {
    set_row_status(row, "Retry");
  }
}

void row_clicked(lv_event_t * event) {
  const auto row = reinterpret_cast<uintptr_t>(lv_event_get_user_data(event));
  select_row(row);
}

void add_row(const char * name) {
  lv_obj_t * button = theme_item_create(list, name, "");
  if (!button) {
    return;
  }
  // theme_item creates the title and then the status label.
  lv_obj_t * title = lv_obj_get_child(button, 0);
  lv_obj_set_width(title, lv_pct(58));
  lv_label_set_long_mode(title, LV_LABEL_LONG_MODE_DOTS);
  lv_obj_set_style_outline_width(button, 2, LV_STATE_FOCUSED);
  lv_obj_set_style_outline_color(button, lv_color_white(), LV_STATE_FOCUSED);
  lv_obj_add_event_cb(button, row_clicked, LV_EVENT_CLICKED,
                      reinterpret_cast<void *>(static_cast<uintptr_t>(rows.size())));
  rows.push_back({button, lv_obj_get_child(button, 1)});
}

void show_catalog_status(const char * text) {
  lv_label_set_text(catalog_label, text);
  lv_obj_set_hidden(catalog_label, !*text);
}

void rebuild_list() {
  lv_obj_clean(list);
  rows.clear();
  focused = no_row;
  add_row("Default");
  for (const auto & theme : themes) {
    add_row(theme.name.c_str());
  }
  refresh_statuses();
  catalog_label = lv_label_create(list);
  lv_obj_set_width(catalog_label, lv_pct(100));
  show_catalog_status("");
}

void finish_job(theme_store::Result result) {
  const bool success = result == theme_store::Result::Success;
  if (job == Job::Catalog) {
    catalog_current = success && theme_store::accept_catalog(themes);
    if (catalog_current) {
      rebuild_list();
      show_catalog_status(themes.empty() ? "No downloadable themes" : "");
    } else {
      show_catalog_status("Catalog unavailable. Retrying soon");
    }
  } else {
    if (success) {
      if (lv_screen_active() == selector &&
          lv_display_get_screen_loading(lv_display_get_default()) != home) {
        activate_row(downloading);
      } else {
        set_row_status(downloading, "Local");
      }
    } else {
      set_row_status(downloading, "Retry");
    }
    downloading = no_row;
  }
  job = Job::None;
}

} // namespace

void init(lv_obj_t * default_screen, lv_obj_t * selector_screen, bool filesystem_ready) {
  builtin_screen = home = default_screen;
  selector = selector_screen;
  list = lv_obj_find_by_name(selector, "theme_list");
  lv_obj_add_event_cb(home, on_gesture, LV_EVENT_GESTURE, nullptr);
  lv_obj_add_event_cb(selector, on_gesture, LV_EVENT_GESTURE, nullptr);
  lv_screen_load(home);

  storage_ready = filesystem_ready && theme_store::init();
  if (storage_ready) {
    theme_store::read_catalog(themes);
    const String saved = prefs.getString(preference_key, default_id);
    if (theme_store::installed(saved)) {
      activate(saved, false);
    }
  }
  rebuild_list();
  if (!storage_ready) {
    show_catalog_status("Theme storage unavailable");
  } else if (themes.empty()) {
    show_catalog_status("Connect to Wi-Fi to load themes");
  }
}

void update() {
  if (!storage_ready) {
    return;
  }
  const bool online = WiFi.isConnected();
  if (online && !was_online) {
    catalog_current = false;
    catalog_attempted = false;
  }
  was_online = online;

  if (job != Job::None) {
    const auto result = theme_store::result();
    if (result != theme_store::Result::Running) {
      finish_job(result);
    } else if (job == Job::Download) {
      const int progress = theme_store::progress();
      if (progress != shown_progress) {
        shown_progress = progress;
        lv_label_set_text_fmt(rows[downloading].status, "%d%%", progress);
      }
    }
    return;
  }

  const uint32_t now = millis();
  if (online && !catalog_current &&
      (!catalog_attempted || now - last_catalog_attempt >= catalog_retry_ms)) {
    catalog_attempted = true;
    last_catalog_attempt = now;
    if (theme_store::fetch_catalog()) {
      show_catalog_status("Loading theme catalog");
      job = Job::Catalog;
    } else {
      show_catalog_status("Catalog unavailable. Retrying soon");
    }
  }
}

void toggle() {
  navigate(lv_screen_active() != selector);
}

void focus_next() {
  if (lv_screen_active() != selector || rows.empty()) {
    return;
  }
  if (focused != no_row) {
    lv_obj_remove_state(rows[focused].button, LV_STATE_FOCUSED);
  }
  focused = focused == no_row ? 0 : (focused + 1) % rows.size();
  lv_obj_add_state(rows[focused].button, LV_STATE_FOCUSED);
  lv_obj_scroll_to_view_recursive(rows[focused].button, LV_ANIM_ON);
}

void select_focused() {
  if (lv_screen_active() == selector && focused != no_row) {
    select_row(focused);
  }
}

} // namespace theme_selector
