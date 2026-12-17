# GuiMenu.cpp inventory, part 4 (lines 5209-7226), ROCKNIX build

Source: `es-app/src/guis/GuiMenu.cpp` (read-only analysis).

## Conventions used in the tables

- `Settings:X` = ES `Settings::getInstance()` key (es_settings.cfg). `SystemConf:X` = `SystemConf::getInstance()` key (system conf file).
  For `addSwitch/addOptionList(..., storeInSettings)` the 3rd/4th arg decides: `true` -> `Settings`, `false` -> `SystemConf`.
- `<cfg>` = `configName` in popSpecificConfigurationGui: the system name (e.g. `snes`) for a system menu, or `FileData::getConfigurationName()` for a per-game menu. Keys are `<cfg>.<key>`.
- "save" = runs from the GuiSettings save-func list when the menu is closed (`addSaveFunc`); `addSwitch/addOptionList` only call their `onChanged` lambda if the value actually changed. "live" = runs immediately on toggle/select (`setOnChangedCallback`, `setSelectedChangedCallback`, slider `setOnValueChanged`).
- `reloadAll` / `reloadCollections` / `reloadGuiMenu` = `s->setVariable(...)` flags consumed by `s->onFinalize` in openUISettings (lines 5403-5421): `CollectionSystemManager::updateSystemsList()`, `ViewController::reloadAll(window)` + `closeSplashScreen()`, and delete+recreate `GuiMenu`.
- Class: DECL / DECL+SCRIPT / BUILTIN as in the task. Where a DECL row also needs a *named ES-internal hook* (a parameterless C++ callback such as `reloadAll`, `AudioManager::playRandomMusic`) the class is written `DECL (hook)`. The hook list is under "Patterns that do not fit". Rows that merely open another menu (`submenu`) are `DECL` and the target menu is catalogued in another part.
- Line numbers are the line of the `_("...")` label / `addX` call. Lines in `[]` are the callback body where it matters.
- Menu-level metadata that is not a row: each `GuiSettings` has a title (`_("USER INTERFACE SETTINGS")`, `_("SOUND SETTINGS")`, `_("NETWORK SETTINGS")`, `_("QUIT")` / `_("QUICK ACCESS")`, `_("FORMAT DEVICE")`, per-system/game title = system full name or game name with sub-title system full name).

Caller context (outside my range, glance only): `openUISettings/openSoundSettings/openNetworkSettings` are entries of the main menu at lines 175-192 (network gated at ~180); `openQuitMenu` at 224/226; `FORMAT A DISK` at 1028 (calls openFormatDriveSettings); `popSystemConfigurationGui` from GuiGamelistOptions.cpp:270 and GuiMenu.cpp:4375; `popGameConfigurationGui` from GuiGameOptions.cpp; `openQuitMenu_static(window, true)` (quick access) from SystemView.cpp:507 and HttpServerThread.cpp:237 (non-quick).

## Skipped (not compiled for ROCKNIX)

Approximate skipped-line count in range: **~195 lines**.

| lines | what | count |
|---|---|---|
| 5397-5402 | `#if !defined(ROCKNIX)` gun/wheel/trackball/spinner icon switches | 6 |
| 6408-6412, 6419-6422, 6433-6435 | `#if !defined(ROCKNIX)` shader list via `getShaderList` | 12 |
| 6439-6445, 6457-6460, 6471-6473 | `#if !defined(ROCKNIX)` videofilter list via `getVideoFilterList` | 14 |
| 6491-6549 | `#if defined(BATOCERA)` DECORATIONS submenu (stretch bezels, controller overlays, overlay corner, custom png path) | 59 |
| 7154-7226 | `#ifdef BATOCERA` `openUnmountDriveSettings` (SAFELY EJECT A DISK) | 73 |
| 6032-6038, 6199-6208 | `#ifdef WIN32` quit shortcuts, `QUIT EMULATIONSTATION` | 17 |
| 5766-5773, 5793-5794, 5824-5825, 6873-6875 | `#else` of `#if !WIN32` (windows enableWifi overload), `#if WIN32` decoration path | ~13 |

Not skipped but note: `#if !WIN32` blocks (HOSTNAME, WI-FI COUNTRY, audio.volume save, boot-game switch) ARE compiled.
Lines 5545-5611 (`getCountryCodes()`) are data only (249 ISO 3166 code/name pairs, compiled; feeds WI-FI COUNTRY). Lines 7060-7152 (saveSubsetSettings/loadSubsetSettings/editKeyboardMappings/hitTest/onMouseClick) have no menu rows.
Also not rows: `createDecorationItemTemplate` (5990-6020, a row *template* for the decoration picker), `createRatioOptionList`, `createVideoResolutionModeOptionList`, `getDecorationsSets`.

## Table

