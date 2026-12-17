# GuiMenu.cpp inventory, part 1 (lines 1-1613), ROCKNIX build

Source: es-app/src/guis/GuiMenu.cpp. Read-only catalogue.

## Conventions and facts that apply to every row

- `GuiSettings` (GuiSettings.cpp ~L87-94) runs all `addSaveFunc` lambdas when the menu is closed, then calls `Settings::saveFile()` and `SystemConf::saveSystemConf()`. So "store only" below means the value is written on menu close, not on toggle. The exceptions are rows that use `setOnChangedCallback` or `setSelectedChangedCallback`, which act immediately. Those are marked "IMMEDIATE".
- `GuiSettings::addSwitch(label, [desc], key, storeInSettings, onChanged)`: `storeInSettings=true` means `Settings:` (es_settings.cfg), `false` means `SystemConf:` (system.conf). `onChanged` runs on close, only if the value changed.
- `Settings::setX()` returns a "changed" bool. Several rows use it to set `s->setVariable("reboot")`, which makes the Developer menu's `onFinalize` show the notification "REBOOT REQUIRED TO APPLY THE NEW CONFIGURATION".
- `ApiSystem::isScriptingSupported(X)` is only an existence check of `/usr/bin/<exe>`. The mapping used in this range:
  - KODI -> `kodi`
  - WIFI -> `wifictl`
  - SUPPORTFILE -> `batocera-support`
  - DISKFORMAT -> `batocera-format`
  - BATOCERASTORE -> `batocera-store`
  - THEBEZELPROJECT -> `rocknix-es-thebezelproject`
  - UPGRADE -> `rocknix-update`
  - UPGRADEVIATORRENT -> `batocera-upgrade-torrent`
  - SERVICES -> `batocera-services`
  - RESOLUTION -> `rocknix-resolution`
  - THEMESDOWNLOADER, DECORATIONS and GAMESETTINGS have no case in the switch, so they always return true.
  - RETROACHIVEMENTS returns true only if `CHEEVOS_DEV_LOGIN` is defined.
- "Reachable" note: some functions are compiled on ROCKNIX but only called from BATOCERA-only code. Those rows are marked UNREACHABLE.
- Skipped, not compiled for ROCKNIX (about 281 lines):
  - L181-206: `#else` of the main menu `#if BATOCERA||ROCKNIX`, 26 lines.
  - L223-225: `#ifdef WIN32` QUIT entry, 3 lines.
  - L681-855: `#ifdef BATOCERA` body of openMultiScreensSettings (backglass, video output 2/3, resolution, rotation), 175 lines.
  - L929-949: `#ifdef _RPI_` OMX player, 21 lines.
  - L1200-1206: `#if WIN32 && !_DEBUG` COMPLETE QUIT MENU, 7 lines.
  - L1215-1236: `#if !defined(ROCKNIX)` InvertButtons and GameOptionsAtNorth, 22 lines.
  - L1275-1287: `#if defined(WIN32)` HID joysticks and network indicator, 13 lines.
  - L1406-1419: `#if BATOCERA` ARCHITECTURE UPDATE, 14 lines.
  - Includes and macros at L68-80 are not menu rows and were not counted.

Class key: DECL, DECL+SCRIPT, BUILTIN (as defined in the task).
Note on BUILTIN: rows whose only ES-internal part is a single named call after change (e.g. `Renderer::setSwapInterval()`, `Log::init()`) are marked BUILTIN as instructed. A generic `hook: <name>` field in the schema would turn them into DECL. They are tagged "(hook only)" in the notes.

## 1. Main menu (GuiMenu constructor L97-232 and addVersionInfo L387-424)

Path prefix: Main. Entries are built with `GuiMenu::addEntry(label, arrow, fn, iconName)`, so each row also has an **icon name**. The schema needs an `icon` field. All main-menu submenu targets are outside my range, except the ones noted.

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility | class |
|---|---|---|---|---|---|---|---|---|
| 151 | Main | KODI MEDIA CENTER (icon iconKodi, no arrow) | action | none | n/a | `delete this` (closes menu), then `ApiSystem::launchKodi(window)`: `InputManager::configureEmulators()` and `launchExternalWindow_before/after` around `system("batocera-kodi <controller-args>")`. The call is made after the menu is deleted. | `_ENABLE_KODI_` (CMake, unless DISABLE_KODI) AND `SystemConf kodi.enabled` (default true) AND isScriptingSupported(KODI). Not inside isFullUI, so shown in kid mode too. | BUILTIN |
| 165 | Main | RETROACHIEVEMENTS (iconRetroachievements) | action | none | n/a | `checkNetwork()` then `GuiRetroAchievements::show(window)` | isScriptingSupported(RETROACHIVEMENTS) (needs CHEEVOS_DEV_LOGIN) AND `SystemConf global.retroachievements` AND `Settings RetroachievementsMenuitem` AND `SystemConf global.retroachievements.username` != "" | BUILTIN |
| 173 | Main | GAME SETTINGS (iconGames) | submenu | none | n/a | `openGamesSettings()` (out of range) | isFullUI (UI mode not Kid/Kiosk) | DECL |
| 174 | Main | label = `GuiControllersSettings::getControllersSettingsLabel()` (iconControllers) | submenu | none | computed label (static string in GuiControllersSettings.cpp) | `GuiControllersSettings::openControllersSettings(window)` (own GUI) | isFullUI | BUILTIN |
| 175 | Main | USER INTERFACE SETTINGS (iconUI) | submenu | none | n/a | `openUISettings()` (out of range) | isFullUI | DECL |
| 176 | Main | GAME COLLECTION SETTINGS (iconAdvanced) | action | none | n/a | `openCollectionSystemSettings()`: if `ThreadedScraper::isRunning() \|\| ThreadedHasher::isRunning()` shows msgbox "THIS FUNCTION IS DISABLED WHILE THE SCRAPER IS RUNNING", else pushes `GuiCollectionSystemsOptions` | isFullUI | BUILTIN |
| 177 | Main | SOUND SETTINGS (iconSound) | submenu | none | n/a | `openSoundSettings()` (out of range) | isFullUI | DECL |
| 180 | Main | NETWORK SETTINGS (iconNetwork) | submenu | none | n/a | `openNetworkSettings()` (out of range) | isFullUI AND isScriptingSupported(WIFI) (`/usr/bin/wifictl`) | DECL |
| 208 | Main | SCRAPER (iconScraper) | action | none | n/a | `openScraperSettings()` pushes `GuiScraperStart` | isFullUI | BUILTIN |
| 213 | Main | UPDATES & DOWNLOADS (iconUpdates) | submenu | none | n/a | `openUpdatesSettings()` (section 4) | isFullUI AND (BATOCERASTORE \|\| THEMESDOWNLOADER \|\| (THEBEZELPROJECT && DECORATIONS) \|\| UPGRADE). THEMESDOWNLOADER is always true, so this is effectively always shown. | DECL |
| 215 | Main | SYSTEM SETTINGS (iconSystem) | submenu | none | n/a | `openSystemSettings()` (out of range, starts L1611) | isFullUI | DECL |
| 219 | Main | INFORMATION (iconSystem) | action | none | n/a | `openSystemInformations()` pushes `GuiSystemInformation` | NOT isFullUI (kid/kiosk mode) | BUILTIN |
| 220 | Main | UNLOCK USER INTERFACE MODE (iconAdvanced) | action | `Settings:UIMode` | n/a | `exitKidMode()`: if UIMode=="Basic" set to "Full"; else push `ExitKidModeMsgBox` (custom GuiSettings subclass that forwards input to `UIModeController::listen` for the unlock code) | NOT isFullUI | BUILTIN |
| 226 | Main | QUIT (iconQuit) | submenu | none | n/a | `openQuitMenu()` (out of range) | always (arrow is `true`; the WIN32 variant L223-225 is skipped) | DECL |
| ~392 | Main (footer / subtitle) | version label: `"ROCKNIX " + OS_VERSION + " (" + OS_BUILD + ")"` | info | none | computed: env `OS_VERSION`, `OS_BUILD` via `ApiSystem::getVersion()` and `getVersion(true)` | With fullScreenMenus: `mMenu.setSubTitle(label)` plus a BACK button (`delete this`). Otherwise the text is placed in the button grid as the footer. | label shown only if `getVersion()` is non-empty | DECL |

