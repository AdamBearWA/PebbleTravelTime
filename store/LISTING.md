# Appstore listing — Travel Time

Copy these fields into the Core Devices developer dashboard
(<https://developer.repebble.com/dashboard>) when publishing. Screenshots live
in `store/screenshots/`; the release binary is `build/PebbleTravelTime.pbw`.

## Core fields

| Field | Value |
|---|---|
| Title | **Travel Time** |
| Type / Category | Watchface |
| UUID | `d1f9c2a4-7b3e-4f6a-9c2d-8e5a1b0f3c77` |
| Developer | AdamBearWA |
| Version | 1.4.2 (see `package.json`) |
| Binary (`.pbw`) | `build/PebbleTravelTime.pbw` |
| Source URL | <https://github.com/AdamBearWA/PebbleTravelTime> |

## Tagline (short blurb)

> Your local time, your cities, and your heartbeat — at a glance.

## Description

Travel Time keeps you grounded across time zones. A big, high-contrast clock
shows your current local time, and a clean list of city times — anywhere in the
world — fills the rest of the face. On watches with a heart-rate sensor, your
live heart rate sits just above the clock.

Add cities by searching the full time-zone database right from your phone (no
fixed list): type "Tokyo", "New York", "Paris"… tap to add, rename to taste,
remove with a tap. City times are DST-aware and stay correct as you travel.

**Features**

- Large, white local-time clock (24h or 12h — follows your watch setting)
- Live heart rate above the clock on Pebble Time 2 and Pebble 2 (the models with
  a heart-rate sensor); on Pebble Time 2 the heart takes your accent colour and
  grows to fill the space when you are tracking fewer cities
- Search & add *any* city / time zone from the phone settings, rename them
  freely, and drag to reorder
- Shows up to three cities (two on round watches), and lets you save one spare
- DST-aware city times, with a subtle **+1 / −1** marker when a city is on a
  different calendar day
- Automatically hides a city that is in your current time zone, so it never
  just duplicates the big clock — the next city in your list takes its place
- A selectable accent colour (blue, red, or grey) on colour watches; crisp
  white-on-black on the black-and-white models
- Built for every Pebble — rectangular, round, B&W and colour

Perfect for travellers, remote teams, and anyone with people in other time
zones.

## Screenshots

**Published from the repo.** The publish workflow replaces the listing's whole
gallery with the files in `store/screenshots/` on every release
(`--replace-screenshots`), so update the images here rather than on the
dashboard. Gallery order is emery, gabbro, chalk, basalt, diorite, aplite, with
the blue default before the red and grey variants.

Default (blue accent) — one per platform, native resolution:

| Platform | Device | File | Size |
|---|---|---|---|
| aplite  | Pebble Classic / Pebble Steel | `store/screenshots/aplite.png`  | 144×168 |
| basalt  | Pebble Time / Time Steel     | `store/screenshots/basalt.png`  | 144×168 |
| chalk   | Pebble Time Round            | `store/screenshots/chalk.png`   | 180×180 |
| diorite | Pebble 2                     | `store/screenshots/diorite.png` | 144×168 |
| emery   | Pebble Time 2                | `store/screenshots/emery.png`   | 200×228 |
| gabbro  | Pebble Round 2               | `store/screenshots/gabbro.png`  | 260×260 |

Accent-colour variants for the **colour** platforms (basalt, chalk, emery,
gabbro): `store/screenshots/<platform>-red.png` and `-grey.png`. The chalk and
gabbro images are round (transparent corners) to match those watches. The 1-bit
models (aplite, diorite) render white-on-black with no accent, so they have no
colour variants.

All screenshots show the same scene: 20:51 local time, with Brisbane and Sydney
(plus Wanaka where a third row fits). emery and diorite show a 99 BPM
reading; the other watches have no heart-rate sensor, so they show no
heart-rate line.

## Suggested keywords / tags

travel, time zone, world clock, cities, heart rate, dual time, dst
