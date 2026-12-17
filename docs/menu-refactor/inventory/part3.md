# GuiMenu.cpp inventory, part 3 (lines 3468-5208)

File: `es-app/src/guis/GuiMenu.cpp`. Functions covered: addDecorationSetOptionListComponent, addFeatureItem, addFeatures, openGamesSettings, openMissingBiosSettings, updateGameLists, openSystemEmulatorSettings, openEmulatorSettings, openThemeConfiguration.

Skipped (not compiled for ROCKNIX): 172 lines in range = `!defined(ROCKNIX)` blocks (3734-3738, 3741-3745 first half, 3755-3759, 3762-3766 first half, 4125-4129, 4136-4140, 4150-4152, 4156-4162 first half, 4172-4176, 4186-4188, 4952-5008) plus the `#if defined(BATOCERA)` DECORATIONS submenu 4197-4263 (67 lines; ~11 menu rows: DECORATIONS submenu, STRETCH BEZELS, SHOW TATTOO OVER BEZEL, TATTOO CORNER, CUSTOM .PNG IMAGE PATH, RESIZE TATTOO + decoration set). The ranges overlap a little with the line-count sum; treat 172 as approximate (+-5). 4952-5008 hides 4 rows (SHOW GUN/WHEEL/TRACKBALL/SPINNER ICON).

General runtime semantics that matter for every row (GuiSettings, es-app/src/guis/GuiSettings.cpp):
- Rows do NOT write on change. Each widget registers a lambda with `addSaveFunc`; all lambdas run when the GuiSettings is closed (`close()` -> `save()`), then `Settings::saveFile()` and `SystemConf::saveSystemConf()` are called. "store only" below means "written at menu close".
- `SystemConf` = batocera.conf-style file (keys like `global.ratio`); `Settings` = es_settings.cfg.
- isScriptingSupported(X): true if listed executables exist in /usr/bin; `SHADERS` and `DECORATIONS` have no executable check (always true); `RETROACHIVEMENTS` is true only if built with `CHEEVOS_DEV_LOGIN` (package.mk passes it); `NETPLAY` needs `/usr/bin/7zr`; `BIOSINFORMATION` needs `/usr/bin/rocknix-systems`; `RESOLUTION` needs `/usr/bin/rocknix-resolution` (but the options are then listed via `batocera-resolution listModes`, see below).

---

## Existing es_features mechanism

### Files and loading
- Loader: `es-app/src/CustomFeatures.cpp` (`CustomFeatures::loadEsFeaturesFile()`), called from SystemData.cpp:935 during system loading. Data structures in CustomFeatures.h.
- Main file: `Paths::getUserEmulationStationPath()/es_features.cfg` if it exists, else `Paths::getEmulationStationPath()/es_features.cfg`. ROCKNIX ships `projects/ROCKNIX/packages/ui/emulationstation/config/common/es_features.cfg` (1963 lines).
- Extra files: any `es_features_*.cfg` in user ES dir and system ES dir are merged in (`loadAdditionnalFeatures`): `<sharedFeatures>` and `<globalFeatures>` children are merged/replaced by key `value` (importXmlElements; note the replacement removal code `srcSystem.remove_child(srcSystem)` looks buggy/no-op, so duplicates are probably appended rather than replaced), `<emulator>` elements are appended. This is already a drop-in "plugin" mechanism for adding rows without editing the main file.
- XML root is `<features>`. Parsed with pugixml; parse errors only log and return false (no menu rows then).

### Element tree
```
<features>
  <sharedFeatures>            reusable <feature> definitions (looked up by value or name)
    <feature .../>
  <globalFeatures>            rows appended to GAME SETTINGS (global.*) menu
    <feature .../>  |  <sharedFeature name|value .../>
  <emulator name="a,b" [features="csv"]>      comma-separated names allowed
    <features> <feature/>... </features>      (the wrapper <features> is optional; children of node itself are used otherwise)
    <cores>? <core name="x,y" [features="csv"]> (<features>...)? <systems>? <system name="s" [features="csv"]>(<features>...)?
    <systems>? <system name=...>
```
So scopes: emulator, core, system (under emulator), system under core. Per-system menus merge them (popSystemConfigurationGui, 6261-6771, other part) and call `addFeatures(..., configName = <system> or <system>["<game>"])`. Global menu calls `addFeatures(GlobalFeatures, ..., "global", ...)` at line 4343.

