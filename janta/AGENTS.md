# AGENTS.md

## Scope

These instructions apply to the Janta watchface directory. This is a Pebble C
watchface targeting Pebble Round 2 (`gabbro`). Preserve that target unless a
user explicitly requests support for another platform.

## Product intent

Maintain the visual character of a classic Indian mechanical watch:

- Round white or black dial
- Large upright Devanagari numerals close to the outer index ring
- Fine minute marks and stronger five-minute marks
- Long tapered triangular hour and minute hands
- Red seconds hand above all dial content
- Restrained, mechanical-watch styling rather than digital UI styling

## Important files

- `src/c/devanagari-dial.c`: all native rendering, time, persistence, and
  AppMessage handling
- `src/pkjs/config.js`: Clay settings schema
- `src/pkjs/index.js`: Clay startup
- `package.json`: Gabro target, configurable capability, message keys, font
  resource, and npm dependencies
- `resources/fonts/JantaDial-Bold.ttf`: bundled numeral font
- `tools/build-janta-dial-font.py`: reproducible font build script
- `tools/font-sources/NotoSansDevanagari-Bold.ttf`: numeral outline source

## Rendering constraints

- Keep the numeral circle near the edge. Check all two-digit labels (`१०`,
  `११`, and `१२`) for clipping after changing font size or radius.
- Preserve layer order. The seconds hand has its own layer added last so it
  renders above the date and numerals.
- Keep hour/minute hands on their dedicated layer above all dial text, with the
  seconds-hand layer above them.
- Use Pebble drawing APIs and integer trig (`sin_lookup`, `cos_lookup`) rather
  than floating point.
- Theme colors must be obtained through the existing foreground/background
  helpers. Do not hard-code black or white for theme-sensitive dial elements.
- Shadows should remain subtly offset down and right; they must work on both
  light and dark backgrounds.

## Settings constraints

- Settings use `@rebble/clay` and the `Theme` message key.
- Update `package.json`, `src/pkjs/config.js`, and the C inbox handler together
  when adding a setting.
- Provide safe defaults before reading persistent data.
- Validate values received from AppMessage before storing them.
- Apply settings immediately and persist them across restarts.
- Retain the `configurable` capability or the mobile-app gear icon disappears.

## Development workflow

After source, resource, configuration, or manifest changes:

```sh
npm install
pebble clean
pebble build
pebble install --emulator gabbro
pebble screenshot --emulator gabbro
```

Incremental `pebble build` is sufficient for small C-only edits, but use a
clean build after changing resources, message keys, dependencies, or
`package.json`.

Visually inspect the screenshot. A successful compiler run is not enough for
layout changes on the round display. Check numeral clipping, hand geometry,
center alignment, theme contrast, and whether the seconds hand crosses text
without being masked.

To send a theme directly during emulator testing, first read the generated key
number from `build/js/message_keys.json`, then use:

```sh
pebble send-app-message --emulator gabbro --int <theme-key>=0
pebble send-app-message --emulator gabbro --int <theme-key>=1
```

Test both themes whenever drawing colors or text-layer backgrounds change.

## Code quality

- Match every Pebble `_create()`/font load with the corresponding destroy or
  unload call.
- Keep persistent strings alive for as long as their `TextLayer` uses them.
- Avoid heap allocation in tick and layer update callbacks.
- Keep callbacks short; redraw only layers affected by an update.
- Build with no new compiler errors or warnings attributable to application
  code.
