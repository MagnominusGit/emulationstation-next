# Config-driven menus for ROCKNIX EmulationStation: proposal

Status: approved by sydarn on 2026-12-17. Phases 0–4 (§9) are implemented on branch `declarative-menus` and tested on desktop builds, not yet on a device.
Based on: `ROCKNIX/emulationstation-next` master `566b1c8` and `ROCKNIX/distribution` next `3f79917a74` (both 2026-12-17).

## 1. Goal

Move the ROCKNIX menus out of `es-app/src/guis/GuiMenu.cpp` and into config files that ship with the distro. Changing a menu should be a distro PR, not an ES change plus a package bump. ES provides a small, fixed set of primitives (row types, a way to read and write a value, a way to run a command, a visibility condition). The distro provides the config and the scripts behind it. Compile-time `#ifdef`s for ROCKNIX and its devices become runtime conditions in that config. Other packages and users can drop in extra menu files, which works as a plugin mechanism.

## 2. What is there today

`GuiMenu.cpp` is 7,226 lines with 81 `#if` blocks. I catalogued every row that is compiled in a ROCKNIX build. The full tables are in `inventory/part1.md` to `part4.md`, with one row per menu entry: widget, storage key, where its options come from, what it runs on change, visibility condition, and line number.

| | Rows | Share |
|---|---|---|
| Can be expressed with the primitives below, no other changes | ~239 | 66% |
| Same, after a small rootfs script change | ~44 | 12% |
| Need ES internals (C++), referenced from config by name | ~79 | 22% |
| **Total ROCKNIX rows** | **~362** | |

These counts are hand tallies and approximate. Group headers count as rows. The C++ ones include submenu links to menus that move to config later, so the share that stays in C++ ends up smaller than 22%.

Pieces of an API already exist, but each covers only part of the job:

- **`GuiSettings::addSwitch` / `addOptionList`** bind a widget to a `SystemConf` or `Settings` key. Only about 40 of the ~180 switches and lists use them. The rest hand-write the same widget, load, save-lambda pattern.
- **`es_features.cfg` (`CustomFeatures.cpp`)** builds rows from XML and already merges extra `es_features_*.cfg` files. It only writes `SystemConf` keys with a per-emulator/system/game prefix, though. It has no conditions, no commands, no action rows and no way to place rows. It is the right model for per-game options but can't drive system menus as is. See `inventory/part3.md` §"Existing es_features mechanism".
- **`ApiSystem::isScriptingSupported(X)`** is a check that `/usr/bin/<script>` exists.
- **`DEVICE_*` env vars**, set by `quirks/` and exported by `quirks/profile.d/999-export`, already replace most device `#ifdef`s. About 20 are read in `GuiMenu.cpp`. 11 device-macro `#if`s are left.

The same handful of patterns repeat across all ~360 rows:

1. Switch or list bound to a key, optionally running a command on change (most rows).
2. The same, but the current value comes from a script, not a key (device-switch, gpudriver, usbgadget, dtb overlays, zram).
3. Action row: confirm, then run a command, optionally reboot or show the result (all of Reset, Quit, eject, support file).
4. Two or more rows saved by one command (keyboard layout+variant, zram size+algorithm).
5. A toggle that rebuilds the menu so dependent rows appear or disappear (Wi-Fi, local play, zram, torrent updates).
6. A link to a submenu.
7. Something ES-internal: theme reloads, Wi-Fi scanning, controller config, scraper.

## 3. Design principles

- **ES knows primitives, not scripts.** No ROCKNIX script name stays in ES code once a menu is ported.
- **The distro owns behaviour.** Conditions, commands, option lists and labels live in the config and the scripts it calls.
- **Few primitives.** If something needs a new attribute, first check whether a script change makes it unnecessary.
- **Fail soft.** A broken or unknown entry is logged with file and line, then skipped. The rest of the menu still works. A broken plugin file can't take the menu down.
- **Behaviour-identical migration.** Each ported menu should look and act exactly like the C++ it replaces, bugs included, unless we decide otherwise (§10).
- **No flag day.** If no menu config is found, ES uses its current C++ menus, so the ES and distro PRs can merge independently.

## 4. Files and loading

- **Format:** XML, parsed with the pugixml that ES already links. This matches `es_features.cfg` and `es_systems.cfg`, and the distro build already edits ES XML with `xmlstarlet`.
- **Distro menus:** `/usr/share/emulationstation/menus.d/*.xml`, read-only, replaced on update. Device quirks or other packages can add files here, for example `50-sm8250.xml` or `80-portmaster.xml`. ES also reads `menus.d/` next to its executable, so a desktop build picks up the repo's copy.
- **User menus:** `<ES user dir>/menus.d/*.xml` (`/storage/.config/emulationstation/menus.d` on ROCKNIX), loaded after the distro files so users can override or add entries.
- **Load order:** within a directory, files load in filename order. All menus are loaded once at startup. Values, options and conditions are evaluated each time a menu opens.
- **Checking without a device:** `emulationstation --check-menus [dir-or-file ...]` parses everything, reports errors and warnings with file and line, prints the resulting tree, and exits 1 if there were errors, without starting the UI. With no paths it checks the standard directories. This is meant for distro CI and for plugin authors on a PC. An entry with an error is skipped; the rest of the file still loads.

### Merging