### `<feature>` attributes (CustomFeature struct)
- `name` (required; display label; also default key source), `value` (storage key suffix; default = name with spaces replaced by `_`), `description`, `submenu` (name of a sub-menu to group it in), `group` (group header text), `order` (int; only GlobalFeatures are sorted, stable sort by `order`), `preset` (widget type, see below), `preset-parameters` (space-separated args, only used by slider/sliderauto).
- Children: `<choice name=".." [value=".."]/>` (value defaults to name with spaces->`_`). A feature is only kept if it has >=1 choice OR a `preset` (loadCustomFeatures end).
- `<sharedFeature name|value=".." [submenu|preset|preset-parameters|group|order overrides]/>` instantiates a shared definition with overrides. Also `features="a,b"` attribute on emulator/core/system selects shared features by `value` (this attr also doubles as a bitflag list of built-in EmulatorFeatures: ratio, rewind, smooth, shaders, ... which are hardcoded menu rows in C++; a shared feature with the same value overrides the hardcoded one).
- Translation: `pgettext("game_options", name/description/group/submenu/choice name)`.

### Widgets producible (addFeatureItem, 3469-3850)
| preset | widget | stored value |
|---|---|---|
| (none, only `<choice>`s) | list (OptionListComponent) with implicit first entry AUTO = `""` | chosen choice value; AUTO -> "" |
| `hidden` | nothing | - |
| `input` / `password` | text-input row (`addInputTextConfigRow`; password masked) | free text |
| `image` `video` `folder` `document` `files` | file-browser row (GuiFileBrowser IMAGES/VIDEO/DIRECTORY/MANUALS/FILES) | path |
| `switch` / `switch_default_off` | on/off switch | "1" on, "" off |
| `switchon` / `switch_default_on` | switch, default on | "" on, "0" off |
| `switchoff` / `switch_default_off_reverse_value` | switch, default on, reversed | "" on, "1" off |
| `switchauto` | 3-state switch (auto/on/off) | ""=auto, "1", "0" |
| `slider` | slider; params `from to step default suffix` | float as std::to_string (e.g. "5.000000") |
| `sliderauto` | slider with AUTO; params `from to step suffix` | "" for auto else float string |
| `shaders`/`shaderset` | list AUTO, NONE, + `/usr/bin/getshaders` comma output (ROCKNIX) | value or "auto"/"none" |
| `videofilters` | list AUTO, NONE, + `/usr/bin/getfilters` comma output (ROCKNIX) | idem |
| `decorations`/`bezel` | list AUTO, NONE, + decoration set dirs (current system) with thumbnail row template | set name |
| `videomodes`/`videomode` | list AUTO + `ApiSystem::getVideoModes()` (`batocera-resolution listModes`, lines `id:label`) | id |
| `runners` | list AUTO + `batocera-wine-runners` | runner |
Note the stored AUTO value is "" for plain lists but "auto" for the preset lists (shaders, videofilters, decorations, videomodes, runners): inconsistent.

### Storage key naming
`storageName = configName + "." + feat.value` where configName is `global`, `<system>` or `<system>["<game path>"]` (per-game). If configName=="global" and `value` already starts with `global.` it is used verbatim. All in `SystemConf` (never `Settings`). No way to target `Settings` (es_settings.cfg) keys.

### Conditions / inheritance / presets
- There is NO per-row visibility condition mechanism. Rows appear based on where they are declared (emulator/core/system scope) and the bitflag `features=` attribute. `hasGlobalFeature(name)` only suppresses the hardcoded C++ row of the same key (e.g. `<globalFeatures><feature value="ratio"/>` replaces built-in GAME ASPECT RATIO).
- Inherited-value hint: for non-global storage, the row description auto-appends "Current setting : <label of global.X or system X>" when a global/system value exists.
- Groups: `group` attr -> `settings->addGroup(...)` header; features grouped with `groupBy(group)`; a default group name (e.g. "DEFAULT GLOBAL SETTINGS" / "SETTINGS") is injected for ungrouped ones.
- Submenus: features sharing `submenu` text collapse into one arrow row (a `MultiLineMenuEntry`) that opens a child GuiSettings; the parent row's description is a live summary "Name : VALUE" of the non-empty stored values of its children (refreshed on child close). Submenu is one level only, no nesting.

