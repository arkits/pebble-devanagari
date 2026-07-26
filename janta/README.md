# Janta

An analog Pebble watchface inspired by classic Indian mechanical watches. It is built
for Pebble Round 2 (`gabbro`) and uses Devanagari hour numerals, tapered metal
hands, a red seconds hand, a Devanagari date, and six configurable dial themes.

## Features

- Devanagari numerals from `१` through `१२`
- Devanagari day-of-month display
- Long triangular hour and minute hands with counterweight tails and metal bevels
- Topmost red seconds hand that passes over the date and dial text
- Ivory, black, saffron, turquoise, burgundy, and navy color schemes
- Clay settings page in the Pebble mobile app
- Theme persistence using Pebble persistent storage
- Native vector drawing for a crisp round dial

## Requirements

- Pebble SDK 4.x with `gabbro` support
- Node.js and npm, used by the SDK to bundle PebbleKit JS
- A Pebble Round 2 emulator or device

Install JavaScript dependencies after cloning:

```sh
npm install
```

## Build and run

Build the `.pbw` package:

```sh
pebble build
```

Install it in the Gabro emulator:

```sh
pebble install --emulator gabbro
```

Capture an emulator screenshot:

```sh
pebble screenshot --emulator gabbro
```

The finished package is written to `build/janta.pbw`.

To install on a paired physical watch:

```sh
pebble install --phone <phone-ip>
```

## Settings

Open the gear icon beside **Janta** in the Pebble mobile app. The
settings page provides six color schemes:

- **Light** — white dial, black markings, and silver hands
- **Dark** — black dial, white markings, and inverted hands
- **Saffron** — warm golden dial inspired by the yellow Janta
- **Turquoise** — aqua dial with dark markings
- **Burgundy** — wine-red dial with pale markings
- **Navy** — deep blue dial with pale markings

Press **Save theme** to send the selection to the watch. The C app receives the
`Theme` AppMessage, applies it immediately, and stores it so it survives app
restarts.

For emulator development, open the configuration page with:

```sh
pebble emu-app-config --emulator gabbro
```

## Project structure

```text
src/c/devanagari-dial.c                         Dial rendering, time updates, themes
src/pkjs/index.js                               Clay initialization
src/pkjs/config.js                              Settings-page definition
resources/fonts/JantaDial-Bold.ttf              Bundled dial font
tools/build-janta-dial-font.py                  Reproducible font build script
tools/font-sources/NotoSansDevanagari-Bold.ttf  Source for numeral outlines
package.json                                    App metadata, resources, message keys
wscript                                         Pebble build rules
```

The font resource is subsetted at build time to the Devanagari glyphs used by
the dial, keeping the watch resource footprint small.

## Rendering architecture

The root window contains these elements from back to front:

1. Dial layer: background and minute indices
2. Text layers: hour numerals, जनता wordmark, and date
3. Hand layer: hour and minute hands above all dial text
4. Seconds layer: red sweep hand and center pin

The separate hand layers are intentional. They ensure every hand remains
visible when it crosses the date or a numeral, with the red seconds hand
always topmost.

The watchface subscribes to `SECOND_UNIT` through `TickTimerService`. Each tick
updates the hand geometry, while the date is regenerated only when the day
changes.

## References

- [Your First Watchface](https://developer.repebble.com/tutorials/watchface-tutorial/part1/)
- [Adding a settings page](https://developer.repebble.com/tutorials/watchface-tutorial/part6/)
- [RePebble developer documentation](https://developer.repebble.com/)

`NotoSansDevanagari-Bold.ttf` is from the Noto family and is distributed under
its applicable open font license.