Notes on the main menu:
- The visibility predicates are mixed: ifdefs, UI mode (`isFullUI`), SystemConf and Settings keys, and executable existence. The schema needs a small boolean expression language.
- Entry order is the code order. The `QUIT` label is the only entry with a different arrow flag in WIN32.
- The header comment (L102-112) lists "KODI, GAMES, CONTROLLER & BLUETOOTH, UI, SOUND, NETWORK, SCRAPER, SYSTEM, QUIT". It is out of date relative to the actual entries.

## 2. SYSTEM MANAGEMENT AND RESET (openResetOptions, L240-368)

Path prefix: `Main > SYSTEM SETTINGS > SYSTEM MANAGEMENT AND RESET` (opened at L3205, only if isFullUI). The title is `SYSTEM MANAGEMENT AND RESET`. Every action is a confirm dialog (`GuiMsgBox` YES/NO) followed by `Utils::Platform::runSystemCommand("/usr/bin/run \"<cmd>\"", "", nullptr)`. `/usr/bin/run` is a wrapper script, so the real work is done in other scripts.

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility | class |
|---|---|---|---|---|---|---|---|---|
| 255 | Reset | DATA MANAGEMENT | group-header | none | n/a | n/a | always | DECL |
| 256 | Reset | BACKUP CONFIGURATIONS | action (confirm) | none | n/a | Confirm text warns that ES restarts and that `/storage/roms/backup/ROCKNIX_BACKUP.zip` must be copied away. Command: `/usr/bin/run "/usr/bin/backuptool backup"` | always | DECL |
| 263 | Reset | RESTORE FROM BACKUP | action (confirm) | none | n/a | Confirm text warns of reboot and overwrite. Command: `/usr/bin/run "/usr/bin/backuptool restore"` | always | DECL |
| 270 | Reset | CLEAN GAMELISTS & REMOVE UNUSED MEDIA | action (confirm) | none | n/a | Confirm "ARE YOU SURE?". The lambda uses `[&]` and loops `SystemData::sSystemVector` calling `cleanupGamelist(system)` (no splash/progress here, unlike the Developer copy at L1030). Possible dangling reference: `[&]` captures stack variables of the enclosing lambda. | always | BUILTIN |
| 282 | Reset | EMULATOR MANAGEMENT | group-header | none | n/a | n/a | always | DECL |
| 283 | Reset | RESET RETROARCH CONFIG TO DEFAULT | action (confirm) | none | n/a | `/usr/bin/run "/usr/bin/factoryreset retroarch"` | always | DECL |
| 290 | Reset | RESET OVERLAYS (CORES, CHEATS, JOYPADS, ETC) | action (confirm) | none | n/a | `/usr/bin/run "/usr/bin/factoryreset overlays"` | always | DECL |
| 297 | Reset | FULLY RESET RETROARCH | action (confirm) | none | n/a | `/usr/bin/run "/usr/bin/factoryreset retroarch-full && /usr/bin/factoryreset overlays"` (compound shell inside the quotes) | always | DECL |
| 304 | Reset | RESET MEDNAFEN CONFIG TO DEFAULT | action (confirm) | none | n/a | `/usr/bin/run "/usr/bin/factoryreset mednafen"` | always | DECL |
| 311 | Reset | RESET STANDALONE EMULATOR CONFIGS TO DEFAULT | action (confirm) | none | n/a | `/usr/bin/run "/usr/bin/factoryreset standalone"` | always | DECL |
| 318 | Reset | FULLY RESET PORTMASTER | action (confirm) | none | n/a | `/usr/bin/run "/usr/bin/factoryreset portmaster"`. The confirm text has a typo, "RESET RESET PORTMASTER". Also uses spaces for indentation. | always | DECL |
| 325 | Reset | SYSTEM MANAGEMENT | group-header | none | n/a | n/a | always | DECL |
| 327 | Reset | AUDIO RESET | action (confirm) | none | n/a | `/usr/bin/run "/usr/bin/factoryreset audio"` (text says the system will reboot) | always | DECL |
| 335 | Reset | RESET BATTERY FUEL GAUGE | action (confirm) | none | n/a | `/usr/bin/run "/usr/bin/factoryreset rk817-fuelgauge"` | env `DEVICE_RK817_FUEL_GAUGE == "true"` | DECL |
| 344 | Reset | CALIBRATE DISPLAY REFRESH RATE | action (confirm) | none | n/a | `/usr/bin/run "/usr/bin/rocknix-panel-calibration"` | env `DEVICE_PANEL_CALIBRATION == "true"` | DECL |
| 353 | Reset | RESET BATTERYPLUS CALIBRATION | action (confirm) | none | n/a | `/usr/bin/run "/usr/bin/factoryreset batteryplus"`. Confirm text is just "ARE YOU SURE?". | `#if defined(BATTERYPLUS)` (S922X only) | DECL |
| 361 | Reset | FACTORY RESET | action (confirm) | none | n/a | `/usr/bin/run "/usr/bin/factoryreset ALL"` | always | DECL |