- Every entry can have an `id`. Ids are global.
- A `<menu id="x">` that already exists is not redefined. Its children are merged into the existing menu.
- A child whose `id` already exists replaces that entry in place. A new child goes at the end, or where `before="id"` / `after="id"` says.
- `<remove id="x"/>` removes an entry.

## 5. Primitives

Ten elements:

| Element | What it is |
|---|---|
| `<menu id title>` | A screen. `id="main"` is the root. |
| `<group label>` | Section header with children. Hidden automatically when no child is visible. Can also carry a shared `apply` (§5.4). Whether headers are drawn at all is up to the theme, as for the C++ menus. |
| `<submenu label menu="id">` | Row that opens another menu. Children can also be written inline. `menu` names a menu from the files or, if no file defines one with that id, a builtin (§7). Without `label`, the builtin's own label is used. |
| `<switch>` | On/off. |
| `<list>` | One choice from options. |
| `<slider>` | Number in a range. |
| `<text>` | Free text input. `password="true"` masks it. |
| `<action run="cmd">` | Row that runs a command when pressed. Takes `confirm`, `show-output`, `message`, `reboot`, `reboot-message` and `hook` from §5.2. `arrow="false"` hides the arrow the row otherwise shows, for actions that open nothing. |
| `<info>` | Read-only value, such as the IP address or version. `<option value label>` children show a label for a value, for example CONNECTED for `1`. |
| `<builtin name>` | Inserts a row, rows or submenu that ES implements in C++ (§7). |

Every element can take `id`, `label`, `description` and `if` (§5.3). Submenu and action rows can also take `icon`, which themes show in the main menu. The main menu (`id="main"`) holds only submenu, action, info and builtin rows.

### 5.1 Values (`switch`, `list`, `slider`, `text`)

| Attribute | Meaning |
|---|---|
| `key="system.gpuperf"` | Where the value is stored. `SystemConf` by default. Add `store="es"` for `es_settings.cfg`. |
| `get="cmd"` | Read the current value from the first line of the command's stdout instead of a key. If both are given, the value comes from `get` and is still stored in `key`. |
| `default-get="cmd"` | Value when nothing is stored: the first line of the command's stdout. Used for values the system already knows, such as the current time zone or the preferred display mode. |
| `default="x"` | Value when nothing is stored, `get` prints nothing and `default-get` (if any) prints nothing. |
| `on="1" off="0"` | Switch encoding. Default is `1`/`0`. |
| `min max step unit scale` | Slider. `scale="60"` displays minutes and stores seconds. |
| `<option value="x" label="X" description="..."/>` | Static list options. `description` is shown under the option in the picker, as INCREMENTAL SAVESTATES does. |
| `options="cmd"` | List options from a script (§5.5). Static `<option>`s are placed first, for entries like "NONE" or "DEFAULT". |
| `title="X"` | List only: title of the picker that opens when the row is pressed. Defaults to the row's label. |
| `min-options="2"` | List only: hide the row when there are fewer options than this, counted before `keep-current` adds the stored value. For example, DISPLAY MODE is pointless with a single mode. |
| `keep-current="true"` | If the stored value isn't among the options, add it rather than silently selecting the first option. Today this is done by hand in about 10 places. Without it, a value that isn't an option shows `default` if that is an option, else the first option. |

### 5.2 Applying a change

| Attribute | Meaning |
|---|---|
| `apply="cmd"` | Command run when the value changed. `{value}` is the new value. |
| `apply-on="cmd"` / `apply-off="cmd"` | Switch only: a different command for each direction. This avoids rewriting every `enable`/`disable` script. |
| `when="close"` | Default. Applied when the menu closes, and only if the value changed. |
| `when="change"` | Applied immediately when the widget changes, as most switches do today. A slider applies on every step but is written to disk when the menu closes. |
| `reload="true"` | Rebuild the menu after a change, with the cursor on the same row, so dependent rows appear or disappear via `if`. Unsaved changes to other rows survive the rebuild. If the row has its own `apply` it runs first; otherwise the row is applied with the rest when the menu closes. |
| `confirm="text"` | Yes/no box before applying. For a row applied immediately it appears at once, and "no" reverts the change. For a row applied on close it appears as the menu closes, and "no" leaves the stored value alone. |
| `reboot="notice"` | Show "REBOOT REQUIRED" once when the menu closes. |
| `reboot="prompt"` | Show the "reboot now / later" box after applying. `reboot-message="text"` replaces its default text. |
| `save-first="true"` | Write the value to disk *before* running the command, for commands that read it back from `system.cfg`, such as `systemctl restart rocknix-automount`. If the command fails, the previous value is written back. |
| `message="text"` | Show this text in a message box after the command succeeds, such as "You may now remove the card." |
| `show-output="true"` | Show the command's stdout in a message box if it isn't empty. Covers the USB-network IP, Tailscale login URL and support-file result. With `message` as well, the message goes in front of the output in the same box, which then shows whenever there is output, whether the command succeeded or not. |
| `hook="reload-views"` | Named ES-internal step, deduplicated and run once on close (§7). |

**Order:** run `apply`. If it exits 0, store the value. If it fails, don't store it and show a short error. Today most rows store regardless of the result (§10, Q2).

### 5.3 Conditions (`if`)

A small expression language with `&&`, `||`, `!` and parentheses. Because `&` has to be written `&amp;` in XML, `and`, `or` and `not` are accepted too, and the shipped files use them. Each test is one of:

