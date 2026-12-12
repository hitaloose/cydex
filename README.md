# CYDex

**A desk Dex for the ~$15 "Cheap Yellow Display".** Browse all 1025 species, track the ones you've caught in your own save files, and leave it on your desk as a living showcase that also pings you when something needs your attention.

<p align="center">
  <img src="docs/img/showcase.png" width="560" alt="CYDex showcase mode">
</p>

<p align="center">
  <a href="#screens">Screens</a> ·
  <a href="#notifications-from-anything">Notifications</a> ·
  <a href="#desktop-companion">Desktop app</a> ·
  <a href="#under-the-hood">Under the hood</a> ·
  <a href="#getting-started">Getting started</a>
</p>

---

## What it does

- **📖 The whole national catalog.** 1025 species across nine generations, in a list or a sprite grid. Filter by caught or missing, by up to two types, or search by name or number. Jump straight to a generation.
- **💾 Your progress, from your real saves.** Drop your Gen 3 and Gen 4 saves on the SD card ([which games](#supported-saves)) and CYDex marks what you've seen and caught. Species you haven't met stay a mystery: `???`. Open a save to see your party, your boxes and every Hall of Fame team, and the entry of any species tells you where you keep it.
- **🖼️ Showcase mode.** A trading card style display that rotates through your collection (or just your current team) every 30 seconds to 15 minutes. It shuffles without repeats, dims itself after sunset, and shifts a pixel or two each time so the screen doesn't burn in. With a speaker, a notification plays the cry of the species on screen. Tap the sprite to hear its cry, tap anywhere else for the next one, and hold to go back to the menu.
- **🔔 Notifications from anything on your network.** A tiny HTTP API lets any script, CI job or smart home hub put a message on the screen. Claude Code integration comes built in.
- **🖥️ A desktop companion.** A tray app that sleeps and wakes the display along with your computer and uploads saves over Wi-Fi.

Everything runs on the board itself: no server, no cloud, no account.

## Screens

Real screenshots, captured from the device over USB.

| | | |
|:-:|:-:|:-:|
| <img src="docs/img/menu.png" width="260" alt="Home"><br><sub>Home</sub> | <img src="docs/img/list.png" width="260" alt="List"><br><sub>List</sub> | <img src="docs/img/grid.png" width="260" alt="Grid"><br><sub>Grid</sub> |
| <img src="docs/img/entry.png" width="260" alt="Entry"><br><sub>Entry</sub> | <img src="docs/img/entry-stats.png" width="260" alt="Base stats"><br><sub>Base stats</sub> | <img src="docs/img/entry-evolution.png" width="260" alt="Evolution line"><br><sub>Evolution line</sub> |
| <img src="docs/img/search.png" width="260" alt="Search"><br><sub>Search</sub> | <img src="docs/img/type-filter.png" width="260" alt="Type filter"><br><sub>Type filter</sub> | <img src="docs/img/progress.png" width="260" alt="Progress"><br><sub>Progress by generation</sub> |

### Your saves

Every save on the card gets its own page: trainer, play time, badges, money and that save's dex, plus the current party and every box. Tap any creature for its real stats, nature, held item and moves. The Hall of Fame gathers every champion team from every save.

| | | |
|:-:|:-:|:-:|
| <img src="docs/img/saves.png" width="260" alt="Saves"><br><sub>Saves</sub> | <img src="docs/img/saves-summary.png" width="260" alt="Save summary"><br><sub>Save summary</sub> | <img src="docs/img/save-party.png" width="260" alt="Party"><br><sub>Party</sub> |
| <img src="docs/img/save-boxes.png" width="260" alt="Boxes"><br><sub>Boxes</sub> | <img src="docs/img/member.png" width="260" alt="Party member"><br><sub>Party member</sub> | <img src="docs/img/member-stats.png" width="260" alt="Member stats"><br><sub>Real stats, nature up/down</sub> |
| <img src="docs/img/member-moves.png" width="260" alt="Moves"><br><sub>Moves</sub> | <img src="docs/img/hall-of-fame.png" width="260" alt="Hall of Fame"><br><sub>Hall of Fame</sub> | <img src="docs/img/hall-of-fame-team.png" width="260" alt="Hall of Fame team"><br><sub>Champion team</sub> |

#### Supported saves

| Gen | Games | Platform | Dex | Party and boxes | Hall of Fame | Notes |
|:-:|---|---|:-:|:-:|:-:|---|
| 1 | Red, Blue | Game Boy | ✅ | ✅ 12 boxes | ✅ | English/European carts (not Japanese); the save doesn't tell Red from Blue; no natures or held items |
| 1 | Yellow | Game Boy | ✅ | ✅ 12 boxes | ✅ | English/European carts (not Japanese) |
| 2 | Gold, Silver | Game Boy Color | ✅ | ✅ 14 boxes | ✅ | English/European carts (not Japanese or Korean); all 16 badges; the save doesn't tell Gold from Silver; Hall of Fame not yet checked on a real save |
| 2 | Crystal | Game Boy Color | ✅ | ✅ 14 boxes | ✅ | English/European carts; all 16 badges; Hall of Fame not yet checked on a real save |
| 3 | Ruby, Sapphire | Game Boy Advance | ✅ | ✅ 14 boxes | ✅ | The save doesn't tell Ruby from Sapphire |
| 3 | Emerald | Game Boy Advance | ✅ | ✅ 14 boxes | ✅ | |
| 3 | FireRed, LeafGreen | Game Boy Advance | ✅ | ✅ 14 boxes | ✅ | The save doesn't tell FireRed from LeafGreen |
| 4 | Diamond, Pearl | Nintendo DS | ✅ | ✅ 18 boxes | ✅ | The save doesn't tell Diamond from Pearl; Hall of Fame not yet checked on a real save |
| 4 | Platinum | Nintendo DS | — | — | — | Next |
| 4 | HeartGold, SoulSilver | Nintendo DS | ✅ | ✅ 18 boxes | ✅ | All 16 badges; the save doesn't tell HeartGold from SoulSilver |
| 5 | Black, White | Nintendo DS | — | — | — | Not yet |
| 5 | Black 2, White 2 | Nintendo DS | — | — | — | Not yet |
| 6 | X, Y | Nintendo 3DS | — | — | — | Not yet |
| 6 | Omega Ruby, Alpha Sapphire | Nintendo 3DS | — | — | — | Not yet |
| 7 | Sun, Moon | Nintendo 3DS | — | — | — | Not yet |
| 7 | Ultra Sun, Ultra Moon | Nintendo 3DS | — | — | — | Not yet |
| 7 | Let's Go, Pikachu! / Let's Go, Eevee! | Nintendo Switch | — | — | — | Not yet |
| 8 | Sword, Shield | Nintendo Switch | — | — | — | Not yet |
| 8 | Brilliant Diamond, Shining Pearl | Nintendo Switch | — | — | — | Not yet |
| 8 | Legends: Arceus | Nintendo Switch | — | — | — | Not yet |
| 9 | Scarlet, Violet | Nintendo Switch | ✅ | ✅ 32 boxes | — | The game's `main` file; no Hall of Fame in the game; badges not shown yet |
| 9 | Legends: Z-A | Nintendo Switch | ✅ | ✅ 32 boxes | — | The game's `main` file; no Hall of Fame or badges in the game |

Put the raw cartridge save (`.sav` or `.srm`, as most emulators write it: 32 KB for Gen 1 and 2, 128 KB for Gen 3, 512 KB for Gen 4) in `/saves` on the card, or upload it from the desktop app. For Scarlet/Violet and Legends: Z-A, use the game's `main` file as exported by JKSV or Checkpoint (3–4.5 MB), renamed to `.sav`, copied straight to the card (uploading files this big over Wi-Fi doesn't work yet). File names on the card can have up to 64 bytes; the desktop app shortens longer ones. DeSmuME's `.dsv` isn't accepted yet: export a raw `.sav`.

The interface is deliberately calm: no scrolling, no animations, one redraw per tap, and a dark theme that suits the CYD's viewing angles. It ships in English and Portuguese.

## Notifications from anything

Turn on Wi-Fi and the CYD answers at `http://cydex.local`. One `curl` is all it takes:

```sh
curl -4 http://cydex.local/notices \
  -H "Authorization: Bearer $CYDEX_KEY" \
  -d '{"title":"Build passed","subtitle":"GitHub Actions","type":"success"}'
```

<p align="center">
  <img src="docs/img/notices.png" width="400" alt="Notification banner">
  <img src="docs/img/showcase-notice.png" width="400" alt="Notifications on the showcase">
</p>

Notifications come with colors, icons, priorities and timeouts. Reusing an `id` updates the message in place, so one build or one chat keeps a single entry. Outside the showcase they appear as a banner; on the showcase they stack as speech bubbles next to the sprite, and each tap anywhere dismisses the top one.

**Claude Code** hooks are included: the display tells you when Claude needs a permission, is waiting for you or has finished, and clears itself once you're back. Your prompts never leave your computer.

### Optional button

Wire a momentary push button between the **TX** and **GND** wires of the P1 power connector (VIN, TX, RX, GND) to dismiss notices without touching the screen: a short press closes the top one, holding it for a second closes them all. Flash the firmware first, and don't press it while the board is booting or being flashed. Leave RX unconnected.

## Desktop companion

A small tray app for **macOS, Windows and Linux** that:

- turns the display off when your computer sleeps and back on when it wakes;
- uploads your save files over Wi-Fi (drag and drop);
- shows your progress per generation and any open notifications;
- sends your city so the display knows when the sun sets;
- finds the CYD on your network by itself.

Grab it from the [releases](https://github.com/hitaloose/cydex/releases).

## Under the hood

| | |
|---|---|
| **Board** | ESP32-2432S028 ("Cheap Yellow Display"): a 2.8" 320×240 touchscreen, microSD slot and Wi-Fi, no PSRAM |
| **Firmware** | C++ on PlatformIO + Arduino, UI in LVGL 8 with custom fonts and icons |
| **Data** | Species, sprites, cries, moves and items packed into a few files on a FAT32 SD card, generated by a Python script from [PokeAPI](https://pokeapi.co/) |
| **Desktop app** | Tauri 2 (Rust + TypeScript) |
| **Tests** | Board-independent logic (save parser, search, paging, notifications, translations) runs as native unit tests on your computer |

Fitting a full catalog, sprites and Wi-Fi into a microcontroller with no PSRAM took some care: sprites stream from the SD card, memory is reserved up front, and every screen has a budget. The notes live in [`CLAUDE.md`](CLAUDE.md).

## Getting started

You'll need an **ESP32-2432S028** (the version without the "R"), a **microSD card** and, optionally, a small speaker for tap sounds and cries. Building the cries needs `ffmpeg`; without it the card works with a plain beep.

```sh
python3 tools/build_sd.py --out build/sd   # 1. build the SD card contents (downloads from PokeAPI)
pio run -e cyd -t upload                   # 2. flash the firmware
```

3. Copy `build/sd/` to the card, put your saves in `/saves`, and power it up.

The [full guide](docs/guia.md) (in Portuguese) covers the hardware details, the complete notification API, the Claude Code hooks, the desktop app and development.

## Roadmap

- Saves from other generations (see [Supported saves](#supported-saves))
- Save backups through the desktop app
- More notification integrations
- Trading between devices over ESP-NOW
- Shiny sprites for shiny creatures in your saves
- A redesigned desktop app that can change the display's settings
- Simpler brightness: one level for day, one for night

## License

The code is [MIT](LICENSE). Montserrat is under the SIL Open Font License; LVGL and TFT_eSPI are under their own licenses.

> CYDex is a fan project, unaffiliated with Nintendo, Game Freak or The Pokémon Company. This repository contains no game data or sprites: the build script downloads them from PokeAPI on your own machine. Names, images and trademarks belong to their respective owners.
