# ESPverse Boards Template

This PlatformIO project contains board profiles for ESPverse-supported devices.

A specific template can be created at [espverse.com/templates/boards](https://espverse.com/templates/boards). That generator strips out everything except the boards you choose, leaving a smaller project tailored to the selected hardware.

Browse the full ESPverse board catalog at [espverse.com/boards](https://espverse.com/boards).

## Configure Wi-Fi

Copy `include/wifi_networks.example.hpp` to `include/wifi_networks.hpp`, replace the examples with your network names and passwords, then build and upload the firmware. Add a row for each network. Use `""` as the password for an open network. Git ignores the local header. Firmware built with that header contains the credentials, so keep those builds private.

At startup the device tries each configured network in order until it connects. If the connection drops, it tries that network again before moving on to the others. Swipe left on the home screen or press Button A on Core Basic to see the Wi-Fi status in the theme selector.

## Publish and select themes

The default catalog URL points to [lib/xml_thermostat/screens/index.json](lib/xml_thermostat/screens/index.json) on the `main` branch of `fbiego/m5-xml`. Publish the catalog and its packaged screen folders together. If you use a different repository or branch, set `THEME_INDEX_URL` to the raw HTTPS URL of its catalog in the PlatformIO build flags.

The firmware reads the catalog produced by the screen packager. Each catalog entry points to a screen folder's manifest, which lists the XML entry file and the font and image binaries. The folder name identifies the screen in the cache. [Screen packaging instructions](lib/xml_thermostat/screens/README.md)

The selector checks for catalog updates when you open it while connected to Wi-Fi. The cached catalog is available offline. Tap a theme to download or open it. On Core Basic, use Button B to move between themes and Button C to select one. Each row shows its download percentage. Completed themes and the catalog stay in LittleFS under `/themes`. The device saves the selected theme ID in Preferences and restores the cached screen after reboot, including when offline. The built-in Default screen is available if the cached screen cannot load.

Select **Remove downloaded themes** to clear the saved theme files and return to Default. The catalog stays available so you can download themes again.

## Supported Boards

The following boards are currently defined in `platformio.ini`:

| Board | PlatformIO environment |
| --- | --- |
| ELECROW C3 LCD 1.28 | `elecrow-c3-128` |
| ELECROW Crowpanel 2.01" Watch | `elecrow-watch-201` |
| Viewe SmartRing 466x466 AMOLED | `viewe-smartring` |
| Viewe Touch Knob 466x466 AMOLED | `viewe-knob-15` |
| Viewe S3 Round 1.5 466x466 AMOLED | `viewe-s3-15` |
| Viewe Echo Ear 360x360 QSPI LCD | `viewe-echo-ear` |
| Viewe Knob 1.28 240x240 LCD | `viewe-knob-128` |
| Viewe S3 2.8 240x320 LCD | `viewe-s3-28` |
| Viewe S3 3.5 320x480 LCD | `viewe-s3-35` |
| M5 Stack Dial | `m5-dial` |
| M5 Stack Core Basic | `m5-core-basic` |
| M5 Stack Core S3 Lite | `m5-core-s3-lite` |
| M5 Stack Core S3 SE | `m5-core-s3-se` |
| M5 Stack Cardputer | `m5-cardputer` |
| M5 Stack Cardputer Adv | `m5-cardputer-adv` |
| M5 Stack Stick C | `m5-stick-c` |
| M5 Stack Atom S3R | `m5-atom-s3r` |
| M5 StopWatch | `m5-stopwatch` |
| WT32 SC01 Plus | `wt32-sc01-plus` |
| Guition C3 1.28 Inch 240x240 | `guition-2424s012` |
| Guition CYD 2.8 Inch | `guition-2432s028r` |
| Guition S3 4.0 Inch 480x480 | `guition-4848s040c` |
| Waveshare ESP32-S3-Touch-LCD-1.28 | `waveshare-s3-lcd-128` |
| Waveshare ESP32-S3-Touch-LCD-1.69 | `waveshare-s3-lcd-169` |
| ESP32-S3-Touch-AMOLED-2.06 | `waveshare-s3-amoled-206` |
| Webscreen HW Media Lab | `hwlab-webscreen` |