## 3. SERVICES, ZRAM, DMD, MULTISCREENS

### 3a. SERVICES (openServicesSettings, L520-541)

Called from L3128 (isFullUI and isScriptingSupported(SERVICES)) or L3182 (non-Batocera branch, also requires `getServices().size()`). Path: `Main > SYSTEM SETTINGS > ADVANCED > SERVICES`.

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility | class |
|---|---|---|---|---|---|---|---|---|
| 534 | Services | one row per service, label = service name (untranslated) | switch (dynamic, repeated) | none (state lives in the service manager) | `ApiSystem::getServices()` = `batocera-services list`, lines `name;*` (enabled) or `name;` | IMMEDIATE (`setOnChangedCallback`): `ApiSystem::enableService(name, state)` runs `batocera-services enable\|disable <name>` and, if that succeeded, `batocera-services start\|stop <name>`. The name is quoted if it contains a space. | the whole menu entry needs SERVICES and a non-empty list; rows are one per service | DECL+SCRIPT (needs a "dynamic rows from script output" primitive; the script `batocera-services` already exists) |

### 3b. ZRAM SWAP (openZramSettings, L550-596)

Called from L2300. Path: `Main > SYSTEM SETTINGS > ZRAM SWAP` (the visibility of L2300 was not checked, it is in out-of-range code).

State is read once at open with `ApiSystem::executeScriptLegacy("/usr/bin/rocknix-memory-manager --get-zram")`. Line 0 is the size (`"0"` = off, else e.g. `100%`) and line 1 is the algo (`zstd` or other). A size not in the list {50%,75%,100%,125%,150%} is coerced to `100%`.

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility | class |
|---|---|---|---|---|---|---|---|---|
| 564 | Zram | ENABLE ZRAM (desc: "Compresses unused memory...") | switch | none (state is in rocknix-memory-manager) | `rocknix-memory-manager --get-zram` line 0 != "0" | IMMEDIATE: `rocknix-memory-manager --zram-size <size or 0> --zram-algo <zstd\|lz4> --reload` (size = the size read at open, or `0` when switched off; algo = the zstd flag read at open). Then `delete s` and `openZramSettings()` re-open the menu, so visibility of the next two rows is rebuilt. | always | DECL+SCRIPT |
| 570 | Zram | ZSTD COMPRESSION (desc about 10-minute recompress) | switch | none | `--get-zram` line 1 == "zstd" | Applied on menu close via `addSaveFunc` (shared with the size row): only if size or zstd differs from the values read at open, run `rocknix-memory-manager --zram-size <sel> --zram-algo <zstd\|lz4> --reload` | only when zram is currently enabled (menu is rebuilt on toggle) | DECL+SCRIPT |
| 575 | Zram | ZRAM SIZE (desc "Swap space, as a percent of total RAM...") | list | none | static: 50%, 75%, 100%, 125%, 150% (value = same string) | same save func as ZSTD row. One command takes both fields. | only when zram is enabled | DECL+SCRIPT |

Script needs: a single `rocknix-memory-manager --get-zram` output format is already usable, but two rows must be saved together into one command with two fields. Either a "grouped save" primitive, or a script `rocknix-memory-manager --set <size> <algo>`. Either way a "reload menu after change" primitive (or `visible_if: <sibling>` evaluated live) is needed.

### 3c. DMD (openDmdSettings, L598-670): compiled but UNREACHABLE on ROCKNIX

The only caller is L2910 under `#ifdef BATOCERA`. The body has no ifdefs, so it is compiled. Path would be `Main > SYSTEM SETTINGS > DMD`.

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility | class |
|---|---|---|---|---|---|---|---|---|
| 610 | DMD | SERVER (desc "dmd server") | list | none (derived from services: `dmd_real` or `dmd_simulator` enabled) | static: DISABLED "" , DMDSERVER (for real dmd) `dmd_real`, SIMULATOR (for web dmd) `dmd_simulator`. Current value computed from `getServices()`. | On close, if changed: `enableService(old, false)` then `enableService(new, true)` (each = `batocera-services enable/disable <n>` then `start/stop <n>`). Shows notification "DMDSERVER stopped / restarted / started" (with U+F011 prefix). | UNREACHABLE (BATOCERA caller) | DECL+SCRIPT |
| 616 | DMD | FORMAT (desc "dmd matrix size") | list | `SystemConf:dmd.format` | static: AUTO "", SD `sd`, HD `hd` | save only if changed; `saveSystemConf()` | same | DECL |
| 618 | DMD | ZEDMD | group-header | none | n/a | n/a | same | DECL |
| 624 | DMD | BRIGHTNESS | list | `SystemConf:dmd.zedmd.brightness` | static: AUTO "", 0..15 | save; also sets "needRestart", which causes the same stop/start of the current server (and the same notification) even if the server entry did not change | same | DECL+SCRIPT |

### 3d. MULTISCREENS (openMultiScreensSettings, L672-865)

Called only from L2914 under `#ifdef BATOCERA`. The whole content is inside `#ifdef BATOCERA` (L681-855, 175 lines skipped). For ROCKNIX the function compiles to an empty `GuiSettings` with only an `onFinalize` that calls `quitES(QUIT)` if `exitreboot` is set. **0 rows.** It is dead code on ROCKNIX.

## 4. FRONTEND DEVELOPER OPTIONS (openDeveloperSettings, L868-1342)