### Main > User Interface Settings (openUISettings, 5209-5421)

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility condition | class |
|---|---|---|---|---|---|---|---|---|
| 5221 | Main > User Interface Settings | APPEARANCE | group-header | none | n/a | n/a | always | DECL |
| 5243 | Main > User Interface Settings | THEME SET | list | Settings:ThemeSet | computed: `ThemeData::getThemeSets()` keys, case-insensitively sorted; selected = current set or first | save, only if changed: `saveSubsetSettings()` (writes `<userES>/themesettings/<oldTheme>.cfg`), set ThemeSet, clear ThemeRegionName/ThemeColorSet/ThemeIconSet/ThemeMenu/ThemeSystemView/ThemeGamelistView/GamelistViewStyle/DefaultGridSize and every `subset.*` string setting, reset every SystemData view mode to "automatic", `loadSubsetSettings(newTheme)`, set reloadCollections+reloadAll+reloadGuiMenu, `Scripting::fireEvent("theme-changed", new, old)` | current system != null AND theme sets non-empty | BUILTIN |
| 5283 | Main > User Interface Settings | THEME CONFIGURATION | submenu | n/a (target menu stores subset.* settings) | n/a | `openThemeConfiguration(window, s, theme_set)` (defined elsewhere) | `system->getTheme()->hasSubsets() \|\| hasView("grid")` (runtime theme query) | BUILTIN |
| 5313 | Main > User Interface Settings | GAMELIST VIEW STYLE | list | Settings:GamelistViewStyle | computed: "automatic" + `system->getTheme()->getViewsOfTheme()` (id/label pairs from theme) | save: setString; if changed set reloadAll+reloadGuiMenu | current system != null AND theme set list non-empty AND NOT (hasSubsets or grid view) (the else-branch of THEME CONFIGURATION) | BUILTIN |
| 5325 | Main > User Interface Settings | CONTROL OPTIONS | group-header | none | n/a | n/a | always (inside `#if defined(ROCKNIX)`) | DECL |
| 5328 | Main > User Interface Settings | SWITCH CONFIRM & CANCEL BUTTONS IN EMULATIONSTATION (desc: "Switches the South and East buttons' functionality") | switch | Settings:InvertButtons | n/a | save, if changed: `InputConfig::AssignActionButtons()` + reloadAll | always | DECL (hook) |
| 5340 | Main > User Interface Settings | ACCESS GAME OPTIONS WITH NORTH BUTTON (desc: "Switches to short-press North for Savestates & long-press South button for Game Options") | switch | Settings:GameOptionsAtNorth | n/a | save, if changed: reloadAll | always | DECL |
| 5350 | Main > User Interface Settings | DISABLE TOUCHSCREEN IN EMULATIONSTATION | switch | Settings:DisableTouchscreen | n/a | save, if changed: reloadAll | env `DEVICE_HAS_TOUCHSCREEN == "true"` | DECL |
| 5359 | Main > User Interface Settings | DISPLAY OPTIONS | group-header | none | n/a | n/a | always | DECL |
| 5360 | Main > User Interface Settings | SCREENSAVER SETTINGS | submenu | n/a | n/a | `openScreensaverOptions()` (line 427, other part) | always | DECL |
| 5361 | Main > User Interface Settings | LIST TRANSITION | list | Settings:TransitionStyle | static list: auto, fade, slide, "fade & slide", instant | store only | always | DECL |
| 5362 | Main > User Interface Settings | GAME LAUNCH TRANSITION | list | Settings:GameTransitionStyle | static list: auto, fade, "fast fade", slide, "fast slide", instant | store only | always | DECL |
| 5364 | Main > User Interface Settings | GAME MEDIAS DURING FAST SCROLLING | switch | SystemConf:ScrollLoadMedias (storeInSettings=false; likely a quirk, every neighbour uses Settings) | n/a | store only | always | DECL |
| 5366 | Main > User Interface Settings | SHOW CLOCK | switch | Settings:DrawClock | n/a | store only | always | DECL |
| 5367 | Main > User Interface Settings | ON-SCREEN HELP | switch | Settings:ShowHelpPrompts | n/a | if changed: reloadAll | always | DECL |
| 5370 | Main > User Interface Settings | SHOW BATTERY STATUS | list | Settings:ShowBattery | static list: NO="" , ICON="icon", "ICON AND TEXT"="text" | store only | runtime: `Utils::Platform::queryBatteryInformation().hasBattery` | DECL |
| 5372 | Main > User Interface Settings | GAMELIST OPTIONS | group-header | none | n/a | n/a | always | DECL |
| 5374 | Main > User Interface Settings | SHOW VIDEO PREVIEWS | switch | Settings:ShowVideoPreviews | n/a | if changed: reloadAll | always (ROCKNIX ifdef) | DECL |
| 5376 | Main > User Interface Settings | SHOW FAVORITES ON TOP | switch | Settings:FavoritesFirst | n/a | if changed: reloadAll | always | DECL |
| 5377 | Main > User Interface Settings | SHOW HIDDEN FILES | switch | Settings:ShowHiddenFiles | n/a | if changed: reloadAll | always | DECL |
| 5378 | Main > User Interface Settings | SHOW FOLDERS | list | Settings:FolderViewMode | static list: always, never, "having multiple games" | if changed: reloadAll | always | DECL |
| 5379 | Main > User Interface Settings | SHOW FOLDERS FIRST | switch | Settings:ShowFoldersFirst | n/a | if changed: reloadAll | always | DECL |
| 5380 | Main > User Interface Settings | SHOW '..' PARENT FOLDER | switch | Settings:ShowParentFolder | n/a | if changed: reloadAll | always | DECL |
| 5381 | Main > User Interface Settings | SHOW FILENAMES INSTEAD | switch | Settings:ShowFilenames | n/a | if changed: `SystemData::resetSettings()`, `FileData::resetSettings()`, reloadCollections + reloadAll | always | DECL (hook) |
| 5389 | Main > User Interface Settings | IGNORE LEADING ARTICLES WHEN SORTING (desc: "Ignore 'The' and 'A' if at the start.") | switch | Settings:IgnoreLeadingArticles | n/a | if changed: reloadAll | always | DECL |
| 5391 | Main > User Interface Settings | ICONS | group-header | none | n/a | n/a | always | DECL |
| 5392 | Main > User Interface Settings | SHOW TAGS ICONS | list | Settings:ShowTags | static list: "BEFORE NAME"=auto, "AFTER NAME"=1, NO=2 | if changed: reloadAll | always | DECL |
| 5393 | Main > User Interface Settings | SHOW REGION FLAG | list | Settings:ShowFlags | static list: NO=auto, "BEFORE NAME"=1, "AFTER NAME"=2 | if changed: reloadAll | always | DECL |
| 5394 | Main > User Interface Settings | SHOW SAVESTATE ICON | switch | Settings:ShowSaveStates | n/a | if changed: reloadAll | always | DECL |
| 5395 | Main > User Interface Settings | SHOW MANUAL ICON | switch | Settings:ShowManualIcon | n/a | if changed: reloadAll | always | DECL |
| 5396 | Main > User Interface Settings | SHOW RETROACHIEVEMENTS ICON | switch | Settings:ShowCheevosIcon | n/a | if changed: reloadAll | always | DECL |

