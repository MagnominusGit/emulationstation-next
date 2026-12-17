# GuiMenu.cpp inventory (ROCKNIX build)

One table row per user-visible menu row that is compiled when `ROCKNIX` is defined, taken from `es-app/src/guis/GuiMenu.cpp` at upstream master `566b1c8`. This is the groundwork for [../SPEC.md](../SPEC.md).

| File | GuiMenu.cpp lines | Covers |
|---|---|---|
| [part1.md](part1.md) | 1–1613 | main menu, reset, services, zram, DMD, multiscreens, developer options, updates |
| [part2.md](part2.md) | 1614–3467 | System Settings, latency reduction, DTB overlays, per-config system options |
| [part3.md](part3.md) | 3468–5208 | the existing `es_features.cfg` mechanism, game settings, emulator and theme configuration |
| [part4.md](part4.md) | 5209–7226 | UI, sound, network, quit, per-system/per-game configuration, format drive |

Each row records the widget, the storage key (`SystemConf` or `Settings`), where the options come from, what runs on change or save, the visibility condition, and a class:

- **DECL**: can be expressed as widget + key + static or script-provided options + optional command + optional condition.
- **DECL+SCRIPT**: same, but only after a small rootfs script change. The notes say which.
- **BUILTIN**: needs ES internals. Config would refer to it by name.

Each file ends with "Patterns that do not fit", which lists confirmations, dependent rows, multi-key saves and similar, plus every shell command, env var and key used in that range.

The tables were written by reading the code by hand. Line numbers are approximate in places, the class counts are tallies, and a few claims were spot-checked rather than all of them. Check the code before relying on any single row.