Path prefix `DEV` = `Main > SYSTEM SETTINGS > FRONTEND DEVELOPER OPTIONS` (shown only when isFullUI). Unless noted, rows are always visible. Common finalize (L1331-1342): if `reboot` variable is set, show the "REBOOT REQUIRED..." notification. If `reloadAll` is set, call `ViewController::reloadAll`. `reloadAll` is only ever set in the skipped `!ROCKNIX` block, so it is dead on ROCKNIX. `exitreboot` is set by the PUBLIC WEB API row, but this menu's onFinalize does not act on it (dead variable here).

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility | class |
|---|---|---|---|---|---|---|---|---|
| 875 | DEV | VIDEO OPTIONS | group-header | none | n/a | n/a | always | DECL |
| 880 | DEV | VRAM LIMIT | slider (40..1000, step 10, unit "Mb") | `Settings:MaxVRAM` (int) | n/a | store only | always | DECL |
| 883 | DEV | SHOW FRAMERATE (desc: "Also turns on the emulator's native FPS counter, if available.") | switch | `Settings:DrawFramerate` | n/a | store only | always | DECL |
| 884 | DEV | VSYNC | switch | `Settings:VSync` | n/a | after change: `Renderer::setSwapInterval()` (hook only) | always | BUILTIN |
| 893 | DEV | ANTI-ALIASING (MSAA) | list (int) | `Settings:AntiAliasing` | static: DISABLED 0, 2X, 4X | store; if changed, sets `reboot` (notification on close). If no item matches, selects first. | always | DECL |
| 911 | DEV | FPS LIMIT | list (int) | `Settings:FpsLimit` (via `Settings::FpsLimit()`/`setFpsLimit`) | static: NO 0, 25, 30, 50, 60, 75, 90, 100, 120, 144 | store only | always | DECL |
| 918 | DEV | OVERSCAN | switch | `Settings:Overscan` | n/a | if changed: `ApiSystem::setOverscan(state)` runs script `rocknix-config overscan enable\|disable` | `#if BATOCERA \|\| ROCKNIX` (true here) | DECL |
| 951 | DEV | TOOLS | group-header | none | n/a | n/a | always | DECL |
| 960 | DEV | STOP LAUNCHING THIS GAME AT STARTUP (description = computed `stem(path) [stem(parent dir)]`) | action | `SystemConf:global.bootgame.path`, `global.bootgame.cmd` (both cleared) | n/a | sets both keys to "" and closes the menu (`s->close()`); the menu's save flow then writes system.conf | `#ifndef WIN32` (true) AND `SystemConf global.bootgame.path` non-empty | DECL (needs "set keys" action and computed description from a key) |
| 975 | DEV | ENABLE PUBLIC WEB API ACCESS (desc: "Allow public web access API using http://<hostname>:1234") | switch | `Settings:PublicWebAccess` | n/a | if changed: sets `reboot` and `exitreboot`. Description is computed: hostname = lower(`SystemConf system.hostname`, fallback `127.0.0.1`). | always | DECL |
| 1001 | DEV | LOG LEVEL | list (string) | `Settings:LogLevel` ("default" stored as "") | static: default, disabled, warning, error, debug (each passed through `_()` as a variable) | if changed: `Log::init()` | always | BUILTIN (hook only) |
| 1013 | DEV | CREATE A SUPPORT FILE | action (confirm + result box) | none | n/a | Confirm "CREATE A SUPPORT FILE? THIS INCLUDES ALL DATA IN YOUR SYSTEM FOLDER." Then `ApiSystem::generateSupportFile()` = `batocera-support`; on success msgbox "SUPPORT FILE CREATED IN SAVES FOLDER", else "SUPPORT FILE CREATION FAILED". | isScriptingSupported(SUPPORTFILE) (`/usr/bin/batocera-support`) | DECL (command with success/failure messages) |
| 1028 | DEV | FORMAT A DISK | submenu | none | n/a | `openFormatDriveSettings()` (defined at L6929, out of range) | isScriptingSupported(DISKFORMAT) (`/usr/bin/batocera-format`) | BUILTIN (reference, not catalogued here) |
| 1030 | DEV | CLEAN GAMELISTS & REMOVE UNUSED MEDIA (desc: "Remove unused entries...") | action (confirm) | none | n/a | Confirm; then loop over `SystemData::sSystemVector`: `window->renderSplashScreen("Cleaning: <fullname>", progress)`, `cleanupGamelist(system)`; then `closeSplashScreen()`. Uses `[&]` capture. | always | BUILTIN |
| 1046 | DEV | RESET GAMELISTS USAGE DATA (desc about GameTime/PlayCount/LastPlayed) | action (confirm) | none | n/a | Confirm; loop with splash `resetGamelistUsageData(system)`; `closeSplashScreen()`; `ViewController::reloadAllGames(window, false)` | always | BUILTIN |
| 1064 | DEV | RESET FILE EXTENSIONS (desc "Reset customized file extensions filters...") | action | `Settings:<systemName>.HiddenExt` = "" for every system | n/a | loop over systems, `Settings::saveFile()`, `ViewController::reloadAllGames(window,false)`. No confirm. | always | BUILTIN |
| 1074 | DEV | REDETECT ALL GAMES' LANG/REGION | action (no arrow) | none (writes game metadata) | n/a | `GuiLoading<int>` runs on a worker: for each non-collection game system, for all GAME files `detectLanguageAndRegion(true)` | always | BUILTIN |
| 1092 | DEV | FIND ALL GAMES WITH NETPLAY/ACHIEVEMENTS | action (no arrow) | none | n/a | `ThreadedHasher::start(window, HASH_ALL, true)` | always | BUILTIN |
| 1094 | DEV | CLEAR CACHES | action | none | n/a | Deletes files in `<UserEmulationStationPath>/tmp/`, `Utils::FileSystem::getTempPath()`, `getPdfTempPath()`, then `ViewController::reloadAllGames(window,false)`. No confirm. | always | BUILTIN |
| 1105 | DEV | DISPLAY SETTINGS | group-header | none | n/a | n/a | always | DECL |
| 1110 | DEV | MENU FONT SCALE | list (string) | `Settings:MenuFontScale` | static: AUTO "", 100%/1.0, 110%/1.1, 125%/1.25, 133%/1.31, 150%/1.5, 175%/1.75, 200%/2, 75%/0.75, 50%/0.5 | if changed sets `reboot` | always | DECL |
| 1116 | DEV | THEME FONT SCALE | list (string) | `Settings:FontScale` | same list as above (copy-paste) | if changed sets `reboot` | always | DECL |
| 1121 | DEV | FULL SCREEN MENUS | list (string) | `Settings:FullScreenMenu` | static: AUTO "", YES `true`, NO `false` | if changed sets `reboot` | always | DECL |
| 1126 | DEV | FORCE SMALL SCREEN THEMING | list (string) | `Settings:ForceSmallScreen` | static: AUTO "", YES `true`, NO `false` | if changed sets `reboot` | always | DECL |
| 1131 | DEV | DATA MANAGEMENT | group-header | none | n/a | n/a | always | DECL |
| 1136 | DEV | IGNORE MULTI-FILE DISK CONTENT (CUE/GDI/CCD/M3U) | switch | `Settings:RemoveMultiDiskContent` | n/a | store only | always | DECL |
| 1142 | DEV | ENABLE GAME FILTERING (desc "Whether to show or hide game filtering...") | switch (inverted) | `Settings:ForceDisableFilters` (stored inverted: state = !value) | n/a | store only | always | DECL (needs `invert: true`) |
| 1151 | DEV | SAVE METADATA ON EXIT | switch | `Settings:SaveGamelistsOnExit` | n/a | store only | always | DECL |
| 1157 | DEV | PARSE GAMELISTS ONLY (desc "Debug tool: ...") | switch | `Settings:ParseGamelistOnly` | n/a | store only | always | DECL |
| 1163 | DEV | SEARCH FOR LOCAL ART (desc ...) | switch | `Settings:LocalArt` | n/a | store only | always | DECL |
| 1166 | DEV | USER INTERFACE | group-header | none | n/a | n/a | always | DECL |
| 1171 | DEV | CAROUSEL TRANSITIONS | switch | `Settings:MoveCarousel` | n/a | store only | always | DECL |
| 1177 | DEV | QUICK SYSTEM SELECT | switch | `Settings:QuickSystemSelect` | n/a | store only | always | DECL |
| 1183 | DEV | QUICK JUMP LETTER | switch | `Settings:QuickJumpLetter` | n/a | store only | always | DECL |
| 1189 | DEV | ON-SCREEN KEYBOARD | switch | `Settings:UseOSK` | n/a | store only | always | DECL |
| 1196 | DEV | HIDE EMULATIONSTATION WHEN RUNNING A GAME | switch | `Settings:HideWindow` | n/a | store only | `#if defined(_WIN32) \|\| defined(X86) \|\| defined(X86_64)`: compiled only on x86 device builds, not on ARM ROCKNIX builds | DECL |
| 1212 | DEV | RETROARCH MENU DRIVER | list (string) | `SystemConf:global.retroarch.menu_driver` | static: AUTO "", rgui, xmb, ozone, glui | store only | isScriptingSupported(GAMESETTINGS), which is always true | DECL |
| 1239 | DEV | CONTROL EMULATIONSTATION WITH FIRST JOYSTICK ONLY | switch | `Settings:FirstJoystickOnly` | n/a | store only | always | DECL |
| 1243 | DEV | RIGHT ANALOG STICK CHANGES VOLUME (desc "Move the right stick up/down...") | switch | `Settings:RightStickVolume` | n/a | store only | always | DECL |
| 1251 | DEV | GUN MOVE TOLERENCE (sic) | slider (0..10 step 0.1, unit "%") | `Settings:GunMoveTolerence` (float) | n/a | store only | always (inside a bare `{}` block; the `#if` is commented out) | DECL |
| 1262 | DEV | ENABLE PS3 CONTROLLER SUPPORT (desc "Might have negative impact on security.") | switch | `SystemConf:controllers.ps3.enabled` | n/a | if value changed: `setBool`, `saveSystemConf()`, and if `SystemConf controllers.bluetooth.enabled` is true, `ApiSystem::enableBluetooth()` runs `rocknix-bluetooth enable 2>&1 >/dev/null` | `#if BATOCERA \|\| ROCKNIX` (true) | DECL (command conditional on another key) |
| 1289 | DEV | OPTIMIZATIONS | group-header | none | n/a | n/a | always | DECL |
| 1294 | DEV | PRELOAD UI ELEMENTS ON BOOT (desc ...) | switch | `Settings:PreloadUI` | n/a | store only | always | DECL |
| 1300 | DEV | PRELOAD METADATA MEDIA ON BOOT (desc ...) | switch | `Settings:PreloadMedias` | n/a | store only | always | DECL |
| 1306 | DEV | THREADED LOADING | switch | `Settings:ThreadedLoading` | n/a | store only | always | DECL |
| 1312 | DEV | ASYNC IMAGE LOADING | switch | `Settings:AsyncImages` | n/a | store only | always | DECL |
| 1318 | DEV | OPTIMIZE IMAGES VRAM USE | switch | `Settings:OptimizeVRAM` | n/a | store only | always | DECL |
| 1324 | DEV | OPTIMIZE VIDEO VRAM USAGE | switch | `Settings:OptimizeVideo` | n/a | store only | always | DECL |
| 1327 | DEV | USE FILESYSTEM CACHE | switch | `Settings:UseFileCache` | n/a | on change: `Utils::FileSystem::FileSystemCache::reset()` (hook only) | always | BUILTIN (hook only) |

