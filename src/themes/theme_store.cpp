#include "themes/theme_store.hpp"

#include <LittleFS.h>
#include <WiFi.h>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <ctime>
#include <memory>
#include <utility>

#include <cJSON.h>
#include <esp_http_client.h>

// Arduino's WiFiClientSecure shadows the ESP-IDF certificate bundle header.
extern "C" esp_err_t esp_crt_bundle_attach(void * config);

#ifndef THEME_INDEX_URL
#define THEME_INDEX_URL "https://raw.githubusercontent.com/fbiego/m5-xml/main/lib/xml_thermostat/screens/index.json"
#endif

namespace theme_store {
namespace {

constexpr char directory[] = "/themes";
constexpr char catalog_path[] = "/themes/index.json";
constexpr char catalog_download[] = "/themes/.index.tmp";
constexpr char download_dir[] = "/themes/.download";
constexpr char screen_file[] = "/screen.xml";
constexpr char manifest_file[] = "/manifest.json";
constexpr size_t max_catalog_size = 16384;
constexpr size_t max_asset_size = 1024 * 1024;

std::atomic<Result> job_result{Result::Idle};
std::atomic<int> job_progress{0};

bool safe_name(const String & value, size_t max_length, bool allow_dot) {
  if (!value.length() || value.length() > max_length || value[0] == '.') {
    return false;
  }
  for (size_t i = 0; i < value.length(); ++i) {
    const unsigned char c = value[i];
    if (!(std::isalnum(c) || c == '-' || c == '_' || (allow_dot && c == '.'))) {
      return false;
    }
  }
  return true;
}

String theme_dir(const String & id) {
  return String(directory) + "/" + id;
}

bool remove_folder(const String & path) {
  File folder = LittleFS.open(path);
  if (!folder || !folder.isDirectory()) {
    return false;
  }
  std::vector<String> files;
  for (String name = folder.getNextFileName(); name.length(); name = folder.getNextFileName()) {
    files.push_back(std::move(name));
  }
  folder.close();
  for (const String & file : files) {
    LittleFS.remove(file.c_str());
  }
  return LittleFS.rmdir(path.c_str());
}

using Json = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;

Json read_json(const String & path) {
  Json json(nullptr, cJSON_Delete);
  File file = LittleFS.open(path.c_str());
  if (!file || !file.size() || file.size() > max_catalog_size) {
    return json;
  }
  const size_t size = file.size();
  std::unique_ptr<char[]> data(new (std::nothrow) char[size + 1]);
  if (!data || file.readBytes(data.get(), size) != size) {
    return json;
  }
  data[size] = '\0';
  if (strlen(data.get()) == size) {
    json.reset(cJSON_ParseWithOpts(data.get(), nullptr, true));
  }
  return json;
}

String json_string(const cJSON * object, const char * key) {
  return cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(object, key));
}

size_t package_size(const cJSON * object) {
  const auto * total = cJSON_GetObjectItemCaseSensitive(object, "total_size");
  constexpr size_t max_package_size = 32 * max_asset_size + max_screen_size + max_catalog_size;
  if (!cJSON_IsNumber(total) || total->valueint <= 0 || total->valuedouble != total->valueint ||
      static_cast<size_t>(total->valueint) > max_package_size) {
    return 0;
  }
  return total->valueint;
}

bool read_index(const char * path, std::vector<Theme> & themes) {
  const auto json = read_json(path);
  const cJSON * entries = cJSON_GetObjectItemCaseSensitive(json.get(), "screens");
  if (!cJSON_IsArray(entries) || cJSON_GetArraySize(entries) > 32) {
    return false;
  }

  std::vector<Theme> parsed;
  const cJSON * entry;
  cJSON_ArrayForEach(entry, entries) {
    const String manifest = json_string(entry, "manifest");
    const int slash = manifest.indexOf('/');
    if (slash <= 0 || manifest.substring(slash) != manifest_file) {
      return false;
    }
    Theme theme{manifest.substring(0, slash), json_string(entry, "name"), package_size(entry)};
    if (!valid_id(theme.id) || !theme.name.length() || theme.name.length() > 48 || !theme.total_size) {
      return false;
    }
    for (const Theme & existing : parsed) {
      if (existing.id == theme.id) {
        return false;
      }
    }
    parsed.push_back(std::move(theme));
  }
  themes = std::move(parsed);
  return true;
}

struct Manifest {
  String entry;
  size_t total_size;
  Assets assets;
};

bool read_asset_list(const cJSON * json, const char * key, std::vector<String> & files) {
  const cJSON * entries = cJSON_GetObjectItemCaseSensitive(json, key);
  if (!cJSON_IsArray(entries) || cJSON_GetArraySize(entries) > 16) {
    return false;
  }
  const cJSON * item;
  cJSON_ArrayForEach(item, entries) {
    String file = cJSON_GetStringValue(item);
    if (!safe_name(file, 64, true) || !file.endsWith(".bin")) {
      return false;
    }
    for (const String & existing : files) {
      if (existing == file) {
        return false;
      }
    }
    files.push_back(std::move(file));
  }
  return true;
}

bool read_manifest(const String & path, Manifest & manifest) {
  const auto json = read_json(path);
  manifest.entry = json_string(json.get(), "entry");
  manifest.total_size = package_size(json.get());
  return manifest.total_size && safe_name(manifest.entry, 64, true) &&
         manifest.entry.endsWith(".xml") &&
         read_asset_list(json.get(), "fonts", manifest.assets.fonts) &&
         read_asset_list(json.get(), "images", manifest.assets.images);
}

struct Transfer {
  File file;
  size_t limit;
  size_t * package_received;
  size_t package_total;
  size_t received;
  bool failed;
};

esp_err_t receive_data(esp_http_client_event_t * event) {
  if (event->event_id != HTTP_EVENT_ON_DATA) {
    return ESP_OK;
  }
  auto & transfer = *static_cast<Transfer *>(event->user_data);
  if (esp_http_client_get_status_code(event->client) != 200 || transfer.failed) {
    return ESP_OK;
  }

  const size_t size = event->data_len;
  const int length = esp_http_client_get_content_length(event->client);
  if ((length > 0 && static_cast<size_t>(length) > transfer.limit) ||
      size > transfer.limit - transfer.received ||
      transfer.file.write(static_cast<const uint8_t *>(event->data), size) != size) {
    transfer.failed = true;
    return ESP_FAIL;
  }
  transfer.received += size;
  if (transfer.package_received) {
    *transfer.package_received += size;
    const size_t percent = *transfer.package_received * 100 / transfer.package_total;
    job_progress.store(std::max(job_progress.load(), static_cast<int>(std::min<size_t>(99, percent))));
  }
  return ESP_OK;
}

bool download(const String & url, const String & path, size_t limit,
              size_t * received = nullptr, size_t total = 0) {
  if (!url.startsWith("https://") || !WiFi.isConnected()) {
    return false;
  }
  Transfer transfer{LittleFS.open(path.c_str(), "w"), limit, received, total, 0, false};
  if (!transfer.file) {
    return false;
  }

  esp_http_client_config_t config{};
  config.url = url.c_str();
  config.timeout_ms = 8000;
  config.disable_auto_redirect = true;
  config.crt_bundle_attach = esp_crt_bundle_attach;
  config.event_handler = receive_data;
  config.user_data = &transfer;
  auto client = esp_http_client_init(&config);
  bool success = false;
  if (client) {
    success = esp_http_client_perform(client) == ESP_OK &&
              esp_http_client_get_status_code(client) == 200 &&
              esp_http_client_is_complete_data_received(client) &&
              transfer.received > 0 && !transfer.failed;
    esp_http_client_cleanup(client);
  }
  transfer.file.close();
  if (success) {
    File saved = LittleFS.open(path.c_str());
    success = saved && saved.size() == transfer.received;
  }
  if (!success) {
    LittleFS.remove(path.c_str());
  }
  return success;
}

bool download_theme(const Theme & theme) {
  const String index_url = THEME_INDEX_URL;
  const int slash = index_url.lastIndexOf('/');
  if (slash <= 8) {
    return false;
  }
  const String base = index_url.substring(0, slash + 1) + theme.id;
  const String staged = download_dir;
  remove_folder(staged);
  if (!LittleFS.mkdir(staged.c_str())) {
    return false;
  }

  size_t received = 0;
  Manifest manifest{};
  bool success = download(base + manifest_file, staged + manifest_file, max_catalog_size,
                          &received, theme.total_size) &&
                 read_manifest(staged + manifest_file, manifest) &&
                 download(base + "/" + manifest.entry, staged + screen_file, max_screen_size,
                          &received, manifest.total_size);
  for (const auto * assets : {&manifest.assets.fonts, &manifest.assets.images}) {
    for (const String & file : *assets) {
      if (!success) {
        break;
      }
      // A binary with the same name in both lists comes from the same URL.
      if (!LittleFS.exists((staged + "/" + file).c_str())) {
        success = download(base + "/" + file, staged + "/" + file, max_asset_size,
                           &received, manifest.total_size);
      }
    }
  }
  if (success) {
    success = LittleFS.rename(download_dir, theme_dir(theme.id).c_str());
  }
  if (success) {
    job_progress.store(100);
  }
  if (!success) {
    remove_folder(download_dir);
  }
  return success;
}

void worker(void * argument) {
  std::unique_ptr<Theme> theme(static_cast<Theme *>(argument));
  // Start time sync before the HTTPS request so TLS can check certificate dates.
  if (time(nullptr) < 1700000000) {
    configTime(0, 0, "pool.ntp.org", "time.google.com");
    const uint32_t start = millis();
    while (time(nullptr) < 1700000000 && WiFi.isConnected() && millis() - start < 4500) {
      vTaskDelay(pdMS_TO_TICKS(100));
    }
  }
  const bool success = theme ? download_theme(*theme)
                             : download(THEME_INDEX_URL, catalog_download, max_catalog_size);
  theme.reset();
  job_result.store(success ? Result::Success : Result::Failed);
  vTaskDelete(nullptr);
}

bool start(Theme * theme) {
  if (job_result.load() == Result::Running) {
    delete theme;
    return false;
  }
  job_progress.store(0);
  job_result.store(Result::Running);
  if (xTaskCreate(worker, "theme download", 8192, theme, 1, nullptr) != pdPASS) {
    delete theme;
    job_result.store(Result::Failed);
    return false;
  }
  return true;
}

} // namespace

