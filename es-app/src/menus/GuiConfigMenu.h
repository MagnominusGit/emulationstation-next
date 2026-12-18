#pragma once
#ifndef ES_APP_MENUS_GUI_CONFIG_MENU_H
#define ES_APP_MENUS_GUI_CONFIG_MENU_H

#include "guis/GuiSettings.h"
#include "menus/MenuConfig.h"
#include "menus/MenuScope.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

class MenuComponent;
class Window;

namespace menus
{
	// A value the user changed but that hasn't been applied yet. Kept across a menu rebuild (reload="true").
	struct CarriedValue
	{
		std::string loaded;  // value when the menu first opened
		std::string current; // value now
	};

	// Fills a MenuComponent from a <menu> node. Used by GuiConfigMenu, and by GuiMenu for the main menu
	// (where `settings` is nullptr and value rows aren't allowed).
	class MenuBuilder
	{
	public:
		// `scope` must outlive the builder; nullptr means the global scope.
		MenuBuilder(Window* window, MenuComponent* menu, GuiSettings* settings, const MenuScope* scope = nullptr);
		~MenuBuilder();

		void build(const NodePtr& menuNode, const std::map<std::string, CarriedValue>& carry = {}, const std::string& focusId = "");

		// Applies and stores everything changed since the menu opened. Called when the menu closes.
		void applyOnClose();

		// Shows the reboot notice and runs the hooks collected so far.
		void finalize();

		std::map<std::string, CarriedValue> getPendingValues() const;

		// Keeps a reboot notice and hooks from immediately-applied changes across a rebuild.
		void takeNotices(MenuBuilder& other);

		int getRowCount() const { return mRowCount; }

		// Called (later, on the UI thread) when a reload="true" entry changed.
		std::function<void(const std::map<std::string, CarriedValue>& carry, const std::string& focusId)> onReload;

	private:
		struct Entry;
		struct ApplyGroup;
		struct ApplyPlan;

		void addChildren(const NodePtr& parent, ApplyGroup* group);
		void addRow(const NodePtr& node, ApplyGroup* group);
		void addValueRow(const NodePtr& node, ApplyGroup* group);
		void flushHeaders();

		bool isVisible(const NodePtr& node);
		bool isImmediate(const Entry* entry) const;
		std::string loadValue(const NodePtr& node, Entry* self);
		bool lookup(const std::string& name, Entry* self, std::string& value);
		std::string keyOf(const NodePtr& node) const; // the key with {config} etc. filled in

		void onEntryChanged(Entry* entry);
		void requestReload(Entry* entry);
		void confirmLater(const std::string& text, const ApplyPlan& plan);
		void openSubmenu(const NodePtr& node);
		void runAction(const NodePtr& node);

		ApplyPlan makePlan(const NodePtr& node, Entry* self, const std::vector<Entry*>& stored);
		static bool execute(Window* window, const ApplyPlan& plan, bool* rebootNotice, std::set<std::string>* hooks);
		static void writeStores(const ApplyPlan& plan);
		static ApplyPlan currentValues(const ApplyPlan& plan);

		Window* mWindow;
		MenuComponent* mMenu;
		GuiSettings* mSettings;
		MenuScope mScope;
		NodePtr mMenuNode;

		std::vector<std::unique_ptr<Entry>> mEntries;
		std::vector<std::unique_ptr<ApplyGroup>> mGroups;
		std::map<std::string, Entry*> mById;
		std::set<std::string> mDeclaredIds;
		std::map<std::string, CarriedValue> mCarry;
		std::string mFocusId;

		std::vector<std::string> mPendingHeaders;
		int mSuppressCallbacks;
		int mGeneratedIds;
		int mRowCount;

		bool mRebootNotice;
		std::set<std::string> mHooks;
	};

	// A settings screen built from a config <menu> (or an inline <submenu>).
	class GuiConfigMenu : public GuiSettings
	{
	public:
		// Opens the config menu with this id. Returns false if there is none.
		static bool open(Window* window, const std::string& menuId, const MenuScope& scope = MenuScope());
		static void open(Window* window, const NodePtr& menuNode, const MenuScope& scope = MenuScope());

		GuiConfigMenu(Window* window, const NodePtr& menuNode, const MenuScope& scope);
		~GuiConfigMenu();

	private:
		void rebuild(const std::map<std::string, CarriedValue>& carry, const std::string& focusId);
		void setupBuilder();

		NodePtr mMenuNode;
		MenuScope mScope;
		std::unique_ptr<MenuBuilder> mBuilder;
		std::shared_ptr<bool> mAlive;
	};
}

#endif // ES_APP_MENUS_GUI_CONFIG_MENU_H