## 5. UPDATES & DOWNLOADS (openUpdatesSettings, L1344-1510)

Path prefix `UPD` = `Main > UPDATES & DOWNLOADS`.

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility | class |
|---|---|---|---|---|---|---|---|---|
| 1348 | UPD | DOWNLOADS | group-header | none | n/a | n/a | always | DECL |
| 1352 | UPD | CONTENT DOWNLOADER | action (submenu arrow) | none | n/a | `checkNetwork()` then push `GuiBatoceraStore` | isScriptingSupported(BATOCERASTORE) (`/usr/bin/batocera-store`) | BUILTIN |
| 1364 | UPD | THEMES | action | none | n/a | `checkNetwork()` then push `GuiThemeInstaller` | THEMESDOWNLOADER (always true) | BUILTIN |
| 1376 | UPD | THE BEZEL PROJECT | action | none | n/a | `checkNetwork()` then push `GuiBezelInstaller` | DECORATIONS (always true) AND THEBEZELPROJECT (`/usr/bin/rocknix-es-thebezelproject`) | BUILTIN |
| 1387 | UPD | SOFTWARE UPDATES | group-header | none | n/a | n/a | isScriptingSupported(UPGRADE) (`/usr/bin/rocknix-update`) | DECL |
| 1390 | UPD | CHECK FOR UPDATES | switch | `SystemConf:updates.enabled` (default false) | n/a | store only (on close) | UPGRADE | DECL |
| 1392 | UPD | FORCE NEXT UPDATE | switch | `SystemConf:updates.force` | n/a | store only | UPGRADE | DECL |
| 1399 | UPD | UPDATE BRANCH | list (string) | `SystemConf:updates.branch` | static: `auto`/auto, `release`/stable, `nightly`/nightly. The labels are lowercase and not translated (`_()` not used). | IMMEDIATE (`setSelectedChangedCallback`): `SystemConf::set` then `saveSystemConf()` | UPGRADE | DECL |
| 1411 | (skipped) | ARCHITECTURE UPDATE | n/a | n/a | n/a | n/a | `#if BATOCERA`, not compiled | n/a |
| 1422 | UPD | label depends on state: START UPDATE or APPLY UPDATE (`GuiUpdate::state == UPDATE_READY`) | action | none | n/a | `UPDATE_READY`: `Utils::Platform::quitES(RESTART)`. `UPDATER_RUNNING`: msgbox "UPDATER IS ALREADY RUNNING". Else `checkNetwork()` then push `GuiUpdate`. | UPGRADE | BUILTIN |
| 1440 | UPD | START LOCAL MEDIA UPDATE (no arrow) | action (confirm) | none | n/a | Confirm "REALLY UPDATE FROM LOCAL MEDIA?"; then `new ThreadedUpdater(window, "LOCAL")` | UPGRADE AND `ApiSystem::canLocalUpdate()` = exit code 0 of `batocera-upgrade --check-media-upgrade` (a script that does not exist in a ROCKNIX rootfs unless added; popen failure means false) | BUILTIN |
| 1451 | UPD | SOFTWARE UPDATES VIA TORRENT | group-header | none | n/a | n/a | isScriptingSupported(UPGRADEVIATORRENT) (`/usr/bin/batocera-upgrade-torrent`) | DECL |
| 1464 | UPD | SHARE UPDATES VIA TORRENT | switch | none (state = service `batocera_torrent` enabled in `batocera-services list`) | `getServices()` | IMMEDIATE: if state changed, `enableService("batocera_torrent", on/off)` (`batocera-services enable/disable` + `start/stop`), notification "Torrent update service started/stopped" (U+F011 prefix), then `delete updateGui` and `openUpdatesSettings(true)` which rebuilds the menu with the cursor on this row. | UPGRADEVIATORRENT | DECL+SCRIPT |
| 1491 | UPD | START UPDATE FROM TORRENT FILE (right side shows the status text) | action (confirm), with an info text on the row | none | status text = `batocera-upgrade-torrent --status` (first line) | Confirm "REALLY UPDATE FROM TORRENT FILE ?"; then `new ThreadedUpdater(window, "TORRENT")` | UPGRADEVIATORRENT AND service `batocera_torrent` enabled AND `torrentIsReadyForUpdate()` = exit code 0 of `batocera-upgrade-torrent --is-file-ready-to-update` | BUILTIN |
| 1500 | UPD | DOWNLOAD STATUS | info (text from script) | none | `batocera-upgrade-torrent --status` | n/a | UPGRADEVIATORRENT AND service enabled AND NOT ready for update | DECL+SCRIPT |

