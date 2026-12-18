#pragma once
#ifndef ES_APP_MENUS_MENU_BUILTINS_H
#define ES_APP_MENUS_MENU_BUILTINS_H

#include <functional>
#include <string>
#include <vector>

class Window;
class MenuComponent;
class GuiSettings;

// Parts of the menus that stay in C++, looked up by name from config:
//  - openers:    screens opened by <submenu menu="name"> when no config menu has that id
//  - rows:       row inserters for <builtin name="name">
//  - predicates: if="builtin:name"
//  - hooks:      hook="name", run once when a menu closes

namespace menus
{
	struct Node;
	struct MenuScope;

	struct BuiltinRowContext
	{
		Window* window;
		MenuComponent* menu;
		const Node* node;                                               // the <builtin> element, for label/icon overrides
		std::function<void(const std::function<void()>&)> addSaveFunc; // nullptr in the main menu
		std::function<void()> close;                                    // saves and closes the menu; nullptr in the main menu
		std::function<void()> requestRebootNotice;                      // "REBOOT REQUIRED" once when the menu closes
		std::function<void(const std::string&)> requestHook;            // run a named hook once when the menu closes
		std::function<void()> requestRebuild;                           // rebuild the menu, keeping unsaved changes (e.g. after a new emulator)
		GuiSettings* settings = nullptr;                                // nullptr in the main menu
		const MenuScope* scope = nullptr;                               // what the menu is for (global, a system or a game)
		bool focus = false;                                             // put the cursor on this row (after a rebuild)
	};

	class MenuBuiltins
	{
	public:
		typedef std::function<void(Window*)> Opener;
		typedef std::function<void(Window*, const MenuScope&)> ScopedOpener;
		typedef std::function<std::string()> LabelFunc;
		typedef std::function<void(BuiltinRowContext&)> RowInserter;
		typedef std::function<bool()> Predicate;
		typedef std::function<void(Window*)> Hook;

		// `owner` lets an object (e.g. GuiMenu) drop its entries when it is destroyed.
		static void registerOpener(const std::string& name, const Opener& opener, const LabelFunc& defaultLabel = nullptr, void* owner = nullptr);
		// An opener that needs the scope of the menu it is opened from, e.g. to store per-system values.
		static void registerScopedOpener(const std::string& name, const ScopedOpener& opener, const LabelFunc& defaultLabel = nullptr, void* owner = nullptr);
		static void registerRows(const std::string& name, const RowInserter& inserter, void* owner = nullptr);
		static void registerPredicate(const std::string& name, const Predicate& predicate);
		static void registerHook(const std::string& name, const Hook& hook, void* owner = nullptr);
		static void unregisterOwner(void* owner);

		static bool hasOpener(const std::string& name);
		static bool open(const std::string& name, Window* window);
		static bool open(const std::string& name, Window* window, const MenuScope& scope);
		static std::string getDefaultLabel(const std::string& name);

		static bool insertRows(const std::string& name, BuiltinRowContext& context);
		static bool evalPredicate(const std::string& name, bool& known);
		static bool runHook(const std::string& name, Window* window);

		static std::vector<std::string> getNames();
	};
}

#endif // ES_APP_MENUS_MENU_BUILTINS_H