bool init() {
  return LittleFS.exists(directory) || LittleFS.mkdir(directory);
}

bool read_catalog(std::vector<Theme> & themes) {
  return read_index(catalog_path, themes);
}

bool accept_catalog(std::vector<Theme> & themes) {
  std::vector<Theme> downloaded;
  if (!read_index(catalog_download, downloaded) || !LittleFS.rename(catalog_download, catalog_path)) {
    LittleFS.remove(catalog_download);
    return false;
  }
  themes = std::move(downloaded);
  return true;
}

bool fetch_catalog() {
  return start(nullptr);
}

bool fetch_theme(const Theme & theme) {
  auto copy = new (std::nothrow) Theme(theme);
  return copy && start(copy);
}

Result result() {
  return job_result.load();
}

int progress() {
  return job_progress.load();
}

bool valid_id(const String & id) {
  return safe_name(id, 48, false) && id != "default";
}

bool installed(const String & id) {
  return valid_id(id) && LittleFS.exists(screen_path(id).c_str());
}

String screen_path(const String & id) {
  return theme_dir(id) + screen_file;
}

bool read_assets(const String & id, Assets & assets) {
  const String folder = theme_dir(id);
  const String path = folder + manifest_file;
  if (!LittleFS.exists(path.c_str())) {
    // Older cached screens can declare their assets directly in XML.
    return true;
  }
  Manifest manifest{};
  if (!read_manifest(path, manifest)) {
    return false;
  }
  for (const auto * files : {&manifest.assets.fonts, &manifest.assets.images}) {
    for (const String & file : *files) {
      if (!LittleFS.exists((folder + "/" + file).c_str())) {
        return false;
      }
    }
  }
  assets = std::move(manifest.assets);
  return true;
}

void remove_theme(const String & id) {
  if (valid_id(id)) {
    remove_folder(theme_dir(id));
  }
}

bool remove_downloaded_themes() {
  File folder = LittleFS.open(directory);
  if (!folder || !folder.isDirectory()) {
    return false;
  }

  std::vector<String> downloads;
  bool is_directory = false;
  for (String path = folder.getNextFileName(&is_directory); path.length();
       path = folder.getNextFileName(&is_directory)) {
    const String id = path.substring(path.lastIndexOf('/') + 1);
    if (is_directory && (valid_id(id) || path == download_dir)) {
      downloads.push_back(std::move(path));
    }
  }
  folder.close();

  bool removed = true;
  for (const String & path : downloads) {
    if (!remove_folder(path)) {
      removed = false;
    }
  }
  return removed;
}

} // namespace theme_store