Torrent rows are Batocera-derived and the script `batocera-upgrade-torrent` is probably absent on ROCKNIX, so the group is likely never visible there. This was not checked against a rootfs.

## 6. SCALING AND SHARPENING (static openResolutionScalingSettings, L1560-1610; helper getScriptOutput L1521-1558 has no rows)

Called from L1892 (global, `configName == ""`) and L6349 (per system or per game, `configName` set). The menu path is therefore parameterised by scope: `<global or per-system or per-game settings> > SCALING AND SHARPENING`. Storage key prefix is `[<configName>.]rocknix.scaling.`. In a non-global scope each list gets an extra first option `DEFAULT` = "" meaning inherit.

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility | class |
|---|---|---|---|---|---|---|---|---|
| 1588 | Scaling | RENDER RESOLUTION (desc "Multiples set the emulator's resolution...") | list with in-list group headers | `SystemConf:[<cfg>.]rocknix.scaling.render` (global default "off") | static, in three parts: OFF `off`, MATCH EMULATOR `internal`; group "EMULATOR + DISPLAY": 0.25x..8x ORIGINAL (`0.25x`,`0.5x`,`0.75x`,`1x`,`2x`,`3x`,`4x`,`5x`,`6x`,`8x`); group "DISPLAY ONLY": 25..400 % OF SCREEN, filtered to values <= env `DEVICE_SCANOUT_MAX_RENDER` (default 400 if unset/<=0). A saved value not in the list is added as an extra item. | save only if changed (`changed()`), `SystemConf::set` | always | DECL+SCRIPT (needs: in-list groups, per-scope key prefix, DEFAULT entry, filter on an env var; alternatively a script that prints the option list) |
| 1606 | Scaling | SCALING FILTER (desc "Used when the render resolution differs...") | list | `SystemConf:[<cfg>.]rocknix.scaling.filter` (global default `hardware`) | static: SMOOTH `hardware`, EDGE-AWARE `hardware_edge`, NEAREST `hardware_nearest` | save if changed | env `DEVICE_SCANOUT_SHARPNESS` non-empty | DECL |
| 1607 | Scaling | EDGE STRENGTH (desc ...) | list | `...rocknix.scaling.edge` (default `32`) | static: LOW 16, MEDIUM 32, HIGH 96, MAXIMUM 255 | save if changed | same env check | DECL |
| 1608 | Scaling | SHARPENING (desc ...) | list | `...rocknix.scaling.sharpness` (default `0`) | static: OFF 0, LOW 2, MEDIUM 5, HIGH 8, MAXIMUM 10 | save if changed | same env check | DECL |

## Row counts

Counted mechanically from the class column of the tables above (rows with a line number). Group headers are counted as DECL. The skipped ARCHITECTURE UPDATE placeholder is excluded. MULTISCREENS has 0 rows.

| class | rows |
|---|---|
| DECL | 74 |
| DECL+SCRIPT | 9 |
| BUILTIN | 24 |
| total | 107 |

Of these, 4 DMD rows are UNREACHABLE on ROCKNIX (called only under `#ifdef BATOCERA`), so the effective total is 103. Three BUILTIN rows are "hook only" (VSYNC, LOG LEVEL, USE FILESYSTEM CACHE); a generic `hook:` field would make them DECL.

## Patterns that do not fit