| Test | True when |
|---|---|
| `env:NAME` | `$NAME` is `true` |
| `env:NAME=v` / `env:NAME~v` | equals / contains `v` |
| `exists:/path` | the file exists (replaces `isScriptingSupported`) |
| `conf:key` / `conf:key=v` | SystemConf value is `1`/`true` / equals `v` |
| `setting:Name` / `setting:Name=v` | same, for `es_settings.cfg` |
| `value:id` / `value:id=v` | an entry above this one in the same menu is on / currently has this value (used with `reload`) |
| `cmd:command` | the command exits 0. Allowed but discouraged, because it runs every time the menu opens. |
| `builtin:name` | ES-internal predicate: `ui-full`, `volume-control`, `tts`, `netplay`, `retroachievements`, `dual-backlight`, `features-loaded`, `autocontrollers` |
| `feature:name` | in a scoped menu (§5.6), the current emulator and core have this feature in `es_systems.cfg` / `es_features.cfg`: `ratio`, `smooth`, `rewind`, `shaders`, `pixel_perfect`, `decoration`, `latency_reduction`, `autosave` and so on. A name ES doesn't know is an error. |
| `custom-feature:key` | in a scoped menu, `es_features.cfg` defines an option with this key for the current emulator and core |
| `global-feature:key` | `es_features.cfg` has a global feature with this key. Rows of GAME SETTINGS step aside for it, as today. |
| `system:name` | in a scoped menu, the system is `name` |
| `true` / `false` | always / never, for switching an entry off while testing |

Conditions are evaluated when a menu opens, which matches today's behaviour. `reload="true"` reopens the menu, so conditions update after a toggle.

### 5.4 Grouped apply

A `<group>` (or `<menu>`) can have its own `apply`. It runs once, when the menu closes, if any child changed. `{id}` refers to a child's current value. This handles one command saving several rows. If it succeeds, every child without its own `apply` is stored, changed or not, since the command applied all of them.

### 5.5 Commands and script output

- Commands run with `/bin/sh -c` in ES's environment, which already has the `DEVICE_*` and `HW_DEVICE` variables, so `sh -lc` isn't needed. `$VAR` is left to the shell.
- `{value}` and `{id}` are substituted shell-quoted. Today values are pasted in unquoted, for example `setrootpass <password>`.
- **Options output:** one option per line, `value<TAB>label`. The label is optional and defaults to the value. A line that has no tab is split at its first space, so `rocknix-keyboard list-layouts` and similar scripts work unchanged.
- **`get` output:** the first line of stdout, trimmed.
- **Exit code:** 0 means success.

### 5.6 Scopes

The per-system and per-game options are one menu, opened for a system or a game. C++ opens it with a scope: the gamelist's ADVANCED SYSTEM OPTIONS, a game's ADVANCED GAME OPTIONS and GAME SETTINGS > PER SYSTEM ADVANCED CONFIGURATION all open `game-options` this way.

- `{config}` in a `key` is the scope's config name: the system (`snes`) or the game (`snes["game.zip"]`). `{system}`, `{emulator}` and `{core}` work the same way. These are pasted as they are, because keys are not shell commands. Outside a scope `{config}` is `global`, so a menu like LATENCY REDUCTION serves GAME SETTINGS and the per-system options with the same file.
- The menu's title becomes the system's or game's name, and a game's menu shows its system as the subtitle.
- `feature:`, `custom-feature:` and `system:` (§5.3) test the scope's system and its current emulator and core. A submenu opened from a scoped menu keeps the scope.
- Rows that need the scope in C++, such as the emulator picker and the `es_features.cfg` rows, read it from their builtin context (§7).
- The "DEFAULT" choice is a plain `<option value="">` or `value="auto"`: an empty or `auto` value is not written to `system.cfg`, so the launcher falls back to the global value, as today.

```xml
<menu id="game-options" title="ADVANCED SYSTEM OPTIONS">
  <builtin name="emulator"/>
  <list id="go_smooth" label="SMOOTH GAMES (BILINEAR FILTERING)" key="{config}.smooth" if="feature:smooth">
    <option value="auto" label="AUTO"/>
    <option value="1" label="ON"/>
    <option value="0" label="OFF"/>
  </list>
  <builtin name="emulator-features"/>
</menu>
```

## 6. Examples: current rows rewritten

The C++ is quoted from `GuiMenu.cpp`. These are illustrative, not final.

**Turbo mode** (`GuiMenu.cpp` ~2283, 15 lines of C++):
```xml
<switch id="turbo_mode" label="ENABLE CPU OVERCLOCK" key="enable.turbo-mode"
        if="env:DEVICE_TURBO_MODE" when="change"
        apply-on="/usr/bin/turbomode enable" apply-off="/usr/bin/turbomode disable"/>
```

**GPU governor** (~2254). Today it runs on every menu close, even unchanged, and sources a profile.d file through `sh -lc`:
```xml
<list id="gpu_governor" label="DEFAULT GPU SCALING GOVERNOR" key="system.gpuperf"
      options="/usr/bin/rocknix-perf list-gpu-governors" keep-current="true"
      apply="/usr/bin/rocknix-perf set-gpu-governor {value}"/>
```
(`rocknix-perf` is a proposed wrapper around `099-freqfunctions`, §8.)

