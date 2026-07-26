# Pebble watchfaces

This repository contains multiple Pebble watchfaces. Each watchface lives in
its own self-contained directory with its own package metadata, source,
resources, and build output.

## Watchfaces

- [`janta/`](janta/) — a Pebble Round 2 watchface inspired by classic Indian
  mechanical watches, with Devanagari numerals and configurable dial themes.

## Development

Run Pebble and npm commands from the watchface directory:

```sh
cd janta
npm install
pebble build
```