### Confirmation dialogs
- 17 rows (all of section 2, plus CREATE A SUPPORT FILE, CLEAN GAMELISTS (x2), RESET GAMELISTS USAGE DATA, START LOCAL MEDIA UPDATE, START UPDATE FROM TORRENT FILE) use `GuiMsgBox(text, "YES", fn, "NO", nullptr)`.
- The schema needs a `confirm: "<text>"` field on actions. Confirm texts are long, multi-paragraph, upper-case translated strings.
- CREATE A SUPPORT FILE additionally shows a result box that depends on the return code, so it needs `on_success_message` and `on_failure_message` fields.
- "ARE YOU SURE?" appears 5 times with different actions. "ARE YOU SURE?" is not a unique id, so confirm text must be per row.

### Entries that restart or leave ES
- BACKUP says "THIS WILL RESTART EMULATIONSTATION" and RESTORE says "WILL REBOOT YOUR DEVICE". Both are done by the script behind `/usr/bin/run` (which presumably kills ES), not by C++. So the config only needs a "run command via `/usr/bin/run`" primitive.
- UPDATE "APPLY UPDATE" calls `Utils::Platform::quitES(RESTART)`. KODI deletes the menu and launches an external program in the foreground (`launchExternalWindow_before/after`, which also stops audio and hands over the input devices).
- `exitreboot` and `reboot` variables: a "requires reboot" flag per row, collected into a closing notification. The notification text is shared. The "exitreboot -> quitES(QUIT)" behaviour exists only in the MULTISCREENS finalize (dead on ROCKNIX) and in the DEV menu as a variable nobody reads.

### Entries whose options or visibility depend on another entry or on runtime state
- ZRAM: the ZSTD and SIZE rows exist only if ENABLE ZRAM was on when the menu opened. Toggling the switch applies immediately and rebuilds the whole menu (`delete s; openZramSettings()`). The schema needs either `visible_if: <sibling state>` re-evaluated live, or a "reload menu on change" flag.
- ZRAM: two rows, one command. The save function compares both against values read at open time and issues a single `rocknix-memory-manager` call with both. It needs a grouped save with a template command like `--zram-size {size} --zram-algo {algo}`.
- ZRAM: the enable toggle uses the size and algorithm from open time, not the current row values (the other rows do not exist when it is off).
- TORRENT: the switch rebuilds the whole Updates menu and puts the cursor on the toggled row (`setCursorHere`).
- TORRENT: the next row's visibility and type depend on runtime script exit codes (`--is-file-ready-to-update`) and the service state.
- DMD (unreachable): changing BRIGHTNESS restarts the server even when SERVER was not changed. The notification text depends on the stopped/started combination.
- PS3 CONTROLLER: command runs only if another key (`controllers.bluetooth.enabled`) is true.
- UPDATE START/APPLY: the label and behaviour depend on a runtime state variable (`GuiUpdate::state`).
- STOP LAUNCHING THIS GAME: visibility, description text, and the two keys it clears come from the same `global.bootgame.path` value. The row also closes the menu.
- Scaling lists: the list depends on the scope (`configName`), an environment variable cap, and a "keep the current value even if not in list" rule. The same menu is reused for global, per-system and per-game settings, so the config needs a menu parameter (`$scope`).

### Writes to multiple keys or multi-step save logic
- STOP LAUNCHING: clears two SystemConf keys.
- DMD SERVER: stop old service, start new service (two `batocera-services` invocation pairs).
- `enableService` itself is two commands (`enable|disable` then `start|stop`). A script `batocera-services set <name> on|off` would collapse it.
- FULLY RESET RETROARCH: `factoryreset retroarch-full && factoryreset overlays` inside one quoted `run` argument.

### Inverted or transformed storage
- ENABLE GAME FILTERING is stored inverted (`ForceDisableFilters`).
- LOG LEVEL maps "default" -> "" on store.
- FULL SCREEN MENUS, FORCE SMALL SCREEN THEMING use "" = AUTO.
- The OptionList value types are int (AntiAliasing, FpsLimit), float (slider) and string, so typed values are needed.

### isScriptingSupported usage
- Existence checks of `/usr/bin/<exe>` are used 15 times in my range. Several map to scripts that are Batocera-only names (`batocera-store`, `batocera-upgrade-torrent`, `batocera-upgrade --check-media-upgrade`, `batocera-support`, `batocera-format`, `batocera-services`). On ROCKNIX these may or may not exist. The schema can express this as `visible_if: exists(/usr/bin/xxx)`. Three IDs always return true (THEMESDOWNLOADER, DECORATIONS, GAMESETTINGS), so those checks are noise and could be dropped.
- Some predicates run a command and look at the exit code (`canLocalUpdate`, `torrentIsReadyForUpdate`), which would need `visible_if: exit_code(<cmd>) == 0`.

### Environment-based visibility (device capability flags)
- `DEVICE_RK817_FUEL_GAUGE`, `DEVICE_PANEL_CALIBRATION`, `DEVICE_SCANOUT_MAX_RENDER`, `DEVICE_SCANOUT_SHARPNESS` are read with `Utils::Platform::GetEnv`. These are the natural replacement for ifdefs: `visible_if: env(DEVICE_X) == "true"`.
- Remaining ifdefs that would become config or env flags:
  - `BATTERYPLUS` (build define, S922X only; needs a new env flag such as DEVICE_BATTERYPLUS, which does not exist yet)
  - X86 or X86_64 for HIDE EMULATIONSTATION (a device-macro block; could use an env flag such as DEVICE_X86 or `uname -m`)
  - `_ENABLE_KODI_` (a CMake option, would become "kodi exists" only)

### Copy-pasted blocks that could share one primitive
- 18+ `Settings:` boolean switches in the Developer menu follow the same 4-line pattern (6 use `addSwitch`, the rest hand-written). One `switch` primitive with `store: Settings|SystemConf` covers all of them.
- 4 identical font-scale and "AUTO/YES/NO" lists (L1110-1126), two of them sharing the same option list.
- 17 confirm-and-run-factoryreset actions in section 2 (the same 7-line block).
- The same "CLEAN GAMELISTS & REMOVE UNUSED MEDIA" action exists twice (L270 and L1030) with different behaviour (the Reset copy has no progress splash).
- Scaling's `addList` lambda is already a primitive for "list from static pairs with DEFAULT inherit and global fallback".
- DMD and MULTISCREENS (the latter dead) repeat the "list of devices, stored under a numbered key" pattern three times (video output, resolution, rotation for screens 2 and 3), all skipped.