**ZRAM** (`openZramSettings`, 50 lines: a script-read value, rebuild on toggle, two rows saved by one command). This is the shipped `menus.d/20-zram.xml`, which needs no script changes:
```xml
<menu id="zram" title="ZRAM SWAP">
  <switch id="zram_enabled" label="ENABLE ZRAM"
          description="Compresses unused memory so bigger games fit in RAM."
          get="/usr/bin/rocknix-memory-manager --get-zram | awk 'NR == 1 { print ($1 != 0) }'"
          reload="true"
          apply-on="/usr/bin/rocknix-memory-manager --zram-size 100% --reload"
          apply-off="/usr/bin/rocknix-memory-manager --zram-size 0 --reload"/>
  <group id="zram_options" if="value:zram_enabled"
         apply="/usr/bin/rocknix-memory-manager --zram-size {zram_size} --zram-algo {zram_algo} --reload">
    <switch id="zram_algo" label="ZSTD COMPRESSION" on="zstd" off="lz4"
            get="/usr/bin/rocknix-memory-manager --get-zram | sed -n 2p"
            description="Recompresses idle memory with zstd every 10 minutes to save more space. Off uses only lz4, which is faster but saves less."/>
    <list id="zram_size" label="ZRAM SIZE" default="100%"
          get="/usr/bin/rocknix-memory-manager --get-zram | sed -n 1p"
          description="Swap space, as a percent of total RAM. Compressed, it never takes more than half of RAM.">
      <option value="50%"/><option value="75%"/><option value="100%"/><option value="125%"/><option value="150%"/>
    </list>
  </group>
</menu>
```

**Keyboard layout and variant** (~1690, 70 lines: dependent options, saved together, stored only if the command succeeds):
```xml
<group label="KEYBOARD" apply="/usr/bin/rocknix-keyboard set {kb_layout} {kb_variant}">
  <list id="kb_layout" label="KEYBOARD LAYOUT" key="system.kblayout" reload="true"
        options="/usr/bin/rocknix-keyboard list-layouts" keep-current="true"/>
  <list id="kb_variant" label="KEYBOARD VARIANT" key="system.kbvariant" default="none"
        options="/usr/bin/rocknix-keyboard list-variants {kb_layout}">
    <option value="none" label="NONE"/>
  </list>
</group>
```

**SSH** (~5839). Today it is four commands per direction, inline:
```xml
<switch id="ssh" label="ENABLE SSH" key="ssh.enabled" when="change"
        apply="/usr/bin/rocknix-service sshd {value}"/>
```
(`rocknix-service` is proposed in §8 for the nine near-identical service blocks.)

**Reset entries** (`openResetOptions`, 13 copies of the same seven-line block):
```xml
<action label="RESET RETROARCH CONFIG TO DEFAULT"
        confirm="WARNING: RETROARCH CONFIG WILL RESET TO DEFAULT&#10;&#10;PER-CORE CONFIGURATIONS WILL NOT BE AFFECTED AND NO BACKUP WILL BE CREATED!&#10;&#10;RESET RETROARCH CONFIG TO DEFAULT?"
        run="/usr/bin/run '/usr/bin/factoryreset retroarch'"/>
```

**Device-only rows:**
```xml
<group label="BATTERY" if="env:DEVICE_BATTERYPLUS">
  <switch label="ENABLE BATTERYPLUS" key="system.batteryplus.enabled"
          apply="systemctl restart batteryplus"/>
</group>
```

**A plugin** in its own file, for example `menus.d/80-portmaster.xml`:
```xml
<menus>
  <menu id="system">
    <submenu label="PORTMASTER" after="zram_link">
      <action label="UPDATE PORTMASTER" run="/usr/bin/run '/usr/bin/portmaster-update'"/>
    </submenu>
  </menu>
</menus>
```

## 7. What stays in C++

These are inserted with `<builtin name="..."/>`. A builtin can be one row, several rows or a submenu row. The list comes from the inventory:

- **Network** (Phase 4): `ip-address` (one address, or the first with (+) that lists them all), `wifi-enable` (connects at once and rebuilds the menu; a new WI-FI COUNTRY reconnects on close), `local-play` (ad-hoc mode for netplay, shown when `wifictl has_ap_mode` succeeds), and the opener `wifi-networks` (scanning).
- **Tools** (Phase 1): `clean-gamelists`, `reset-gamelist-usage`, `reset-file-extensions`, `redetect-lang-region`, `find-netplay-achievements`, `clear-caches`, `boot-game` (stop launching the startup game), `public-web-access` (its description shows the address).
- **System** (Phase 2): `language` (reloads the menus in the new language, or asks for a restart), `screen-brightness` (one live slider per backlight), `r36-button-led` (R36 Ultra colour table), `software-update` (START UPDATE, or APPLY UPDATE once one is downloaded), and the openers `themes-downloader`, `bezel-project` (both check the network first) and `scaling-sharpening`.
- **Games** (Phase 3): `emulator` (emulator and core picker; a change is stored at once and rebuilds the menu, since later rows depend on it), `decoration-set` (a list with thumbnails), `emulator-features` and `global-features` (the rows `es_features.cfg` defines), `launch-at-startup` (stores the game and its launch command), `update-gamelists`, `moonlight`, and the openers `per-system-settings` and `scaling-sharpening`. `scaling-sharpening` follows the scope, so it serves the global and per-system menus.
- **Frontend:** `controllers`, `ui-mode` (passcode dialog), `theme` (theme set, subsets, theme options), `collections`, `scraper`, `retroachievements`, `netplay`, `system-information`, `screensaver`, `update-gamelists`, `clean-gamelists`, `clear-caches`, `content-downloader`, `theme-installer`, `bezel-installer`, `updates` (stateful start/apply).
- **Audio:** `system-volume` (live mixer), `favorite-music` (the favourites-only switch), `favorite-songs` (song picker).
- **Quit:** `restart-es`, `reboot`, `shutdown`, `fast-shutdown`, `suspend`. These use ES's own `quitES` path.
- **Hooks** for `hook=`: `reload-views`, `set-swap-interval`, `log-init`, `reset-file-cache`, `background-music` (start or stop the frontend music), `music-playlist`, `navigation-sounds` (leave the INSTANT power saver mode), `power-saver` (apply POWER SAVING MODE; INSTANT also turns navigation sounds off), `reload-main-menu` (reopen the main menu, used after a language change). A builtin row can also ask for a hook to run when its menu closes. Later phases will add `reload-gamelists`.
- **Predicates** for `if="builtin:..."`: `ui-full`, `volume-control`, `tts`, `netplay`, `retroachievements`, `dual-backlight` (the device reports a second backlight), `features-loaded` (an `es_features.cfg` was read), `autocontrollers` (some emulator can configure controllers itself).

