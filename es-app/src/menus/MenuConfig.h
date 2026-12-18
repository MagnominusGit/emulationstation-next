#pragma once
#ifndef ES_APP_MENUS_MENU_CONFIG_H
#define ES_APP_MENUS_MENU_CONFIG_H

#include <map>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

// Config-driven menus: data model, loader and merger.
// See docs/menu-refactor/SPEC.md for the file format.

namespace menus
{
	struct Node;
	typedef std::shared_ptr<Node> NodePtr;

	struct Node
	{
		std::string type;                          // menu, group, submenu, switch, list, slider, text, action, info, builtin, option
		std::map<std::string, std::string> attrs;
		std::vector<NodePtr> children;
		std::string file;
		int line = 0;

		bool has(const std::string& name) const { return attrs.find(name) != attrs.cend(); }
		std::string attr(const std::string& name, const std::string& defaultValue = "") const;
		std::string id() const { return attr("id"); }
		std::string where() const;

		bool isValueRow() const { return type == "switch" || type == "list" || type == "slider" || type == "text"; }
		bool hasOwnApply() const { return has("apply") || has("apply-on") || has("apply-off"); }
	};

	struct Diagnostic
	{
		enum Level { WARNING, ERROR };

		Level level;
		std::string where;
		std::string message;
	};

	class MenuConfig
	{
	public:
		// Loads the default directories on first use.
		static MenuConfig& getInstance();

		// Distro dir, the dir next to the executable, then the user dir, without duplicates.
		static std::vector<std::string> getDefaultPaths();

		// Implements --check-menus: loads the paths (dirs or files), prints problems and the
		// resulting tree. Returns 0 if there were no errors, 1 otherwise.
		static int checkAndDump(const std::vector<std::string>& paths, std::ostream& out);

		void clear();

		// Each path is a directory (all *.xml files in it, sorted by name) or a single file.
		void loadPaths(const std::vector<std::string>& paths);
		bool loadFile(const std::string& path);

		NodePtr getMenu(const std::string& id) const;
		bool empty() const { return mMenus.empty(); }

		const std::vector<Diagnostic>& getDiagnostics() const { return mDiagnostics; }
		int getErrorCount() const;

		void dump(std::ostream& out) const;

	private:
		NodePtr parseElement(void* xmlNode, const std::string& file, const std::string& buffer, const std::string& parentType);
		void mergeMenu(const NodePtr& incoming);
		void mergeChild(const NodePtr& target, const NodePtr& child);
		void removeGlobal(const NodePtr& removeNode);

		void warn(const std::string& where, const std::string& message);
		void error(const std::string& where, const std::string& message);

		std::map<std::string, NodePtr> mMenus;
		std::vector<std::string> mMenuOrder;
		std::vector<Diagnostic> mDiagnostics;
		std::vector<std::string> mLoadedFiles;
	};
}

#endif // ES_APP_MENUS_MENU_CONFIG_H