### Dynamic content that the schema would struggle with
- SERVICES: the rows are generated from script output, one row per line, each with a label (service name, untranslatable) and an initial state. This needs a `dynamic_rows: { command, parse: "name;flag", widget: switch, on_change_command: "... {name} {state}" }` primitive.
- Labels or descriptions that are computed: controllers label (`getControllersSettingsLabel()`), START/APPLY UPDATE, the web API description including the hostname, boot game description. Templates with variables (`{hostname}`, `{state}`) or a script that prints the string would be needed.
- Notification messages with the private-use glyph `` prefix, which should be a shared `notify` type.
- An info row with live script output (torrent status).
- Rows with right-aligned `TextComponent` plus a click action (START UPDATE FROM TORRENT FILE): an "info + action" combination.
- Immediate vs on-close semantics (see conventions): the schema needs `apply: immediate|on_close`.
- `UIModeController` gating (full / kid / kiosk) used for main menu composition: needs `visible_if: ui_mode == full`.
- Icons on main-menu rows (`iconKodi`, `iconGames`, ...). Only main-menu entries carry an icon.
- Version footer and BACK button whose placement depends on `fullScreenMenus`.

### BUILTIN list the config must reference by name
`launch_kodi`, `retroachievements`, `controllers_settings`, `collection_systems_options`, `scraper_start`, `system_information`, `unlock_ui_mode`, `format_drive_settings`, `cleanup_gamelists` (two variants), `reset_gamelist_usage`, `reset_file_extensions`, `redetect_lang_region`, `hash_all_games`, `clear_caches`, `content_downloader`, `theme_installer`, `bezel_installer`, `start_update` (stateful label), `local_update`, `torrent_update`. Hooks: `renderer_set_swap_interval`, `log_init`, `filesystem_cache_reset`.

## Every distinct shell command / script path invoked in this range

Run through `Utils::Platform::runSystemCommand` (all from section 2):
- `/usr/bin/run "/usr/bin/backuptool backup"`
- `/usr/bin/run "/usr/bin/backuptool restore"`
- `/usr/bin/run "/usr/bin/factoryreset retroarch"`
- `/usr/bin/run "/usr/bin/factoryreset overlays"`
- `/usr/bin/run "/usr/bin/factoryreset retroarch-full && /usr/bin/factoryreset overlays"`
- `/usr/bin/run "/usr/bin/factoryreset mednafen"`
- `/usr/bin/run "/usr/bin/factoryreset standalone"`
- `/usr/bin/run "/usr/bin/factoryreset portmaster"`
- `/usr/bin/run "/usr/bin/factoryreset audio"`
- `/usr/bin/run "/usr/bin/factoryreset rk817-fuelgauge"`
- `/usr/bin/run "/usr/bin/rocknix-panel-calibration"`
- `/usr/bin/run "/usr/bin/factoryreset batteryplus"`
- `/usr/bin/run "/usr/bin/factoryreset ALL"`
- `/usr/bin/rocknix-memory-manager --zram-size <size> --zram-algo <zstd|lz4> --reload` (applyZramSettings, L545)

Via `ApiSystem::executeScriptLegacy` and other ApiSystem wrappers (command strings are in ApiSystem.cpp):
- `/usr/bin/rocknix-memory-manager --get-zram` (output: line 0 size, line 1 algo)
- `batocera-services list` (getServices, parse `name;*`)
- `batocera-services enable|disable <name>` and `batocera-services start|stop <name>` (enableService)
- `rocknix-config overscan enable|disable` (setOverscan)
- `batocera-support` (generateSupportFile)
- `rocknix-bluetooth enable 2>&1 >/dev/null` (enableBluetooth)
- `batocera-kodi <controller args>` (launchKodi, via `system()`)
- `batocera-upgrade --check-media-upgrade` (canLocalUpdate, exit code via popen)
- `batocera-upgrade-torrent --is-file-ready-to-update` (exit code via popen)
- `batocera-upgrade-torrent --status` (output text)
- `batocera-upgrade-torrent --upgrade` (torrentUpdateSystem, used by ThreadedUpdater, not in this range directly)

Existence checks (isScriptingSupported, `/usr/bin/<name>`): `kodi`, `wifictl`, `batocera-support`, `batocera-format`, `batocera-store`, `rocknix-es-thebezelproject`, `rocknix-update`, `batocera-upgrade-torrent`, `batocera-services`.

Helper declared in the range but not used by it: `/usr/bin/rocknix-keyboard list-layouts` and `list-variants <layout>` are called at L1698-1739, outside my range (via `getScriptOutput`).

Env vars read: `DEVICE_RK817_FUEL_GAUGE`, `DEVICE_PANEL_CALIBRATION`, `DEVICE_SCANOUT_MAX_RENDER`, `DEVICE_SCANOUT_SHARPNESS`, `OS_VERSION`, `OS_BUILD`.

SystemConf keys read or written in this range: `kodi.enabled`, `global.retroachievements`, `global.retroachievements.username`, `global.bootgame.path`, `global.bootgame.cmd`, `system.hostname`, `global.retroarch.menu_driver`, `controllers.ps3.enabled`, `controllers.bluetooth.enabled`, `updates.enabled`, `updates.force`, `updates.branch`, `[<cfg>.]rocknix.scaling.{render,filter,edge,sharpness}`, `dmd.format`, `dmd.zedmd.brightness` (unreachable).

Settings keys: `RetroachievementsMenuitem`, `UIMode`, `MaxVRAM`, `DrawFramerate`, `VSync`, `AntiAliasing`, `FpsLimit`, `Overscan`, `PublicWebAccess`, `LogLevel`, `<system>.HiddenExt`, `MenuFontScale`, `FontScale`, `FullScreenMenu`, `ForceSmallScreen`, `RemoveMultiDiskContent`, `ForceDisableFilters`, `SaveGamelistsOnExit`, `ParseGamelistOnly`, `LocalArt`, `MoveCarousel`, `QuickSystemSelect`, `QuickJumpLetter`, `UseOSK`, `HideWindow` (x86 only), `FirstJoystickOnly`, `RightStickVolume`, `GunMoveTolerence`, `PreloadUI`, `PreloadMedias`, `ThreadedLoading`, `AsyncImages`, `OptimizeVRAM`, `OptimizeVideo`, `UseFileCache`.