Phase 0 (§9) wraps the existing `open*` functions as builtins without rewriting them. The builtin list shrinks as more moves to config.

## 8. Rootfs changes this needs

sydarn expected some scripts would need changing. These are the ones the inventory turned up. Every name below is a placeholder for the distro team to choose.

1. **One option-list format.** Scripts that print a single comma- or space-separated line need a mode that prints one option per line: `getshaders`, `getfilters`, `usbgadget --options` and `timeinfo timezones`. Option lists that C++ cleans up with string surgery today should do that cleanup in the script instead: `output_modes`, `device-switch --options`, `gpudriver --options`, `dtb_overlay ls` and `ledcontrol list`.
2. **Frequency functions as commands.** The menu loads the profile.d frequency functions (`099-freqfunctions` on ARM, `100-amd64-freqfunctions` on x86_64) through a login shell, `sh -lc`, to list and set CPU/GPU governors. Wrap those in one command, for example `rocknix-perf list-cpu-governors|list-gpu-governors|set-cpu-governor X|set-gpu-governor X`.
3. **One service toggle.** SSH, Samba, simple HTTP, Syncthing, cloud mount, WireGuard, Tailscale and ZeroTier are each 2–6 inline commands in C++. SSH and Samba also use the `/storage/.cache/services/*.conf` convention. Proposal: `rocknix-service <name> 1|0` plus `rocknix-service <name> status`. For Tailscale it would print the login URL when re-authentication is needed, which `show-output` then displays.
4. **Capability flags for the last device `#ifdef`s.**

   | Today | Proposed |
   |---|---|
   | `BATTERYPLUS` CMake option (S922X) | `DEVICE_BATTERYPLUS` |
   | `#if SM6115` GPU max clock, steps hardcoded in C++ | `DEVICE_GPU_MAX_CLOCK`, steps from `gpu_max_clock --options` |
   | `#if SM8250` GPU overclock as a list, other devices a switch | `gpu_overclock --options` exists → list, else switch |
   | `#if RK3326` multimedia keys | `DEVICE_MULTIMEDIA_KEYS` |
   | `#if RK3326` R36 power/button LED: sysfs write and colour table in C++ | `DEVICE_R36_LEDS`, colour table moved into `ledcontrol` |
   | CPU list for the SUSPEND group, which misses RK3576 and SM8650 | `DEVICE_SUSPEND`, or `exists:/sys/power/state` |
   | CPU list for CORES USED | `DEVICE_HAS_BIG_LITTLE` |
   | `X86`/`X86_64` for "hide ES while a game runs" | `env:HW_ARCH=x86_64` or similar |
5. **Small script additions:** `setrootpass` should accept a quoted argument. (ZRAM turned out not to need any: `--zram-size` and `--zram-algo` already work on their own.)
6. **Install the menu files.** The ES package recipe copies ES files by hand, so it needs one line when it moves to an ES version with config menus: copy `menus.d/*.xml` to `/usr/share/emulationstation/menus.d/`. `make install` does this already (`CMAKE_INSTALL_PREFIX=/usr`).

With these, ROCKNIX ES can be built without per-device macros, which removes a reason to rebuild ES for each device.

Phase 2 shipped without items 1, 2 and 4: it uses inline pipelines, `sh -lc` and `env:HW_DEVICE=...` tests, which work with today's rootfs. The changes above would still shorten those entries and drop the device lists.

## 9. Migration plan

Each phase is one ES PR plus, when needed, one distro PR. Because of the C++ fallback, neither side blocks the other.

- **Phase 0, engine with no visible change.**
  - Loader, merger, condition parser, row factory and command runner, plus `--check-menus`.
  - A registry that wraps the existing `open*` functions as builtins.
  - A `menus.d/00-rocknix.xml` that recreates today's main menu entirely from builtins.
  - Acceptance: menus are pixel-identical on device. With the XML removed, ES falls back to C++.
  - Status: implemented on `declarative-menus`. On a desktop ROCKNIX build, the main menu, Controllers, System Settings and Quit screens are pixel-identical with and without the XML (clock masked), and `docs/menu-refactor/examples/90-engine-test.xml` exercises every primitive. Not yet tried on a device.
