# Screens

Screens are the top-level containers for complete UI views. Each `.xml` file here
defines one screen with a `<screen>` root tag, and the file name becomes the
screen's name. They work much like components — built from widgets and
components, with their own `consts`, `styles`, and `view` — but they take no `api`
parameters and are always created as-is. Navigate between them with
`<screen_load_event>` / `<screen_create_event>` triggers, and mark a screen
`permanent="true"` to keep its state in memory across transitions.

Screens are previewed against the display targets defined in `project.xml`, so
you can verify responsive layouts across resolutions. When exported, each screen
generates a `<name>_create()` function.

```xml
<!-- home.xml -->
<screen>
  <view flex_flow="column">
    <my_header label="Main menu"/>
    <lv_button>
      <lv_label text="Settings"/>
      <screen_load_event screen="settings" trigger="clicked" anim_type="fade"/>
    </lv_button>
  </view>
</screen>
```

Docs: https://lvgl.io/docs/pro/syntax/screens

## Package screens for runtime loading

Install the converters once, then run the packager from the project root.

```sh
python3 -m pip install pypng lz4
npm install --global lv_font_conv@1.5.3
python3 scripts/package_screens.py
```

The script skips `screen_default` and `screen_selector`. It writes
`screens/index.json` and a `manifest.json` in each packaged screen folder.
It removes the screen's generated `_gen.c` and `_gen.h` files from the
package folder.
Use `--output build/screens` for a separate upload tree that includes a copy
of each entry XML. Use `--font-converter /path/to/lv_font_conv` if the
converter is outside your PATH.

The catalog lists display names, byte totals, and manifest paths relative to
the catalog. Each manifest includes the same display name, so
`screen_new_year.xml` appears as New Year in both files. It gives the XML
filename in `entry` and lists relative paths in the `fonts` and `images`
arrays. The binaries sit beside the entry XML and manifest.
`total_size` counts every file in the screen folder, including the manifest.

The packager scans XML references, including named styles and XML components,
for PNG images and bitmap fonts. It also copies assets declared with an
existing LVGL `.bin` source. References computed from values the firmware
supplies at runtime can require additional assets.

Use each asset's filename stem as its XML name. Register the fonts and images
before registering and creating the screen from `entry`. Load font binaries
with `lv_binfont_create()` and register images using their LVGL filesystem paths.
The firmware supplies shared subjects, styles, components, and translations.