### Limitations for reuse as general (system, non-per-emulator) menus
1. Storage is hard-wired to `SystemConf` with prefix `<configName>.`; cannot address `Settings:` keys, arbitrary full keys (except the `global.` special case), or write multiple keys.
2. Only value-store: no on-change/on-save command, no ES-internal action hook, no "apply" step (reload/restart/run script).
3. No `submenu`-type row that points to a named built-in menu, no action/button rows, no info/read-only rows, no confirmation dialogs.
4. No visibility conditions (env var, file exists, command exit code, other key's value). No dependent options.
5. Option lists are either static `<choice>`s or one of ~5 hard-coded presets calling specific scripts; no generic "options from script" (`<choice>` cannot be generated at runtime).
6. Every list gets an implicit AUTO row with value ""/"auto" (cannot disable). Switch semantics are fixed to the 1/""/0 convention above; arbitrary on/off values (e.g. "enabled"/"disabled", "yes"/"no") impossible. Slider writes float strings ("5.000000"), not integers.
7. Group/submenu structure is per-feature attribute, flat, not a tree; no nested submenus; ordering only by `order` for GlobalFeatures (per-emulator features keep file order).
8. Values loaded once at ES start (`loadEsFeaturesFile`), labels translated through the `game_options` gettext context only; no icons, no per-row help text beyond `description`.
9. Rows for systems appear in the "GAME SETTINGS" global menu only through `<globalFeatures>`, appended at 4343 AFTER the hardcoded rows (position cannot be controlled), so it cannot replace the hardcoded layout without more work.
10. The shipped ROCKNIX es_features.cfg uses only `<emulator>/<cores>/<core>/<features>/<feature>/<choice>` (28 emulators, 309 features, 944 choices); no `<sharedFeatures>`, no `<globalFeatures>`, no `preset=`, no `submenu=`, no `group=`. So presets/submenus/global features are implemented but unexercised by the distro file.

---

## Inventory table

Menu path notation: `MAIN` = main menu. "GS" = MAIN > GAME SETTINGS (openGamesSettings, reached via main-menu line 173/183 for ROCKNIX when full UI mode). Class: DECL / DECL+SCRIPT / BUILTIN. "HOOK" in notes means the on-change step is a named ES-internal action (not a shell command).

### addDecorationSetOptionListComponent / GS (decorations row)
| line | menu path | label | widget | storage | options source | on-change/save | visibility | class |
|---|---|---|---|---|---|---|---|---|
| 3485 (called 4264) | MAIN>GS | DECORATION SET | list (with image row-template thumbnails) | SystemConf:`global.bezel` (AUTO->"", NONE->"none", else set name) | computed: `getDecorationsSets(current system)` scans `Paths::getUserDecorationsPath()` + `getDecorationsPath()` dirs, sorted/deduped; plus AUTO, NONE | store only. AUTO/NONE detected by comparing against translated `_("AUTO")`/`_("NONE")` strings (locale-fragile) | `isScriptingSupported(DECORATIONS)` (always true) && !hasGlobalFeature("bezel") && sets non-empty | DECL+SCRIPT (script listing decoration set names, e.g. `ls`; thumbnails lost unless builtin row-template named) |

### openGamesSettings (3995-4387), path MAIN > GAME SETTINGS
| line | menu path | label | widget | storage | options source | on-change/save | visibility | class |
|---|---|---|---|---|---|---|---|---|
| 4001 | GS | TOOLS | group-header | none | n/a | n/a | always | DECL |
| 4004 | GS | UPDATE GAMELISTS | action | none | n/a | `updateGameLists(window)` (confirm=true): if ThreadedScraper/ThreadedHasher running -> yes/no msgbox to stop; else msgbox "REALLY UPDATE GAMELISTS?" -> `Scripting::fireEvent("update-gamelists")` then `ViewController::reloadAllGames(window,true,true,true)` | always | BUILTIN |
| 4006 | GS | MOONLIGHT GAME STREAMING | action | none | n/a | `GuiMoonlight::show(mWindow)` (custom GUI) | always (no condition; shown on ROCKNIX) | BUILTIN |
| 4010 | GS | RETROACHIEVEMENTS | submenu(action) | none | n/a | `checkNetwork()` then `GuiRetroAchievements::show` | SystemConf global.retroachievements true && !Settings RetroachievementsMenuitem && global.retroachievements.username != "" | BUILTIN |
| 4021 | GS | ACCOUNTS | group-header | none | n/a | n/a | isScriptingSupported(RETROACHIVEMENTS) (CHEEVOS_DEV_LOGIN build) OR (SystemData::isNetplayActivated() && /usr/bin/7zr exists) | DECL |
| 4025 | GS>ACCOUNTS | RETROACHIEVEMENTS SETTINGS | submenu | none (child menu `openRetroachievementsSettings()` is outside range) | n/a | opens other menu | isScriptingSupported(RETROACHIVEMENTS) | BUILTIN (target menu in other part) |
| 4029 | GS>ACCOUNTS | NETPLAY SETTINGS (icon iconNetplay) | submenu | none (`openNetplaySettings()` outside range) | n/a | opens other menu | isNetplayActivated() && /usr/bin/7zr | BUILTIN (target menu in other part) |
| 4034 | GS | BIOS SETTINGS | group-header | none | n/a | n/a | /usr/bin/rocknix-systems exists | DECL |
| 4035 | GS>BIOS | MISSING BIOS CHECK | submenu(action) | none | n/a | `openMissingBiosSettings()` -> `GuiBios::show` (custom GUI) | same as above | BUILTIN |
| 4039 | GS>BIOS | CHECK BIOS FILES BEFORE RUNNING A GAME | switch | Settings:`CheckBiosesAtLaunch` (bool) | n/a | store only | same as above | DECL (needs Settings: target) |
| 4044 | GS | SAVESTATES | group-header | none | n/a | n/a | always | DECL |
| 4049 | GS>SAVESTATES | AUTO SAVE/LOAD (desc "Load latest savestate on game launch...") | switch | SystemConf:`global.autosave` ("1" / "") | n/a | store only | always | DECL |
| 4060 | GS>SAVESTATES | INCREMENTAL SAVESTATES | list (each option has a description) | SystemConf:`global.incrementalsavestates` | static list: INCREMENT PER SAVE=""; INCREMENT SLOT="0"; DO NOT INCREMENT="2" (comment: "" must not be 1) | store only | always | DECL |
| 4066 | GS>SAVESTATES | SHOW SAVESTATE MANAGER (desc "Display savestate manager before launching a game.") | list | SystemConf:`global.savestates` | static: NO="auto", ALWAYS="1", IF NOT EMPTY="2" | store only | always | DECL |
| 4069 | GS | DEFAULT GLOBAL SETTINGS | group-header | none | n/a | n/a | always | DECL |
| 4075 | GS>DEFAULT | lowerdeck (label lowercase, untranslated-looking) | list | SystemConf:`global.lowerdeck` | static AUTO="auto", ON="1", OFF="0" | store only | env `DEVICE_HAS_DUAL_SCREEN` contains "true" | DECL (env condition) |
| 4083 | GS>DEFAULT | GAME ASPECT RATIO (desc "Force the game to render in this aspect ratio.") | list | SystemConf:`global.ratio` (default shown "auto") | computed: `LibretroRatio::getInstance()->getRatio()` static C++ map name->value (LibretroRatio.h) | store only | !hasGlobalFeature("ratio") | DECL (list must be copied into config, or exposed via script) |
| 4091 | GS>DEFAULT | VIDEO MODE (desc "Sets the display's resolution. Does not affect the rendering resolution.") | list | SystemConf:`global.videomode` | ApiSystem::getVideoModes() = script output of `batocera-resolution listModes` (lines `id:label`, split on first ':'), prefixed AUTO="auto" | store only (no live apply; applied by launcher) | `isScriptingSupported(RESOLUTION)` (/usr/bin/rocknix-resolution exists) && !hasGlobalFeature("videomode") | DECL (script output w/ id:label format) |
| 4100 | GS>DEFAULT | SMOOTH GAMES (BILINEAR FILTERING) | list | SystemConf:`global.smooth` | static AUTO="auto", ON="1", OFF="0" | store only | !hasGlobalFeature("smooth") | DECL |
| 4109 | GS>DEFAULT | REWIND (desc "Store past states to rewind to in realtime, if the core supports it.") | list | SystemConf:`global.rewind` | static AUTO/ON/OFF = auto/1/0 | store only | !hasGlobalFeature("rewind") | DECL |
| 4118 | GS>DEFAULT | INTEGER SCALING (PIXEL PERFECT) | list | SystemConf:`global.integerscale` | static AUTO/ON/OFF = auto/1/0 | store only | !hasGlobalFeature("integerscale") | DECL |
| 4148 | GS>DEFAULT | SHADER SET | list | SystemConf:`global.shaderset` | AUTO="auto", NONE="none", then script output of `/usr/bin/getshaders` (comma-separated, labels upper-cased, passed through `_()`) | store only | isScriptingSupported(SHADERS) (always true) && !hasGlobalFeature("shaderset") | DECL (script output, comma separated) |
| 4184 | GS>DEFAULT | VIDEO FILTER | list | SystemConf:`global.videofilters` | AUTO="auto", NONE="none", then `/usr/bin/getfilters` (comma-separated) | store only | SHADERS && !hasGlobalFeature("shaderset") on ROCKNIX (the ROCKNIX `#else` branch at 4176 reuses the shaders condition, likely copy-paste: should be videofilters) | DECL (script output) |
| 4271 | GS>DEFAULT | LATENCY REDUCTION | submenu | none (child menu `openLatencyReductionConfiguration(mWindow,"global")`, defined at 3230, other part) | n/a | opens child menu | !hasGlobalFeature("runahead") | BUILTIN (target menu in other part; could become DECL when that part is converted) |
| 4276 | GS>DEFAULT | AI GAME TRANSLATION | submenu (inline children) | none | n/a | child menu (rows below); on close explicit `SystemConf::saveSystemConf()` | !hasGlobalFeature("ai_service_enabled") | DECL |
| 4284 | GS>DEFAULT>AI GAME TRANSLATION | ENABLE AI TRANSLATION SERVICE | switch | SystemConf:`global.ai_service_enabled` ("1"/"0", written only if changed) | n/a | store only | (parent condition) | DECL (note writes "0" not "") |
| 4314 | ...>AI GAME TRANSLATION | TARGET LANGUAGE | list (21 static entries, labels are native-language names and not translated) | SystemConf:`global.ai_target_lang` (default "En" if empty) | static: ENGLISH=En, FRANCAIS=Fr, PORTUGUES=Pt, DEUTSCH=De, ELLINIKA=El, ESPANOL=Es, CESTINA=Cs, DANSK=Da, HRVATSKI=Hr, MAGYAR=Hu, ITALIANO=It, Japanese=Ja, Korean=Ko, NEDERLANDS=Nl, NORSK=Nn, POLSKI=Pl, ROMANA=Ro, Russian=Ru, SVENSKA=Sv, TURKCE=Tr, Chinese=Zh | store only if changed | (parent) | DECL |
| 4317 | ...>AI GAME TRANSLATION | AI TRANSLATION SERVICE URL | text-input | SystemConf:`global.ai_service_url` | n/a | store (via addInputTextConfigRow) | (parent) | DECL |
| 4323 | ...>AI GAME TRANSLATION | PAUSE ON TRANSLATED SCREEN | switch | SystemConf:`global.ai_service_pause` ("1"/"0") | n/a | store only if changed | (parent) | DECL |
| 4343 | GS>DEFAULT | (dynamic rows from `<globalFeatures>`; see mechanism section) | dynamic | SystemConf:`global.<value>` | es_features.cfg | store only | list non-empty; shipped ROCKNIX cfg has none | n/a (existing mechanism) |
| 4349 | GS>DEFAULT | AUTOCONFIGURE CONTROLLERS | switch (inverted) | SystemConf:`global.disableautocontrollers` ("" = on, "1" = off) | n/a | store only | !hasGlobalFeature("disableautocontrollers") && any loaded SystemData has cores with `EmulatorFeatures::autocontrollers` (computed from es_features.cfg / systems) | DECL (needs inverted-switch value mapping + named C++ predicate for visibility) |
| 4353 | GS | SYSTEM SETTINGS | group-header | none | n/a | n/a | always | DECL |
| 4356 | GS>SYSTEM SETTINGS | PER SYSTEM ADVANCED CONFIGURATION | submenu (dynamic children) | none | computed: iterate `SystemData::sSystemVector`, skip collections, non-game systems, PLATFORM_IGNORE, and systems without `hasFeatures()`/`hasEmulatorSelection()` | first calls `s->save()` (saves the parent GS menu eagerly), then opens list; each child entry (4374) calls `popSystemConfigurationGui(window, system)` (6261, other part) | always | BUILTIN |

### openMissingBiosSettings (4382-4385)
No rows of its own; calls `GuiBios::show(mWindow)` (BUILTIN custom GUI), counted at 4035.

### updateGameLists (4390-4421)
Not a row; behaviour of row 4004 (also invoked from GuiCollectionSystemsOptions.cpp:368 UPDATE GAMELISTS, and HttpServerThread without confirm). See row 4004.

### openSystemEmulatorSettings / openEmulatorSettings (4424-4531)
NOTE: for ROCKNIX, `openEmulatorSettings()` is only referenced at line 202, inside the `#else` (non-BATOCERA/non-ROCKNIX) branch of the main menu, so these two functions are compiled but NOT reachable in the ROCKNIX UI (dead code). Per-system emulator/core selection on ROCKNIX is done inside popSystemConfigurationGui (other part). Catalogued anyway for completeness.
| line | menu path | label | widget | storage | options source | on-change/save | visibility | class |
|---|---|---|---|---|---|---|---|---|
| 4521 | (MAIN>EMULATOR SETTINGS, unreachable) | one entry per system (system->getFullName()) | submenu (dynamic) | none | computed: systems that are not collections, have >=1 emulator, and not (1 emulator with <=1 core) | `openSystemEmulatorSettings(system)` | n/a | BUILTIN |
| 4454 | (...>system) | Emulator | list | Settings:`<system>.emulator` (es_settings, NOT SystemConf) | computed: AUTO="" + `system->getEmulators()` names | selected-changed callback repopulates the Core list; store at close | n/a | BUILTIN |
| 4488 | (...>system) | Core | list (options depend on Emulator selection) | Settings:`<system>.core` | computed: AUTO="" + cores of the selected emulator | store at close; both keys written together | n/a | BUILTIN |

### openThemeConfiguration (4534-5207)
Entry points: MAIN>USER INTERFACE SETTINGS>THEME CONFIGURATION (5283, `systemTheme` empty = global mode, `theme_set` non-null forces "YOU MUST APPLY THE THEME BEFORE EDITING ITS CONFIGURATION" msgbox if selected theme differs from `Settings ThemeSet`), and gamelist options>VIEW OPTIONS>VIEW CUSTOMIZATION (GuiGamelistOptions.cpp:236, `systemTheme` = system theme folder = per-system mode). Menu title: THEME CONFIGURATION or VIEW CUSTOMIZATION. "G" = global mode only, "S" = per-system mode only.
| line | menu path | label | widget | storage | options source | on-change/save | visibility | class |
|---|---|---|---|---|---|---|---|---|
| 4566 | THEME CONFIG / VIEW CUSTOMIZATION | GAMELIST STYLE | group-header | none | n/a | n/a | global OR (showGridFeatures && theme has "grid" view) | BUILTIN (theme-state condition) |
| 4608 | G | GAMELIST VIEW STYLE | list | Settings:`GamelistViewStyle` | computed: "automatic" + `theme->getViewsOfTheme()` (basic/detailed/grid/video/gamecarousel or theme-custom views; fallback basic/detailed if no system) | at close: `setString`; if changed -> reloadAll | global only, and theme has >1 views (or system null) | BUILTIN |
| 4636 | G or S | DEFAULT GRID SIZE | list | G: Settings:`DefaultGridSize`; S: `system->setSystemViewMode(viewMode, gridOverride)` (per-system override stored by SystemData) | static `GuiGamelistOptions::gridSizes` ("automatic", "WxH" values) | parse "WxH" -> value; reloadAll if changed | showGridFeatures && system && theme->hasView("grid") | BUILTIN |
| 4691-4780 (rows at 4744/4749/4776 groups, 4762 spacer, 4765/4767/4769/4779 row) | G or S | dynamic: one list per theme subset (label = subset display name or "THEME <SUBSET>"; descriptions "DEFAULT VALUE : X" or applies-to view names) | list (plus group-headers GAMELIST THEME OPTIONS / THEME OPTIONS, and a blank spacer row when displayName == "-" and <=1 item) | Settings: `subset.<name>`, special names `ThemeColorSet`, `ThemeIconSet`, `ThemeMenu`, `ThemeSystemView`, `ThemeGamelistView`, `ThemeRegionName` for colorset/iconset/menu/systemview/gamelistview/region; per-system `subset.<systemTheme>.<name>` | computed from theme XML (`theme->getSubSets`, `getSubSetNames(viewName)`) | at close: value == theme default -> stored as ""; reloadAll when changed | exists per theme | BUILTIN |
| 4800 | S | GAMELIST OPTIONS | group-header | none | n/a | n/a | per-system mode | DECL |
| 4809 | S | SHOW FAVORITES ON TOP | list (desc "DEFAULT VALUE : <YES/NO from Settings FavoritesFirst>") | Settings:`<system>.FavoritesFirst` | static AUTO="", YES="1", NO="0" | at close; if changed -> flag reloadAll (HOOK reload views) | S | DECL (+ HOOK, per-system key template, dynamic default text) |
| 4823 | S | SHOW HIDDEN FILES | list | Settings:`<system>.ShowHiddenFiles` | static AUTO/YES/NO = ""/1/0 | reloadAll flag if changed | S | DECL (+HOOK) |
| 4841 | S | SHOW FOLDERS | list | Settings:`<system>.FolderViewMode` | static AUTO="", always, never, "having multiple games" | reloadAll flag if changed | S | DECL (+HOOK) |
| 4855 | S | SHOW '..' PARENT FOLDER | list | Settings:`<system>.ShowParentFolder` | static AUTO/YES/NO = ""/1/0 | reloadAll flag if changed | S | DECL (+HOOK) |
| 4862 | S | ICONS | group-header | none | n/a | n/a | S | DECL |
| 4877 | S | SHOW TAGS ICONS | list | Settings:`<system>.ShowTags` | static AUTO="auto", BEFORE NAME="0", AFTER NAME="1", NO="2" (default text mapped from global ShowTags: 1->AFTER NAME, 2->NO, else BEFORE NAME) | reloadAll flag if changed | S | DECL (+HOOK) |
| 4904 | S | SHOW REGION FLAG | list | Settings:`<system>.ShowFlags` | static AUTO="auto", NO="0", BEFORE NAME="1", AFTER NAME="2" | reloadAll flag if changed | S | DECL (+HOOK) |
| 4918 | S | SHOW SAVESTATE ICON | list | Settings:`<system>.ShowSaveStates` | static AUTO ""/YES 1/NO 0 | reloadAll flag if changed | S | DECL (+HOOK) |
| 4932 | S | SHOW MANUAL ICON | list | Settings:`<system>.ShowManualIcon` | static AUTO ""/YES 1/NO 0 | reloadAll flag if changed | S | DECL (+HOOK) |
| 4946 | S | SHOW RETROACHIEVEMENTS ICON | list | Settings:`<system>.ShowCheevosIcon` | static AUTO ""/YES 1/NO 0 | reloadAll flag if changed | S | DECL (+HOOK) |
| 5017 | S | SHOW FILENAMES INSTEAD | list | Settings:`<system>.ShowFilenames` | static AUTO ""/YES 1/NO 0 (AUTO selected only when value == "" , unlike others) | if changed: `SystemData::resetSettings()`, `FileData::resetSettings()`, reloadAll | S | BUILTIN (cache resets) |
| 5044 | S | FILE EXTENSIONS | multi-select list | Settings:`<system>.HiddenExt` = ';'-joined list of the UNCHECKED extensions (inverted) | computed: `system->getExtensions()` (ids = lower-case ext without dot) | if changed: `Settings::saveFile()`, flags reloadAll + forceReloadGames (-> `ViewController::reloadAllGames(window,false)`) | S && !isCollection && isGameSystem | BUILTIN |
| 5076 | G | TOOLS | group-header | none | n/a | n/a | global only | DECL |
| 5078 | G | RESET CUSTOMIZATIONS | action | none | n/a | set vars resetTheme+reloadAll and close; at close handler: blanks ~10 Settings keys (GamelistViewStyle, DefaultGridSize, Theme*...), all `subset.*`, per-system FavoritesFirst/ShowHiddenFiles/FolderViewMode/ShowFilenames/ShowParentFolder, `system->setSystemViewMode("automatic")`, deletes `<userES>/themesettings/<ThemeSet>.cfg` | global only | BUILTIN |
| 5113-5206 | both | (final save lambda, no row) | n/a | n/a | n/a | writes all subset keys, grid size, gamelist style; then `CollectionSystemManager::updateSystemsList()`, `ViewController::reloadAll`, `window->closeSplashScreen()` (global) or `system->loadTheme(); resetFilters(); reloadSystemListViewTheme; reloadGameListView` (per-system) | | BUILTIN |

---

## Row counts (ROCKNIX-compiled, excluding generic es_features rows)

Each table row counts once (dynamic theme-subset row = 1; group-headers included; the final-save-lambda pseudo-row excluded):
- DECL: 36 (12 are group-headers; 9 of the 36 are the per-system gamelist/icon lists that need a named reload-views hook; 4 are AI-translation children)
- DECL+SCRIPT: 1 (DECORATION SET)
- BUILTIN: 18 (includes 3 submenu rows whose target menu lives in another part: RETROACHIEVEMENTS SETTINGS, NETPLAY SETTINGS, LATENCY REDUCTION; and 3 unreachable-on-ROCKNIX emulator/core rows)
- Total 55 rows.

## Patterns that do not fit

1. **Eager parent save before submenu**: row 4356 calls `s->save()` on the parent menu before opening the per-system list; and the AI sub-menu forces `saveSystemConf()` itself. Save timing is "on menu close" everywhere else. A config format needs an explicit "save-before-open" / "flush" notion, or must tolerate lost edits.
2. **Hidden/derived visibility conditions** that are C++ predicates: `hasGlobalFeature(key)` (suppress row if es_features `<globalFeatures>` defines same key), `isScriptingSupported(X)` (executable exists in /usr/bin), `SystemData::isNetplayActivated()`, "any system supports autocontrollers", `DEVICE_HAS_DUAL_SCREEN` env, theme `hasView("grid")`, theme `getViewsOfTheme().size() > 1`, and a 3-way AND for RetroAchievements (SystemConf bool && !Settings bool && non-empty username). A config needs a small condition language: exec-exists, env-equals, conf-key-equals/non-empty, named builtin predicate.
3. **Two storage back-ends** with identical key shapes: SystemConf (batocera.conf; `global.*`, `<system>.*`) vs Settings (es_settings.cfg; `CheckBiosesAtLaunch`, `<system>.emulator`, `<system>.FavoritesFirst`, `subset.*`). The existing es_features path only supports SystemConf. Config needs `store="settings|systemconf"` per row.
4. **Per-system / per-game scoping**: global menu writes `global.X`; per-system menu writes `<system>.X`, per-game `<system>["<path>"].X`. The same logical option (ratio, smooth, rewind, integerscale, shaderset, videofilters, bezel, videomode, latency, ...) is hand-coded twice (global in 4075-4270 vs per-system in 6261-6770). One primitive with a `${scope}` key prefix + "inherited/global value" description would collapse both. addFeatureItem already implements the inheritance hint ("Current setting : ...").
5. **Copy-pasted AUTO/ON/OFF list** (`auto/1/0`) appears 4x here (smooth, rewind, integerscale, lowerdeck) and `AUTO/YES/NO` (`""/1/0`) 10x in theme per-system options; plus many near-identical switch variants (4 switch presets with different encodings). Strongly suggests a `tristate` primitive with configurable encoding (auto value "" vs "auto"; on "1"; off "0").
6. **Inconsistent encodings**: AUTO stored as `"auto"` (smooth, rewind, ratio, savestates), `""` (incrementalsavestates, Settings per-system options), or absent; switch off stored as "" (autosave) or "0" (AI service). Disable-style keys inverted (`disableautocontrollers`). A config needs `on_value/off_value/auto_value` per row.
7. **Value lists from scripts in two formats**: `getshaders`/`getfilters` return one comma-separated line (labels = uppercased values); `batocera-resolution listModes` returns newline-separated `id:label`. Need `options_cmd` with `sep=","|"\n"` and `format=value|value:label`. Also AUTO/NONE prefix rows are added in C++.
8. **Options that depend on another entry**: Emulator -> Core list in 4424 (changing emulator repopulates core list). Not expressible declaratively except via `depends_on`; keep BUILTIN. Also "Theme sub-sets" are generated from theme XML.
9. **Restart/reload side effects**: all theme/gamelist options set `reloadAll` flags consumed by one big save lambda (`ViewController::reloadAll`, `reloadAllGames`, `reloadSystemListViewTheme`, `CollectionSystemManager::updateSystemsList`, `closeSplashScreen`). Config needs named post-save hooks, collected and deduped per menu (e.g. `on_change: reload_views`), not per-row immediate commands.
10. **Confirmation dialogs / guards**: UPDATE GAMELISTS (running scraper/hasher check, then confirm, then scripting event), "YOU MUST APPLY THE THEME BEFORE EDITING", RESET CUSTOMIZATIONS closes menu. `checkNetwork()` guard before RetroAchievements. Would need `confirm="..."` and `require="network"` attributes, or stay BUILTIN.
11. **Multi-key writes / multi-step save**: Emulator+Core written together; theme resets blank dozens of keys and delete a file; `FILE EXTENSIONS` computes the complement of selection and joins with ';'; slider stores float strings.
12. **Dead/likely-buggy code**: `openEmulatorSettings` unreachable on ROCKNIX; VIDEO FILTER row on ROCKNIX is gated by `hasGlobalFeature("shaderset")` instead of "videofilters" and on SHADERS rather than VIDEOFILTERS; `RESOLUTION` capability checks `rocknix-resolution` but options come from `batocera-resolution`; DECORATION SET compares against translated "AUTO"/"NONE" strings; AI service switches store "0" not "". The lowerdeck label is lowercase. Text labels in 4075 `_("lowerdeck")`.
13. **Dynamic row sets**: per-system entries (4374, 4521), theme subsets, and any es_features. Config needs a `foreach: systems|...` generator or must reference a builtin.
14. **Submenu rows pointing to menus in other parts** (retroachievements settings, netplay settings, latency reduction, per-system configuration): config needs `type=submenu ref=<menu-id>` that can reference either another config menu or a named builtin.
15. **Image/thumbnail row template** for decoration sets (createDecorationItemTemplate) - cosmetic custom widget.
16. **Group headers are conditional and de-duplicated** (`removeLastRowIfGroup` removes empty trailing groups; 4021 ACCOUNTS group header only if either child will appear). Config engine should auto-drop empty groups instead of duplicating the child conditions.

## Distinct shell commands / scripts invoked in range
- `/usr/bin/getshaders` (`Utils::Platform::GetShOutput`, line ~4146 and 3745 for feat.preset=shaders): comma-separated shader names.
- `/usr/bin/getfilters` (line ~4182 and 3769): comma-separated video filter names.
- `batocera-resolution listModes` (via `ApiSystem::getVideoModes()`; preset videomodes at 3790 and createVideoResolutionModeOptionList at 4090; optional `--screen "<out>"`): `id:label` lines.
- `batocera-wine-runners` (via `ApiSystem::getCustomRunners()`, preset `runners`, 3816).
- Existence probes only (no execution): `/usr/bin/rocknix-resolution`, `/usr/bin/rocknix-systems`, `/usr/bin/7zr` (via isScriptingSupported).
- Env read: `DEVICE_HAS_DUAL_SCREEN`.
- ES event script hook: `Scripting::fireEvent("update-gamelists")` (runs user scripts from ES scripts dir).
- No `system(...)`/`executeScript` is run on change by any row in this range; all on-change work is `SystemConf`/`Settings` writes plus ES-internal reloads.