- **Phase 1, simple menus.** Reset, ZRAM, network services, Sound, Developer options. These are mostly key-bound switches and lists. Delete the replaced C++ in the same PR.
  - Status: Reset, ZRAM, Sound and Developer options are config (`menus.d/10-sound.xml`, `20-*.xml`) and their C++ is gone. On a desktop build, Sound, Reset and ZRAM are pixel-identical to the C++ screens, Reset runs the same commands, ZRAM ends in the same state, and Developer options writes the same settings. Rows that did nothing on ROCKNIX were not carried over (§10, Q6): OVERSCAN, ENABLE PS3 CONTROLLER SUPPORT, and the never-compiled HIDE EMULATIONSTATION WHEN RUNNING A GAME. CREATE A SUPPORT FILE and FORMAT A DISK need batocera scripts, so they are left out too.
  - Network services stayed in C++ until Phase 4, which ported them with the rest of Network Settings.
  - Since the C++ for these menus is gone, ES needs the menu files installed (§8, item 6). Without them it still starts, leaves those entries out, and logs which menus are missing.
- **Phase 2, System Settings and Updates.** The largest function, about 1,600 lines. Needs the §8 script changes, so it pairs with distro PRs.
  - Status: System Settings and Updates & Downloads are config (`menus.d/10-system.xml`, `10-updates.xml`). `openSystemSettings`, `openUpdatesSettings` and their helpers are gone, and `GuiMenu.cpp` went from 6,573 to 4,717 lines. The device `#if`s in these menus became `if` tests on `HW_DEVICE` and the `DEVICE_*` variables, so these two menus no longer need a per-device ES build.
  - Testing: desktop builds for RK3326 (with BATTERYPLUS), SM8250 and SM6115, with stand-in device scripts and every `DEVICE_*` flag on. Every screen of both menus is pixel-identical to the C++ menus. Changing about 30 rows in one pass leaves identical `system.cfg` and `es_settings.cfg` files and runs the same scripts with the same arguments. The reboot prompts, confirm boxes, eject message, root password, language change, power saver, UI mode passcode and the Updates rows match too. Not yet tried on a device.
  - It works with today's rootfs, so it doesn't wait for the §8 changes after all. Option lists are cleaned up with short pipelines in the XML, governors still go through `sh -lc` and `099-freqfunctions`, and device rows test `env:HW_DEVICE=...`. The §8 changes would make those entries shorter later.
  - Deliberate differences:
    - The CPU and GPU governors, root password, time zone, shutdown delays and LED colour and brightness apply only when changed. The C++ ran or stored them on every close.
    - Automount, merged storage, the merged primary card and the cooling profile save the setting before restarting the service that reads it (`save-first`). The primary card was never saved before, and its restart passed an argument the service doesn't take.
    - The time zone list no longer carries the commas `timeinfo timezones` prints.
    - The keyboard variant is kept when the new layout also has it. The C++ reset it to NONE.
  - Not carried over (§10, Q6): KODI SETTINGS, SCREEN READER, AUDIO OUTPUT / AUDIO PROFILE, OVERCLOCK, SERVICES, the RetroAchievements / Netplay / Missing BIOS rows and the GameForce rows; from Updates, CONTENT DOWNLOADER, START LOCAL MEDIA UPDATE and the torrent group.
- **Phase 3, scoped menus.** The global, per-system and per-game option menus (`popSpecificConfigurationGui`, Latency Reduction, System Options) take a `{config}` key prefix and an inherited "DEFAULT" option. Converge with `es_features.cfg`, which already does this for emulator options.
  - Status: GAME SETTINGS and the per-system and per-game options are config (`menus.d/10-games.xml`, `10-game-options.xml`), with the SYSTEM OPTIONS and LATENCY REDUCTION submenus. `openGamesSettings`, `popSpecificConfigurationGui`, `openLatencyReductionConfiguration`, `openSystemOptionsConfiguration` and `createRatioOptionList` are gone, and `GuiMenu.cpp` went from 4,717 to 3,524 lines. `popSystemConfigurationGui` and `popGameConfigurationGui` stay as two-line entry points that open `game-options` in a scope (§5.6), so the gamelist and game options callers are unchanged. SCALING AND SHARPENING moved to `GamesBuiltins.cpp` with the other game builtins (§7) and now follows the scope.
  - The es_features.cfg rows are still drawn by the existing C++ (`emulator-features`, `global-features`): they already come from a file, so moving them into menus.d would only change the format. What converged is the gating: `feature:`, `custom-feature:` and `global-feature:` read the same data, so a row disappears when es_features.cfg takes it over, as before.
  - The CORES USED `#if` became `env:HW_DEVICE=...`, so these menus no longer need a per-device ES build either.
  - Testing: desktop builds against the Phase 2 build, with a test `es_systems.cfg` (a system with two emulators and three cores, one with a single emulator, games) and a small `es_features.cfg` (a global feature, per-core features, a custom option that hides a built-in row). These are all pixel-identical: GAME SETTINGS with and without es_features.cfg and with the RetroAchievements and BIOS rows showing; its AI GAME TRANSLATION and LATENCY REDUCTION submenus; the per-system menu with and without es_features.cfg, opened from GAME SETTINGS and from a gamelist's options; switching emulator and core (the menu rebuilds with the right rows); SYSTEM OPTIONS against an SM8250 reference with every flag on; SCALING AND SHARPENING from System Settings and from a system; and the per-game menu from a game's options. Edits in each of them leave identical `system.cfg` files, including the per-game keys and LAUNCH THIS GAME AT STARTUP, apart from the DISPLAY MODE fix below. Not yet tried on a device.
  - Deliberate differences:
    - Rows are stored only when changed. The C++ stored every row on every close; since empty, `auto` and `default` values are not written to `system.cfg`, the file ends up the same.
    - Changing the emulator keeps the other rows' unsaved changes. The C++ reopened the menu and dropped them.
    - PER SYSTEM ADVANCED CONFIGURATION no longer saves GAME SETTINGS before it opens. Changes are saved when GAME SETTINGS closes, as everywhere else.
    - DISPLAY MODE (SYSTEM OPTIONS) stores the first mode as `60.000000 Hz`, like the others. When nothing was stored, the C++ kept the first mode's raw `output_modes` line, which `set_refresh_rate` in runemu.sh can't use.
    - CORES USED, MANGOHUD OVERLAY and HIDE CURSOR translate their "DEFAULT", and HIDE CURSOR's picker title no longer reads HIDE_CURSOR.
  - Not carried over (§10, Q6): VIDEO MODE in GAME SETTINGS and in the per-system options (needs `rocknix-resolution` / `batocera-resolution`, and no ROCKNIX emulator has the `videomode` feature), and EDIT / CREATE PADTOKEY PROFILE (needs `evmapy`).