### Main > Sound Settings (openSoundSettings, 5424-5546)

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility condition | class |
|---|---|---|---|---|---|---|---|---|
| 5430 | Main > Sound Settings | VOLUME | group-header | none | n/a | n/a | runtime: `VolumeControl::getInstance()->isAvailable()` (also gates 5436, 5450, 5452) | DECL |
| 5436 | Main > Sound Settings | SYSTEM VOLUME | slider 0-100 step 1, suffix "%" | ES `VolumeControl` (live mixer) + `SystemConf:audio.volume` | computed: initial = `VolumeControl::getVolume()` | live on drag: `VolumeControl::setVolume(round(v))`; save: setVolume again + `SystemConf::set("audio.volume", str(round(v)))` | same as 5430 | BUILTIN |
| 5450 | Main > Sound Settings | MUSIC VOLUME | slider 0-100 step 1, "%" | Settings:MusicVolume (int) | n/a | live on drag: `Settings::setInt("MusicVolume")` (no save func) | same as 5430 | DECL |
| 5452 | Main > Sound Settings | SHOW OVERLAY WHEN VOLUME CHANGES | switch | Settings:VolumePopup | n/a | store only | same as 5430 | DECL |
| 5455 | Main > Sound Settings | MUSIC | group-header | none | n/a | n/a | always | DECL |
| 5457 | Main > Sound Settings | FRONTEND MUSIC | switch | Settings:audio.bgmusic | n/a | if changed: true -> `AudioManager::playRandomMusic()`, false -> `AudioManager::stopMusic()` | always | DECL (hook) |
| 5465 | Main > Sound Settings | DISPLAY SONG TITLES | switch | Settings:audio.display_titles | n/a | store only | always | DECL |
| 5470 | Main > Sound Settings | SONG TITLE DISPLAY DURATION | slider 2-120 step 2, "s" | Settings:audio.display_titles_time (int) | n/a | save: `setInt` | always | DECL |
| 5475 | Main > Sound Settings | ONLY PLAY SYSTEM-SPECIFIC MUSIC FOLDER | switch | Settings:audio.persystem | n/a | if changed: `AudioManager::changePlaylist(currentSystem theme, true)` | always | DECL (hook) |
| 5476 | Main > Sound Settings | PLAY SYSTEM-SPECIFIC MUSIC | switch | Settings:audio.thememusics | n/a | if changed: `AudioManager::changePlaylist(currentSystem theme, true)` | always | DECL (hook) |
| 5477 | Main > Sound Settings | LOWER MUSIC WHEN PLAYING VIDEO | switch | Settings:VideoLowersMusic | n/a | store only | always | DECL |
| 5495 | Main > Sound Settings | PLAY ONLY SONGS FROM YOUR FAVORITES PLAYLIST | switch | Settings:audio.useFavoriteMusic | computed: initial state = setting AND favorites file non-empty (`FavoriteMusicManager::getFavoriteMusicFilePath()` / `loadFavoriteSongs`); if setting is on but no favorites, menu-build forces it false and calls `Settings::saveFile()` | save: set value (forced false if no favorites), `Settings::saveFile()`, `AudioManager::playRandomMusic(useFavorite)` | always | BUILTIN |
| 5508 | Main > Sound Settings | SELECTION OF FAVORITE SONGS | submenu | n/a | n/a | `GuiFavoriteMusicSelector::openSelectFavoriteSongs(window, false, true)` | always | BUILTIN |
| 5512 | Main > Sound Settings | SOUNDS | group-header | none | n/a | n/a | always | DECL |
| 5514 | Main > Sound Settings | ENABLE NAVIGATION SOUNDS | switch | Settings:EnableSounds | n/a | if changed and now on and `PowerSaver::getMode()==INSTANT`: `Settings::setPowerSaverMode("default")` + `PowerSaver::init()` | always | DECL (hook) |
| 5526 | Main > Sound Settings | ENABLE AUDIBLE BATTERY WARNING | switch | SystemConf:system.battery.warning (written as "1"/"0"; read as `== "1"`) | n/a | save: `SystemConf::set(key, "1"/"0")` | always | DECL |
| 5538 | Main > Sound Settings | BATTERY WARNING THRESHOLD | slider 0-50 step 1, "%" | SystemConf:system.battery.warning_threshold | n/a (menu build writes default "25" to SystemConf if the key is empty) | save: `SystemConf::set(key, str(round(v)))` | always | DECL |
| 5543 | Main > Sound Settings | ENABLE VIDEO PREVIEW AUDIO | switch | Settings:VideoAudio | n/a | store only | always | DECL |

