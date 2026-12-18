#pragma once
#ifndef ES_APP_MENUS_MENU_SCOPE_H
#define ES_APP_MENUS_MENU_SCOPE_H

#include <string>

class SystemData;
class FileData;

namespace menus
{
	// What a menu is opened for: global settings, one system or one game. Scoped menus (the
	// per-system and per-game options) store their values under the scope's key prefix,
	// written {config} in keys and commands, and test the scope with feature:, system: etc.
	// Submenus inherit their parent's scope.
	struct MenuScope
	{
		std::string config = "global"; // key prefix: global, <system> or <system>["<game file>"]
		SystemData* system = nullptr;  // nullptr in the global scope
		FileData* game = nullptr;      // set in a game's scope

		// Replace the menu's own title, e.g. with the system's or game's name.
		std::string title;
		std::string subtitle;

		bool isGlobal() const { return system == nullptr; }

		// The emulator and core chosen for this system or game; empty means the system's default.
		std::string emulator() const;
		std::string core() const;

		// The value of {config}, {system}, {emulator} or {core}. Returns false for other names.
		bool lookup(const std::string& name, std::string& value) const;

		// Scope tests of the `if` language. `known` is false for a kind that isn't a scope test.
		//   feature:NAME         the current emulator/core supports this es_systems feature
		//   custom-feature:NAME  es_features.cfg defines this feature for the current emulator/core
		//   global-feature:NAME  es_features.cfg defines this global feature (replacing a built-in row)
		//   system:NAME          the scope's system is NAME
		bool test(const std::string& kind, const std::string& arg, bool& known) const;

		// The scope a submenu opens with: same keys and context, its own title.
		MenuScope forSubmenu() const;

		// Whether feature:NAME names a feature, for checking menu files.
		static bool isFeatureName(const std::string& name);

		static MenuScope forSystem(SystemData* system);
		static MenuScope forGame(FileData* game);
	};
}

#endif // ES_APP_MENUS_MENU_SCOPE_H