- **Phase 4, Network Settings and cleanup.** Port Network Settings (deferred from Phase 1), then remove dead code (§10.1) and the remaining `#if` branches in the menu code (§10, Q3).
  - Status: Network Settings is config (`menus.d/10-network.xml`), with the IP address, ENABLE WI-FI, LOCAL PLAY MODE and WI-FI NETWORKS rows as builtins in `NetworkBuiltins.cpp` (§7). The RG552 `#ifdef RK3399` row became `env:HW_DEVICE=RK3399`. `openNetworkSettings`, `IsTailscaleUp`, `IsZeroTierUp` and the country table are gone.
  - Engine additions: `<info>` takes `<option>` children that label its value (INTERNET STATUS shows CONNECTED for `1`), and `message` with `show-output` puts the message in front of the output in one box (§5.2), for the USB network address and the Tailscale login link.
  - Dead code removed (§10.1): `openDmdSettings`, `openMultiScreensSettings`, `openEmulatorSettings` and `openSystemEmulatorSettings` (Windows), `openServicesSettings`, `openFormatDriveSettings`, `openUnmountDriveSettings`, `createVideoResolutionModeOptionList`, the `services` and `format-drive` openers, and the Batocera-only hotkey, global hotkey and keyboard-to-pad screens in Controllers.
  - Every `WIN32`, `BATOCERA`, `_RPI_`, `_ENABLE_KODI_` and `ROCKNIX` conditional in `GuiMenu.cpp` and the menu screens (`GuiSettings`, `GuiControllersSettings`, `GuiSystemInformation`, `GuiRetroAchievementsSettings`, `GuiGeneralScreensaverOptions`, `GuiCollectionSystemsOptions`, `GuiWifi`, `GuiBluetoothDevices`) was resolved for ROCKNIX: the ROCKNIX branch kept, the others deleted. `GuiMenu.cpp` went from 3,524 to 2,311 lines. Platform code outside the menus is untouched (§10, Q3), including the netplay lobby, image viewer and keyboard layout screens, which aren't menus.
  - Governors: the CPU and GPU governor rows now work on x86_64 too. They load the profile.d frequency functions through a login shell, so they use `100-amd64-freqfunctions` there, and the CPU list comes from its `get_available_cpu_governors`. Nothing calls `ApiSystem::getAvailableCpuGovernors` or `getAvailableGpuGovernors` any more, so the distro's `patches/x86_64/cpugov.patch` still applies but has no effect, and can be dropped when the distro moves to this version.
  - Testing: desktop builds against the Phase 3 build, with stand-ins for `wifictl`, `usbgadget`, `tailscale`, `zerotier-cli`, `rclonectl`, `wg-quick` and `internalwifi`. These are pixel-identical and leave identical `system.cfg` files and script calls: every page of Network Settings; turning Wi-Fi on, changing the country, turning local play on and choosing a LOCAL PLAY ID; changing the country with Wi-Fi already on, then turning it off; turning local play off; turning every service on and then off; USB GADGET FUNCTION set to network (the address box); WIREGUARD VPN and the RK3399 GPIO row against an RK3399 reference. The main menu, USER INTERFACE SETTINGS (with the touchscreen row), Controllers, GAME COLLECTION SETTINGS, Screensaver, INFORMATION and QUIT are pixel-identical after the `#if` cleanup. The governor rows were checked on ARM and x86_64 stand-ins, and DISPLAY MODE and LED COLOR run the same commands as before. Not yet tried on a device.
  - Deliberate differences:
    - TAILSCALE VPN and ZeroTier One go back off when the service doesn't come up. The C++ stored `0` but left the switch on (§10.2). The Tailscale login box is unchanged.
    - Turning Wi-Fi or local play on or off keeps the other rows' unsaved changes. The C++ reopened the menu and dropped them.
    - Service switches store their value only when the command succeeds (§10, Q2), and turning SSH or Samba off uses `rm -f`, so a missing marker file isn't a failure.
    - Choosing DEFAULT for the CPU governor on ARM is stored. Since Phase 2 the menu tried to run a `default` function that `099-freqfunctions` doesn't define, so the old governor stayed.
    - Commands that run in a login shell get the value in `MENU_VALUE` instead of `"$1"`, because a sourced profile.d file that runs `set` would replace `"$1"`.