### Main > Network Settings (openNetworkSettings, 5605-5985)

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility condition | class |
|---|---|---|---|---|---|---|---|---|
| 5617 | Main > Network Settings | INFORMATION | group-header | none | n/a | n/a | always | DECL |
| 5621-5645 | Main > Network Settings | IP ADDRESS | info (3 variants) | none | computed: `ApiSystem::getIpAddresses()` = `Utils::Platform::queryIPAddresses()` (getifaddrs, non-loopback IPv4; not a script) | 0 IPs: text "NOT CONNECTED"; 1 IP: text; >1: row shows `ips[0] + " (+)"`, accepting it opens a `GuiMsgBox` "AVAILABLE IP ADDRESSES:\n\n" + newline-joined list. Evaluated once at menu build | always | DECL+SCRIPT (script e.g. `hostname -I`/`ip -4 -o addr`; multi-IP popup only if `info` supports a detail popup, else show first/all in one text) |
| 5649 | Main > Network Settings | INTERNET STATUS | info | none | script output (exit code): `ApiSystem::ping()` runs `ping -c 1 -W 2 -t 255 8.8.8.8`, then `1.1.1.1`, then `9.9.9.9` | text CONNECTED / NOT CONNECTED, evaluated once at menu build (blocks UI up to ~6s) | always | DECL+SCRIPT |
| 5654 | Main > Network Settings | SHOW NETWORK INDICATOR | switch | Settings:ShowNetworkIndicator | n/a | save: setBool | always | DECL |
| 5657 | Main > Network Settings | SETTINGS | group-header | none | n/a | n/a | always | DECL |
| 5661 | Main > Network Settings | HOSTNAME | text-input | SystemConf:system.hostname | n/a | live on OSK/popup accept: `SystemConf::set` only; nothing applies it here (external service reads conf) | always (`#if !WIN32`) | DECL |
| 5667 | Main > Network Settings | ENABLE WI-FI | switch (opens focused if `selectWifiEnable`) | SystemConf:wifi.enabled | n/a | LIVE (setOnChangedCallback, ~5806-5830): if differs from build-time state: `setBool(wifi.enabled)`; on -> `ApiSystem::enableWifi(ssid,key,country)` = `wifictl enable` then `wifictl connect '<ssid>' '<key>' '<country>'` (shell-quoted); off -> `wifictl disable`; then `delete s; openNetworkSettings(true)` (rebuilds the whole menu, which shows/hides the dependent rows). SAVE (~5743-5777): setBool again; if on and (country changed or wifi was off at build): `enableWifi(...)` and `GuiMsgBox` "WI-FI ENABLED" or "WI-FI CONFIGURATION ERROR"; else if turned off: `wifictl disable` | always | DECL+SCRIPT (needs a single `wifictl apply`-style wrapper reading wifi.* from conf; plus `visible_if: conf wifi.enabled` and a "rebuild menu after change" feature) |
| 5674 | Main > Network Settings | ENABLE WIFI GPIO | switch | SystemConf:internal.wifi ("1"/"0") | n/a | LIVE: off -> `/usr/bin/internalwifi disable`, on -> `/usr/bin/internalwifi enable`, then `SystemConf::set("internal.wifi", ...)` | `#ifdef RK3399` (RG552 only) | DECL |
| 5701 | Main > Network Settings | WI-FI NETWORKS | submenu | n/a (GuiWifi writes wifi.ssid / wifi.key itself) | n/a | `new GuiWifi(window, "WI-FI NETWORKS")` (network scanning, connect, saved networks via `wifictl list_saved/forget_saved/connect_saved`) | `wifi.enabled == 1` at menu build AND `wifi.adhoc.enabled` != 1 | BUILTIN |
| 5715 | Main > Network Settings | WI-FI COUNTRY | list | SystemConf:wifi.country | static list: "N/A"="" + 249 ISO-3166 alpha-2 codes (`getCountryCodes()`, 5545-5603; label = country name, value = code). Falls back to first item if saved code unknown | save: store only. Applied indirectly: ENABLE WI-FI save func re-runs `wifictl connect ...` when country differs from the build-time value | same as 5701 (wifi.enabled && !adhoc), `#if !WIN32` | DECL+SCRIPT (value is only effective if wifi apply script is re-run; country list should live in a data file) |
| 5721 | Main > Network Settings | LOCAL PLAY MODE | switch (opens focused if `selectAdhocEnable`) | SystemConf:wifi.adhoc.enabled (+ side-writes below) | n/a | LIVE (~5833-5862): set wifi.adhoc.id (from LOCAL PLAY ID widget), `global.netplay.host=192.168.80.1`, `global.netplay.port=55435`, `global.netplay.relay=none`, `setBool(wifi.adhoc.enabled)`, `SystemConf::saveSystemConf()` (forced flush); if wifi enabled: `wifictl disable` then `wifictl enable` + `wifictl connect ssid key country`; then `delete s; openNetworkSettings(false, true)` (menu rebuild) | `wifi.enabled == 1` at build AND `ApiSystem::isWifiAPModeSupported()` = `wifictl has_ap_mode` exit 0 | DECL+SCRIPT (multi-key write + `wifictl restart` wrapper + menu rebuild) |
| 5737 | Main > Network Settings | LOCAL PLAY ID | list | SystemConf:wifi.adhoc.id | static list: "1 (HOST)"=1, "2 (CLIENT 1)"=2, "3 (CLIENT 2)"=3, "4 (CLIENT 3)"=4 (default 1) | save: store only (also re-read and written by LOCAL PLAY MODE live callback) | `wifi.adhoc.enabled == 1` at menu build (note: not tied to wifi.enabled) | DECL |
| 5834 | Main > Network Settings | NETWORK SERVICES | group-header | none | n/a | n/a | always | DECL |
| 5839 | Main > Network Settings | ENABLE SSH | switch | SystemConf:ssh.enabled ("1"/"0") | n/a | LIVE. off: `systemctl stop sshd`; `systemctl disable sshd`; `rm /storage/.cache/services/sshd.conf`. on: `mkdir -p /storage/.cache/services/`; `touch /storage/.cache/services/sshd.conf`; `systemctl enable sshd`; `systemctl start sshd`. Then `SystemConf::set` | always | DECL+SCRIPT (4 commands each way: wrap as one service-toggle script, e.g. `rocknix-service ssh on/off`) |
| 5858 | Main > Network Settings | ENABLE SAMBA | switch | SystemConf:samba.enabled | n/a | LIVE. off: `systemctl stop nmbd`; `systemctl stop smbd`; `rm /storage/.cache/services/smb.conf`. on: `mkdir -p /storage/.cache/services/`; `touch /storage/.cache/services/smb.conf`; `systemctl start nmbd`; `systemctl start smbd`. (no enable/disable, unlike SSH). Then set conf | always | DECL+SCRIPT |
| 5877 | Main > Network Settings | ENABLE SIMPLE HTTP SERVER | switch | SystemConf:simplehttp.enabled | n/a | LIVE. off: `systemctl disable --now simple-http-server`; on: `systemctl enable --now simple-http-server`. Then set conf | always | DECL |
| 5898 | Main > Network Settings | USB GADGET FUNCTION | list | none (current state read from device) | script output: `/usr/bin/usbgadget --options` (space separated; label=value); selected = output of `/usr/bin/usbgadget` (empty -> "disabled"); both run at menu build | save, only if changed: `/usr/bin/usbgadget <selected>`; if selected == "network": run `/usr/bin/usbgadget address` and show `GuiMsgBox` "USB Networking enabled, the device IP is <addr>" | always | DECL+SCRIPT (or DECL if on-change can show the command's stdout in a message box) |
| 5911 | Main > Network Settings | CLOUD SERVICES | group-header | none | n/a | n/a | always | DECL |
| 5916 | Main > Network Settings | ENABLE SYNCTHING | switch | SystemConf:syncthing.enabled | n/a | LIVE: off `systemctl stop syncthing`, on `systemctl start syncthing`; set conf | always | DECL |
| 5930 | Main > Network Settings | MOUNT CLOUD DRIVE | switch | SystemConf:clouddrive.mounted | n/a | LIVE: off `rclonectl unmount`, on `rclonectl mount` (no absolute path); set conf | always | DECL |
| 5941 | Main > Network Settings | VPN SERVICES | group-header | none | n/a | n/a | always | DECL |
| 5948 | Main > Network Settings | WIREGUARD VPN | switch | SystemConf:wireguard.up | n/a | LIVE. off: `wg-quick down /storage/.config/wireguard/wg0.conf`; `systemctl stop connman-vpn`. on: `systemctl start connman-vpn`; `wg-quick up /storage/.config/wireguard/wg0.conf`. Stores toggle state regardless of command success | file exists `/storage/.config/wireguard/wg0.conf` (checked at build) | DECL+SCRIPT |
| 5964 | Main > Network Settings | TAILSCALE VPN | switch | SystemConf:tailscale.up | n/a | LIVE. on: `systemctl start tailscaled`; `tailscale up --timeout=7s`; then `IsTailscaleUp(window)` runs `tailscale status`, parses lines: "Log in at: <url>" and "Logged out."; if logged out and url found -> `GuiMsgBox` "TAILSCALE REAUTHENTICATE:\n<url>"; stored value = `!loggedOut` (so stored value can differ from the visible switch). off: `tailscale down`; `systemctl stop tailscaled`; stores "0" | always (no binary check) | DECL+SCRIPT (wrapper script that returns exit code / prints auth URL; needs "store result of command, show its output") |
| 5982 | Main > Network Settings | ZeroTier One | switch | SystemConf:zerotier.up | n/a | LIVE. on: `systemctl start zerotier-one`; then `IsZeroTierUp()` runs `zerotier-cli -D/storage/.config/zerotier/ info`, running = (some output line lacks "Error connecting to the ZeroTier"); stored = running. off: `systemctl stop zerotier-one`; stores "0" | always (no binary check) | DECL+SCRIPT |

### Quit / Quick Access (openQuitMenu_static, 6030-6213)

Title "QUIT" when opened from the main menu (non-quick); "QUICK ACCESS" when `quickAccessMenu` is true (SystemView). Close button "select". In quick mode the menu is centred on screen (animated if `animate`).

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility condition | class |
|---|---|---|---|---|---|---|---|---|
| 6046 | Quick Access | QUICK ACCESS | group-header | none | n/a | n/a | `quickAccessMenu` | DECL |
| 6054 | Quick Access | SKIP TO THE NEXT SONG (desc: "NOW PLAYING: <song name>") | action (icon iconSound) | none | computed: `AudioManager::getSongName()` for the description | `playRandomMusic(false)`; `delete s`; reopen `openQuitMenu_static(w, true, false)` | quick AND `AudioManager::isSongPlaying()` AND song name non-empty | BUILTIN |
| 6087 | Quick Access | REMOVE CURRENT SONG FROM THE FAVORITES PLAYLIST | action (iconSound) | favorites file (via `FavoriteMusicManager`) | computed: current song path in `loadSongs(favorites file)` | `FavoriteMusicManager::removeSongFromFavorites(path, name, window)`; if true: `playRandomMusic(true)`, close and reopen quit menu | quick AND song playing AND name non-empty AND song is in favorites | BUILTIN |
| 6103 | Quick Access | SAVE CURRENT SONG TO THE FAVORITES PLAYLIST | action (iconSound) | favorites file | computed: as above | `saveSongToFavorites(...)`; if true: `Settings::saveFile()`, `playRandomMusic(true)`, close and reopen quit menu | quick AND song playing AND name non-empty AND song NOT in favorites | BUILTIN |
| 6121 | Quick Access | LAUNCH SCREENSAVER | action (iconScraper) | none | n/a | `window->postToUiThread(startScreenSaver + renderScreenSaver)`; `delete s` | quick | BUILTIN |
| 6135 | Quick Access | VIEW USER MANUAL | action (iconManual) | none | n/a | `GuiImageViewer::showPdf(window, Paths::getUserManualPath())`; `delete s` | quick AND `isScriptingSupported(PDFEXTRACTION)` (files `/usr/bin/pdftoppm` and `/usr/bin/pdfinfo` exist) AND user manual file exists | BUILTIN |
| 6146 | Quick Access | DISABLE PLANE MODE | action (iconPlanemode) | none (state from script) | script output: `ApiSystem::isPlaneMode()` = `batocera-planemode status` first line == "on" | `ApiSystem::setPlaneMode(false)` = `batocera-planemode disable`; `delete s` | quick AND `isScriptingSupported(WRITEPLANEMODE)` (`/usr/bin/batocera-planemode` exists) AND plane mode on | DECL+SCRIPT |
| 6154 | Quick Access | ENABLE PLANE MODE | action (iconPlanemode) | none | as above | `setPlaneMode(true)` = `batocera-planemode enable`; `delete s` | quick AND WRITEPLANEMODE supported AND plane mode off | DECL+SCRIPT |
| 6164 | Quick Access | QUIT | group-header | none | n/a | n/a | `quickAccessMenu` (in non-quick mode no header) | DECL |
| 6166 | Quit | RESTART EMULATIONSTATION (icon iconRestart) | action + confirm | none | n/a | confirm "REALLY RESTART EMULATIONSTATION?" YES/NO -> `Utils::Platform::quitES(QuitMode::QUIT)` (SDL_QUIT; the wrapper script restarts ES) | always | BUILTIN |
| 6172 | Quit | RESTART SYSTEM (iconRestart) | action + confirm | none | n/a | confirm "REALLY RESTART?" -> `quitES(REBOOT)`: fires scripting events "quit"/"reboot", SDL_QUIT, then `processQuitMode` touches `/tmp/reboot.please` and `runRestartCommand()` | always | BUILTIN |
| 6180 | Quit | SUSPEND SYSTEM (iconFastShutdown) | action + confirm | none | n/a | confirm "REALLY SUSPEND ?" -> `s->close(); ApiSystem::suspend()` = `/usr/sbin/pm-suspend` | `isScriptingSupported(SUSPEND)`: `/usr/sbin/pm-suspend` and `/usr/bin/pm-is-supported` exist AND `/usr/bin/pm-is-supported --suspend` exits 0 | DECL+SCRIPT |
| 6187 | Quit | SHUTDOWN SYSTEM (iconShutdown) | action + confirm | none | n/a | confirm "REALLY SHUTDOWN?" -> `quitES(SHUTDOWN)` (events "quit"/"shutdown", touch `/tmp/shutdown.please`, `runShutdownCommand()`) | always | BUILTIN |
| 6193 | Quit | FAST SHUTDOWN SYSTEM (desc: "Shutdown without saving metadata.") (iconFastShutdown) | action + confirm | none | n/a | confirm "REALLY SHUTDOWN WITHOUT SAVING METADATA?" -> `quitES(FAST_SHUTDOWN)` (same as shutdown, but `isFastShutdown()` skips metadata save) | always | BUILTIN |

### System / game options (popSystemConfigurationGui / popGameConfigurationGui / popSpecificConfigurationGui, 6249-6808)

Menu path: "Gamelist options > ADVANCED SYSTEM OPTIONS" (system) or "Game options > ... " (per-game, sub-title = system full name). All rows are *per-system or per-game*; `<cfg>` prefixes keys. `feat(X)` = `systemData->isFeatureSupported(currentEmulator, currentCore, EmulatorFeatures::X)` (data from es_systems.cfg / es_features.cfg, runtime query). `AUTO/ON/OFF` = static triple `auto`/`1`/`0` unless noted; the widget is `OptionListComponent` whose selection is written on save with `SystemConf::set`.

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility condition | class |
|---|---|---|---|---|---|---|---|---|
| 6343 | System/Game options | Emulator | list | SystemConf:`<cfg>.emulator` and `<cfg>.core` (for a game: `FileData::setEmulator/setCore`) | computed: `systemData->getEmulators()`; "AUTO" + per-emulator/core entries with value "emulator/core" (label "emu: core name", or "emu" if names equal; "emu" alone if no cores) | LIVE (selected-changed callback): split value on "/", write emulator+core keys (two keys), then `popSpecificConfigurationGui(...)` again and `delete systemConfiguration` (whole menu rebuilt because later rows depend on emulator/core) | `systemData->hasEmulatorSelection()` | BUILTIN |
| 6347 | System/Game options | SYSTEM OPTIONS | submenu | n/a | n/a | `openSystemOptionsConfiguration(window, configName)` (other part) | always | DECL |
| 6349 | System/Game options | SCALING AND SHARPENING | submenu | n/a | n/a | `openResolutionScalingSettings(window, configName)` | env `DEVICE_SCANOUT_SCALING == "true"` | DECL |
| 6357 | System/Game options | lowerdeck (lower-case label) | list | SystemConf:`<cfg>.lowerdeck` | static list: AUTO=auto, ON=1, OFF=0 | save: store only | env `DEVICE_HAS_DUAL_SCREEN` contains "true" | DECL |
| 6365 | System/Game options | GAME ASPECT RATIO (desc: "Force the game to render in this aspect ratio.") | list | SystemConf:`<cfg>.ratio` | computed: `LibretroRatio::getInstance()->getRatio()` (a static C++ name->value map, LibretroRatio.cpp:13; default "auto"); equivalent to a static list | save: store only | feat(ratio) | DECL |
| 6373 | System/Game options | VIDEO MODE (desc: "Sets the display's resolution. Does not affect the rendering resolution.") | list | SystemConf:`<cfg>.videomode` | script output: "AUTO"=auto + `ApiSystem::getVideoModes("")` = `batocera-resolution listModes`, lines `id:label` (label = everything after first ':') | save: store only | feat(videomode) | DECL+SCRIPT (script must emit `value<sep>label`, and exist in the rootfs; note ROCKNIX's `isScriptingSupported(RESOLUTION)` looks for `rocknix-resolution` but this call uses `batocera-resolution`) |
| 6382 | System/Game options | SMOOTH GAMES (BILINEAR FILTERING) | list | SystemConf:`<cfg>.smooth` | static AUTO/ON/OFF | save: store only | feat(smooth) | DECL |
| 6391 | System/Game options | REWIND | list | SystemConf:`<cfg>.rewind` | static AUTO/ON/OFF | save: store only | feat(rewind) | DECL |
| 6400 | System/Game options | AUTO SAVE/LOAD ON GAME LAUNCH (desc: "Load latest save state on game launch and save state when exiting game.") | list | SystemConf:`<cfg>.autosave` | static AUTO/ON/OFF | save: store only | feat(autosave) AND custom features do NOT define "autosave" | DECL |
| 6431 | System/Game options | SHADER SET | list | SystemConf:`<cfg>.shaderset` | script output: AUTO=auto, NONE=none, + `/usr/bin/getshaders` (comma separated; label = uppercase of name via `_()`); default first item | save: store only | `isScriptingSupported(SHADERS)` (SHADERS is not in the switch, so always true) AND feat(shaders) | DECL+SCRIPT |
| 6469 | System/Game options | VIDEO FILTER | list | SystemConf:`<cfg>.videofilter` | script output: AUTO=auto, NONE=none, + `/usr/bin/getfilters` (comma separated, uppercase labels) | save: store only | ROCKNIX branch: `isScriptingSupported(SHADERS)` AND feat(shaders) (note: gated on the *shaders* feature, not videofilters) | DECL+SCRIPT |
| 6481 | System/Game options | INTEGER SCALING (PIXEL PERFECT) | list | SystemConf:`<cfg>.integerscale` | static AUTO/ON/OFF | save: store only | feat(pixel_perfect) | DECL |
| 6551 | System/Game options | DECORATION SET | list (custom row template with thumbnail image per item) | SystemConf:`<cfg>.bezel` (AUTO -> stored as "", NONE -> "none", else dir name; mapping compares against the *translated* label strings) | computed: AUTO, NONE + sub-directories of `Paths::getUserDecorationsPath()` and `Paths::getDecorationsPath()` (`getDecorationsSets`, de-duplicated, sorted; thumbnail = `systems/<sys>.png` for sets named "default*" else `default.png`). Row rendered by `createDecorationItemTemplate` (5990). Helper `addDecorationSetOptionListComponent` is defined at 3468 | save: write key | `isScriptingSupported(DECORATIONS)` (not in switch, always true) AND feat(decoration) AND at least one decoration set found | BUILTIN |
| 6557 | System/Game options | LATENCY REDUCTION | submenu | n/a | n/a | `openLatencyReductionConfiguration(window, configName)` | feat(latency_reduction) | DECL |
| 6703 | System/Game options | COLORIZATION | list | SystemConf:`<cfg>-renderer.colorization` (note the `-renderer` infix, default "auto") | static list: AUTO, NONE + 126 hard-coded palette names (GB/GBC/SGB/Special/TWB, lines 6578-6700) | save: store only | feat(colorization) AND (`CustomFeatures::FeaturesLoaded` OR system is gb/gbc/gb2players/gbc2players) | DECL |
| 6715 | System/Game options | FULL BOOT | list | SystemConf:`<cfg>.fullboot` | static AUTO/ON/OFF | save: store only | feat(fullboot) AND (FeaturesLoaded OR system == ps2) | DECL |
| 6727 | System/Game options | EMULATED WIIMOTES | list | SystemConf:`<cfg>.emulatedwiimotes` | static AUTO/ON/OFF | save: store only | feat(emulated_wiimotes) AND (FeaturesLoaded OR system == wii) | DECL |
| 6739 | System/Game options | CHANGE SCREEN LAYOUT | list | SystemConf:`<cfg>.layout_option` | static: AUTO=auto, "LARGE SCREEN"=2, "SIDE BY SIDE"=3 | save: store only | feat(screen_layout) AND (FeaturesLoaded OR system == 3ds) | DECL |
| 6765 | System/Game options | INTERNAL RESOLUTION | list | SystemConf:`<cfg>.internalresolution` | static: AUTO=auto, "1:1"=0, x1=1, x2=2, x3=3, x4=4, x5=5, x8=8, x10=10 | save: store only | feat(internal_resolution) AND (FeaturesLoaded OR system in psp/wii/gamecube) | DECL |
| 6771 | System/Game options | (dynamic rows under group "SETTINGS") | other:custom-feature-rows | SystemConf:`<cfg>.<feature value>` per feature | computed: `systemData->getCustomFeatures(emulator, core)` (es_features.cfg), rendered by `addFeatures()` (defined 3906, catalogued in another part) | per feature definition | features defined for the current emulator/core (`group SETTINGS` added only if not first) | BUILTIN (already data driven; config would only reference "features from es_features.cfg") |
| 6778 | System/Game options | AUTOCONFIGURE CONTROLLERS | list | SystemConf:`<cfg>.disableautocontrollers` | static: AUTO="", ON="0", OFF="1" (inverted: value 0 means autoconfigure ON) | save: store only | feat(autocontrollers) | DECL |
| 6785 | System/Game options | EDIT PADTOKEY PROFILE | submenu/action | none (GuiKeyMappingEditor edits keyboard map file) | n/a | `editKeyboardMappings(window, systemData, true)` -> `GuiKeyMappingEditor` | system menu only (`fileData == nullptr`) AND `isScriptingSupported(EVMAPY)` (`/usr/bin/evmapy` exists) AND `isCurrentFeatureSupported(padTokeyboard)` AND `hasKeyboardMapping()` | BUILTIN |
| 6787 | System/Game options | CREATE PADTOKEY PROFILE | submenu/action | none | n/a | same call as above | same, but NOT `hasKeyboardMapping()` | BUILTIN |
| 6798 | Game options | LAUNCH THIS GAME AT STARTUP | switch | SystemConf:`global.bootgame.path` and `global.bootgame.cmd` (two keys) | n/a | initial state: `global.bootgame.path == game full path`; save, only if changed: path = game path or "", cmd = `fileData->getlaunchCommand(false)` or "" | per-game menu only (`fileData != nullptr`), `#ifndef WIN32` | BUILTIN (needs per-game context values: full path and computed launch command) |

### Main > ... > Format a disk (openFormatDriveSettings, 6929-6995; called from main-menu entry "FORMAT A DISK" at 1028)

| line | menu path | label | widget | storage | options source | on-change/save behaviour | visibility condition | class |
|---|---|---|---|---|---|---|---|---|
| 6952 | Main > (System) > FORMAT A DISK > FORMAT DEVICE | DEVICE TO FORMAT | list | none | script output: `ApiSystem::getFormatDiskList()` = `batocera-format listDisks`, each line "<id> <description>" (value = text before first space, label = rest); if empty a single NONE="" item; first item selected | none (value read by FORMAT NOW) | always inside this menu (parent entry at 1028 gated elsewhere) | DECL+SCRIPT |
| 6967 | same | FILE SYSTEM | list | none | script output: `ApiSystem::getFormatFileSystems()` = `batocera-format listFstypes`, one fs per line; NONE="" if empty; first selected | none | always | DECL+SCRIPT |
| 6969 | same | FORMAT NOW | action + validation + confirm | none | n/a | if disk or fs empty: `GuiMsgBox` "SELECTED OPTIONS ARE INVALID"; else confirm "ARE YOU SURE YOU WANT TO FORMAT THIS DRIVE?" YES/NO -> `ThreadedFormatter::start(window, disk, fs)` (async thread with progress UI, runs `ApiSystem::formatDisk` = `batocera-format format <disk> <fs>`, streaming output) then `s->close()` | always | BUILTIN (async job with progress; DECL+SCRIPT if config gains a "run command with progress popup" primitive) |

## Row counts per class

(Group headers are counted as DECL rows; each variant row that is compiled separately counts once. The two PADTOKEY rows are mutually exclusive variants.)

Total 114 rows: **DECL 72** (of which 6 are `DECL (hook)`, 15 are group headers, 4 are submenu references), **DECL+SCRIPT 19**, **BUILTIN 23**.

## Patterns that do not fit

1. **Menu rebuild after change / dependent visibility (network).** ENABLE WI-FI and LOCAL PLAY MODE toggle, run side-effect commands, then `delete s; openNetworkSettings(...)` to rebuild the menu with different rows visible (WI-FI NETWORKS, WI-FI COUNTRY, LOCAL PLAY MODE/ID depend on `wifi.enabled` / `wifi.adhoc.enabled` as they were at build time). A config needs `visible_if: conf <key> == X`, plus `rebuild_menu_on_change`, plus focus-restoration (`selectWifiEnable`, `selectAdhocEnable`). Same pattern: Emulator picker (6343) rebuilds the entire per-system menu because every later row depends on emulator/core; THEME SET sets `reloadGuiMenu` (delete + new GuiMenu).
2. **Cross-row coupling and multi-key writes.** LOCAL PLAY MODE writes five keys (`wifi.adhoc.id`, `global.netplay.host/port/relay`, `wifi.adhoc.enabled`) plus forced `saveSystemConf()`. WI-FI COUNTRY has no effect by itself; its value is only consumed by the ENABLE WI-FI save func (re-runs `wifictl connect` if the country changed). LAUNCH THIS GAME AT STARTUP writes two keys with values derived from the game. THEME SET resets ~9 named settings + every `subset.*` + all systems' view mode and runs load/save of a per-theme file (`themesettings/<theme>.cfg`). Emulator picker writes `.emulator` and `.core` from one "emu/core" value.
3. **Confirmation dialogs and result pop-ups.** RESTART ES, RESTART SYSTEM, SUSPEND, SHUTDOWN, FAST SHUTDOWN, FORMAT NOW (two-stage: validation msgbox then confirm). Post-action pop-ups: WI-FI ENABLED / CONFIGURATION ERROR, USB Networking IP message (output of a second command `usbgadget address`), TAILSCALE REAUTHENTICATE with URL parsed from `tailscale status`. A config needs `confirm: "<text>"`, `validate: non-empty(<widgets>)`, `notify: <template with command output>`.
4. **Toggles that run commands live and whose stored value is the command result, not the switch.** TAILSCALE VPN and ZeroTier One store `tsEnabled/ztEnabled` returned by `IsTailscaleUp()`/`IsZeroTierUp()` (the switch can stay "on" while the stored value is 0). WIREGUARD / SSH / SAMBA / SYNCTHING / cloud mount store the toggle regardless of command success. Services: the on/off commands run immediately on toggle (not on menu close), unlike addSwitch/addOptionList rows, which write on close. Status is read from SystemConf at build, never refreshed from the real service state (no live VPN up/down status text).
5. **Option lists whose current value or options come from a script at menu build.** USB GADGET (`usbgadget --options` and `usbgadget`), DEVICE TO FORMAT (`batocera-format listDisks`, "id desc" lines), FILE SYSTEM, VIDEO MODE (`batocera-resolution listModes`, "id:label"), SHADER SET (`getshaders`, comma separated), VIDEO FILTER (`getfilters`, comma separated). Output formats differ (space, newline, comma, `id:label`, `id desc`), so a config either needs a `separator`/`format` option or all scripts need normalising to one format (`value<TAB>label`).
6. **Copy-pasted blocks that could share one primitive.**
   - 15 near-identical `AUTO/ON/OFF` OptionLists in popSpecificConfigurationGui (lowerdeck, smooth, rewind, autosave, integerscale, fullboot, emulatedwiimotes, ...) = one `tristate` widget with key `<cfg>.<key>`.
   - 9 service toggles in NETWORK SERVICES / CLOUD / VPN (SSH, SAMBA, SIMPLE HTTP, SYNCTHING, MOUNT CLOUD DRIVE, WIREGUARD, TAILSCALE, ZeroTier, internal wifi GPIO) = `switch` with `on_cmds`, `off_cmds`, `conf_key`; SSH/SAMBA share the `/storage/.cache/services/<name>.conf` touch/rm convention (which looks like it should move into a rootfs service script).
   - 3 reload/quick-access reopen idioms (`delete s; openQuitMenu_static(w, true, false)`).
   - ~30 `Settings` switches/lists with the lambda `[s]{ s->setVariable("reloadAll", true);}` = a `reload: all` attribute.
   - Capability gating via env vars (`DEVICE_HAS_TOUCHSCREEN`, `DEVICE_SCANOUT_SCALING`, `DEVICE_HAS_DUAL_SCREEN`) and `#ifdef RK3399`: need `visible_if: env X == true` and a device-list condition (`device in [RK3399]` since `HW_DEVICE` is a compile-time macro).
   - `isFeatureSupported(emu, core, <feature>)` gating on ~15 rows: a `requires_feature: <name>` attribute.
   - Tristate gating by "system name == X unless features loaded" (`FeaturesLoaded || name == ...`) appears 5 times; in the ROCKNIX build `FeaturesLoaded` is normally true so the name checks are legacy.
7. **Per-context menus.** popSpecificConfigurationGui is one function that builds either a system menu or a game menu (`fileData == nullptr` vs not) and uses `<cfg>` as key prefix; it needs template variables (`${cfg}`, `${system}`, `${game.path}`, `${game.launch_command}`) and a per-context "scope" flag on rows.
8. **Dynamic option lists that are inherently ES-internal.** THEME SET / GAMELIST VIEW STYLE (theme data), DECORATION SET (filesystem scan + thumbnail row template + label-translation based value mapping: "AUTO" stored as "", "NONE" as "none", compared against translated strings, so this breaks under non-English locales), Emulator picker (es_systems.cfg), IP ADDRESS (getifaddrs).
9. **Quick Access vs Quit.** One function emits two different menus based on a flag; rows below QUICK ACCESS group header are conditional on the flag; some rows change label/behaviour based on state (PLANE MODE enable/disable, favourites add/remove) and rebuild the menu after the action. Needs `visible_if` on both a context flag and a runtime probe (`planemode status`), and "re-render after action".
10. **Sliders with live side effects.** SYSTEM VOLUME applies immediately (VolumeControl) and also persists `audio.volume` on save; MUSIC VOLUME applies on drag; BATTERY WARNING THRESHOLD writes its default (25) to SystemConf at menu build even if the user never changes it. Defaults written during build are a side effect a declarative config must express as `default:`.
11. **Quirks to preserve or fix.** ScrollLoadMedias is stored in SystemConf unlike its neighbours; VIDEO FILTER is gated on the *shaders* feature; the `GuiMsgBox` in unmount (skipped) is untranslated; `isScriptingSupported(RESOLUTION)` checks `rocknix-resolution` but `getVideoModes` calls `batocera-resolution`; the TAILSCALE/ZEROTIER entries have no "binary installed" check; `system.hostname` is stored but not applied here.

## Distinct shell commands / scripts invoked in range

Direct `Utils::Platform::runSystemCommand` / `GetShOutput` / `executeScriptLegacy` calls in range:

- `/usr/bin/internalwifi enable|disable` (RK3399 only)
- `systemctl stop sshd`, `systemctl disable sshd`, `systemctl enable sshd`, `systemctl start sshd`
- `rm /storage/.cache/services/sshd.conf`, `mkdir -p /storage/.cache/services/`, `touch /storage/.cache/services/sshd.conf`
- `systemctl stop nmbd`, `systemctl stop smbd`, `systemctl start nmbd`, `systemctl start smbd`
- `rm /storage/.cache/services/smb.conf`, `touch /storage/.cache/services/smb.conf`
- `systemctl disable --now simple-http-server`, `systemctl enable --now simple-http-server`
- `/usr/bin/usbgadget` (no args = print current), `/usr/bin/usbgadget --options`, `/usr/bin/usbgadget <function>`, `/usr/bin/usbgadget address`
- `systemctl stop syncthing`, `systemctl start syncthing`
- `rclonectl mount`, `rclonectl unmount`
- `wg-quick up /storage/.config/wireguard/wg0.conf`, `wg-quick down /storage/.config/wireguard/wg0.conf`, `systemctl start connman-vpn`, `systemctl stop connman-vpn`
- `systemctl start tailscaled`, `systemctl stop tailscaled`, `tailscale up --timeout=7s`, `tailscale down`, `tailscale status` (parsed)
- `systemctl start zerotier-one`, `systemctl stop zerotier-one`, `zerotier-cli -D/storage/.config/zerotier/ info` (parsed)
- `/usr/bin/getshaders` (comma separated list), `/usr/bin/getfilters` (comma separated list)

Via ApiSystem (all just wrap a script/command unless noted):

- `wifictl enable`, `wifictl connect '<ssid>' '<key>' '<country>'`, `wifictl disable`, `wifictl has_ap_mode` (ApiSystem.cpp:561-615; `wifictl list_saved / forget_saved / connect_saved` are used by GuiWifi, not in my range)
- `ping -c 1 -W 2 -t 255 8.8.8.8` / `1.1.1.1` / `9.9.9.9` (ApiSystem::ping)
- `batocera-resolution listModes` (getVideoModes with empty output; with output: `batocera-resolution --screen "<out>" listModes`)
- `batocera-format listDisks`, `batocera-format listFstypes`, `batocera-format format <disk> <fs>` (the last via ThreadedFormatter -> formatDisk)
- `batocera-planemode status|enable|disable`
- `/usr/sbin/pm-suspend`, `/usr/bin/pm-is-supported --suspend`
- Not scripts (ES-internal, no shell): getIpAddresses (getifaddrs), VolumeControl, AudioManager, `quitES` (touches `/tmp/reboot.please` / `/tmp/shutdown.please`, then `runRestartCommand` / `runShutdownCommand`, scripting events quit/reboot/shutdown/theme-changed/update-gamelists), GuiWifi scanning, GuiImageViewer::showPdf.
- Existence probes used for visibility: `/usr/bin/pdftoppm`, `/usr/bin/pdfinfo`, `/usr/bin/batocera-planemode`, `/usr/bin/evmapy`, `/usr/sbin/pm-suspend`, `/usr/bin/pm-is-supported`, `/storage/.config/wireguard/wg0.conf`.
- Env vars read: `DEVICE_HAS_TOUCHSCREEN`, `DEVICE_SCANOUT_SCALING`, `DEVICE_HAS_DUAL_SCREEN` (substring "true").