Translation: labels and descriptions go through gettext with the same strings as today, so the existing `.po` files keep working. An extraction step (`xgettext` ITS rules or a small script) adds strings from the XML to `es-app.pot`.

## 10. Open questions for maintainers

sydarn approved the spec as proposed. That settles Q1 (XML) and Q2 (store only on success). Q3–Q6 had no proposal, so these are the working defaults until someone says otherwise:

- **Q3:** decided for Phase 4 (2026-12-18): the menu code (`GuiMenu.cpp` and the menu screens) becomes ROCKNIX-only, as Phases 1–3 already did for the menus they ported. Windows, Batocera and Raspberry Pi code elsewhere in es-app and es-core stays, so the rest of the tree still merges with upstream batocera-emulationstation.
- **Q4:** the paths in §4.
- **Q5:** each ported row keeps its current timing, per the behaviour-identical principle.
- **Q6:** dead rows are simply not carried over when their menu is ported. The rest of the dead C++ went in Phase 4.

1. **XML OK?** The alternatives are TOML (needs a new library) or JSON (rapidjson is already linked, but comments aren't allowed).
2. **Store on failure?** Today most rows store the new value even if the command fails. Keyboard stores only on success. The proposal is to store only on success everywhere, which is a small behaviour change.
3. **Non-ROCKNIX code.** Should `#ifdef BATOCERA` / `WIN32` / `_RPI_` branches stay so the code remains mergeable with upstream batocera-emulationstation, or can ROCKNIX ES drop them? This affects how far Phase 4 goes and relates to the "unified ES fork" question.
4. **Paths.** Which concrete directories should hold distro and user `menus.d`? `/usr/config` is copied to `/storage`, so distro menus there wouldn't update with the OS.
5. **Default apply timing.** Normalise everything to close-time, or keep each row's current timing exactly?
6. **Dead code.** Remove it in Phase 1, or wait until each menu is ported?

### 10.1 Dead code on ROCKNIX (found during the inventory)

All of this is gone as of Phase 4: rows were left out when their menu was ported, and the remaining functions were deleted.

None of the following scripts exist in distribution `next`: `batocera-services`, `batocera-support`, `batocera-format`, `batocera-store`, `batocera-upgrade-torrent`, `batocera-overclock`, `batocera-resolution`, `set-audio`. Every row gated on them is hidden or broken on ROCKNIX:

- SERVICES submenu
- CREATE A SUPPORT FILE
- FORMAT A DISK
- CONTENT DOWNLOADER
- torrent updates
- OVERCLOCK (options are hardcoded as `echo no`)
- AUDIO OUTPUT / AUDIO PROFILE
- VIDEO MODE options

Also unreachable:

- the RetroAchievements / Netplay / Missing BIOS block in System Settings (~2752)
- `openDmdSettings`
- `openMultiScreensSettings`, which has no rows when ROCKNIX is defined
- `openEmulatorSettings`
- the two `#if GAMEFORCE` rows

### 10.2 Bugs found on the way (worth deciding whether to keep in the port)

- `setrootpass <password>` runs unquoted on every menu close, even unchanged (`GuiMenu.cpp:3200`). Fixed in Phase 2.
- The CPU and GPU governor commands run on every close of System Settings, even unchanged. Fixed in Phase 2.
- MERGED STORAGE PRIMARY CARD never saves its value to disk, and restarts `rocknix-automount` with the value as an extra argument. AUTOMOUNT, MERGED STORAGE and COOLING PROFILE restart their service before the setting is saved, so the service reads the old value. Fixed in Phase 2 with `save-first`.
- VIDEO FILTER is gated on the *shaders* script and on `hasGlobalFeature("shaderset")`, not on videofilters (`:4163`). Kept as it is in Phase 3, since changing which systems show the row is a behaviour change to agree on first.
- The resolution capability checks `rocknix-resolution`, but the options come from `batocera-resolution` (`ApiSystem.cpp:685`, `:2189`).
- AUDIO OUTPUT labels join tokens without a space.
- DECORATION SET compares against translated "AUTO"/"NONE" strings.
- The `_("HIDE_CURSOR")` label has an underscore (`:3401`). Fixed in Phase 3.
- CORES USED's "DEFAULT" isn't translated, nor MANGOHUD OVERLAY's and HIDE CURSOR's. Fixed in Phase 3.
- The per-system DISPLAY MODE stores the first mode's raw `output_modes` line when nothing was stored yet. Fixed in Phase 3.
- Tailscale and ZeroTier store the result of a status check, not the switch position. The switch can show "on" while `0` is stored. Fixed in Phase 4.
- Choosing DEFAULT for the CPU governor did nothing on ARM after Phase 2 (`099-freqfunctions` has no `default` function), and neither governor list worked on x86_64. Fixed in Phase 4.
- BATTERY WARNING THRESHOLD writes its default to `SystemConf` every time the menu is built.
