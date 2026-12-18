#include "menus/MenuConfig.h"

#include "menus/MenuCondition.h"
#include "Log.h"
#include "Paths.h"
#include "utils/FileSystemUtil.h"
#include "utils/StringUtil.h"

#include <pugixml/src/pugixml.hpp>

#include <algorithm>
#include <set>

namespace menus
{
	namespace
	{
		const std::set<std::string> ROW_TYPES = { "group", "submenu", "switch", "list", "slider", "text", "action", "info", "builtin" };

		const std::set<std::string> COMMON_ATTRS = { "id", "label", "description", "if", "icon", "before", "after" };
		const std::set<std::string> APPLY_ATTRS = { "apply", "confirm", "show-output", "message", "save-first", "reboot", "reboot-message", "hook" };
		const std::set<std::string> VALUE_ATTRS = { "key", "store", "get", "default", "default-get", "when", "reload" };

		std::set<std::string> knownAttributes(const std::string& type)
		{
			std::set<std::string> attrs;
			auto add = [&attrs](const std::set<std::string>& more) { attrs.insert(more.cbegin(), more.cend()); };

			if (type == "menu") { add({ "id", "title" }); add(APPLY_ATTRS); return attrs; }
			if (type == "remove") { add({ "id" }); return attrs; }
			if (type == "option") { add({ "value", "label", "description" }); return attrs; }

			add(COMMON_ATTRS);

			if (type == "group") add(APPLY_ATTRS);
			else if (type == "submenu") add({ "menu", "title" });
			else if (type == "action") add({ "run", "arrow", "confirm", "show-output", "message", "reboot", "reboot-message", "hook" });
			else if (type == "info") add({ "key", "store", "get", "default" });
			else if (type == "builtin") add({ "name" });
			else if (type == "switch" || type == "list" || type == "slider" || type == "text")
			{
				add(VALUE_ATTRS);
				add(APPLY_ATTRS);

				if (type == "switch") add({ "on", "off", "apply-on", "apply-off" });
				if (type == "list") add({ "options", "keep-current", "title", "min-options" });
				if (type == "slider") add({ "min", "max", "step", "unit", "scale" });
				if (type == "text") add({ "password" });
			}

			return attrs;
		}

		int lineOf(const std::string& buffer, ptrdiff_t offset)
		{
			if (offset < 0)
				return 0;

			size_t end = std::min((size_t)offset, buffer.size());
			return 1 + (int)std::count(buffer.cbegin(), buffer.cbegin() + end, '\n');
		}

		bool findEntry(const NodePtr& parent, const std::string& id, NodePtr& outParent, size_t& outIndex)
		{
			if (id.empty())
				return false;

			for (size_t i = 0; i < parent->children.size(); i++)
			{
				auto& child = parent->children[i];
				if (child->type == "option")
					continue;

				if (child->id() == id)
				{
					outParent = parent;
					outIndex = i;
					return true;
				}

				if (findEntry(child, id, outParent, outIndex))
					return true;
			}

			return false;
		}

		void collectIds(const NodePtr& node, std::map<std::string, std::vector<std::string>>& ids)
		{
			if (!node->id().empty() && node->type != "option")
				ids[node->id()].push_back(node->where());

			for (auto& child : node->children)
				collectIds(child, ids);
		}

		void dumpNode(const NodePtr& node, std::ostream& out, int depth)
		{
			out << std::string(depth * 2, ' ') << node->type;

			if (!node->id().empty() && node->type != "menu")
				out << " #" << node->id();

			if (node->type == "menu")
				out << " " << node->id() << (node->has("title") ? "  \"" + node->attr("title") + "\"" : "");
			else if (node->type == "option")
				out << " " << node->attr("value") << (node->has("label") ? "  \"" + node->attr("label") + "\"" : "");
			else if (node->has("label"))
				out << "  \"" << node->attr("label") << "\"";

			static const std::vector<std::string> shown = { "menu", "name", "key", "get", "options", "run", "apply", "apply-on", "apply-off", "icon", "when", "reload", "if" };
			for (auto& name : shown)
			{
				if (node->type == "menu" && name == "menu")
					continue;

				if (node->has(name))
					out << "  " << name << "=" << node->attr(name);
			}

			out << "\n";

			for (auto& child : node->children)
				dumpNode(child, out, depth + 1);
		}
	}

	std::string Node::attr(const std::string& name, const std::string& defaultValue) const
	{
		auto it = attrs.find(name);
		return it == attrs.cend() ? defaultValue : it->second;
	}

	std::string Node::where() const
	{
		return file + ":" + std::to_string(line);
	}

	MenuConfig& MenuConfig::getInstance()
	{
		static MenuConfig instance;
		static bool loaded = false;
		if (!loaded)
		{
			loaded = true;
			instance.loadPaths(getDefaultPaths());

			for (auto& d : instance.mDiagnostics)
			{
				if (d.level == Diagnostic::ERROR)
					LOG(LogError) << "Menus: " << d.where << ": " << d.message;
				else
					LOG(LogWarning) << "Menus: " << d.where << ": " << d.message;
			}

			LOG(LogInfo) << "Menus: " << instance.mLoadedFiles.size() << " file(s), " << instance.mMenus.size() << " menu(s) loaded";

			if (instance.mLoadedFiles.empty())
			{
				std::string where;
				for (auto& path : getDefaultPaths())
					where += (where.empty() ? "" : ", ") + path;

				LOG(LogError) << "Menus: no menu files found in " << where << ". Menus that exist only as config are missing.";
			}
		}

		return instance;
	}

	std::vector<std::string> MenuConfig::getDefaultPaths()
	{
		std::vector<std::string> paths;
		std::set<std::string> seen;

		auto add = [&](const std::string& path)
		{
			std::string key = Utils::FileSystem::getGenericPath(path);
			if (seen.insert(key).second)
				paths.push_back(path);
		};

#if !defined(WIN32)
		add("/usr/share/emulationstation/menus.d");
#endif
		add(Paths::getEmulationStationPath() + "/menus.d");
		add(Paths::getExePath() + "/menus.d");
		add(Paths::getUserEmulationStationPath() + "/menus.d");
		return paths;
	}

	int MenuConfig::checkAndDump(const std::vector<std::string>& paths, std::ostream& out)
	{
		MenuConfig config;
		auto toLoad = paths.empty() ? getDefaultPaths() : paths;

		out << "Menu paths:\n";
		for (auto& path : toLoad)
			out << "  " << path << (Utils::FileSystem::exists(path) ? "" : "  (missing)") << "\n";

		config.loadPaths(toLoad);

		out << "Files loaded:\n";
		for (auto& file : config.mLoadedFiles)
			out << "  " << file << "\n";

		// Ids are global: report duplicates across menus.
		std::map<std::string, std::vector<std::string>> ids;
		for (auto& id : config.mMenuOrder)
			for (auto& child : config.mMenus[id]->children)
				collectIds(child, ids);

		for (auto& it : ids)
			if (it.second.size() > 1)
				config.warn(it.second[1], "id '" + it.first + "' is used more than once (first at " + it.second[0] + ")");

		int warnings = 0;
		for (auto& d : config.mDiagnostics)
		{
			out << (d.level == Diagnostic::ERROR ? "error: " : "warning: ") << d.where << ": " << d.message << "\n";
			if (d.level == Diagnostic::WARNING)
				warnings++;
		}

		out << "\n";
		config.dump(out);

		int errors = config.getErrorCount();
		out << "\n" << errors << " error(s), " << warnings << " warning(s)\n";
		return errors > 0 ? 1 : 0;
	}

	void MenuConfig::clear()
	{
		mMenus.clear();
		mMenuOrder.clear();
		mDiagnostics.clear();
		mLoadedFiles.clear();
	}

	void MenuConfig::loadPaths(const std::vector<std::string>& paths)
	{
		for (auto& path : paths)
		{
			if (Utils::FileSystem::isDirectory(path))
			{
				std::vector<std::string> files;
				for (auto& file : Utils::FileSystem::getDirContent(path))
					if (Utils::String::toLower(Utils::FileSystem::getExtension(file)) == ".xml" && Utils::FileSystem::isRegularFile(file))
						files.push_back(file);

				std::sort(files.begin(), files.end(), [](const std::string& a, const std::string& b)
				{
					return Utils::FileSystem::getFileName(a) < Utils::FileSystem::getFileName(b);
				});

				for (auto& file : files)
					loadFile(file);
			}
			else if (Utils::FileSystem::isRegularFile(path))
				loadFile(path);
		}
	}

	bool MenuConfig::loadFile(const std::string& path)
	{
		std::string buffer = Utils::FileSystem::readAllText(path);

		pugi::xml_document doc;
		pugi::xml_parse_result result = doc.load_buffer(buffer.data(), buffer.size());
		if (!result)
		{
			error(path + ":" + std::to_string(lineOf(buffer, result.offset)), std::string("XML error: ") + result.description() + ". File skipped.");
			return false;
		}

		mLoadedFiles.push_back(path);

		pugi::xml_node root = doc.document_element();
		std::string rootName = root.name();

		std::vector<pugi::xml_node> menuNodes;
		if (rootName == "menus")
		{
			for (pugi::xml_node child = root.first_child(); child; child = child.next_sibling())
			{
				if (child.type() != pugi::node_element)
					continue;

				std::string name = child.name();
				if (name == "menu")
					menuNodes.push_back(child);
				else if (name == "remove")
				{
					auto node = parseElement(&child, path, buffer, "menus");
					if (node != nullptr)
						removeGlobal(node);
				}
				else
					error(path + ":" + std::to_string(lineOf(buffer, child.offset_debug())), "<" + name + "> is not allowed directly in <menus>, skipped");
			}
		}
		else if (rootName == "menu")
			menuNodes.push_back(root);
		else
		{
			error(path + ":" + std::to_string(lineOf(buffer, root.offset_debug())), "root element must be <menus> or <menu>, not <" + rootName + ">. File skipped.");
			return false;
		}

		for (auto& menuNode : menuNodes)
		{
			auto menu = parseElement(&menuNode, path, buffer, "menus");
			if (menu != nullptr)
				mergeMenu(menu);
		}

		return true;
	}

	NodePtr MenuConfig::parseElement(void* xmlNode, const std::string& file, const std::string& buffer, const std::string& parentType)
	{
		pugi::xml_node& xml = *static_cast<pugi::xml_node*>(xmlNode);

		auto node = std::make_shared<Node>();
		node->type = xml.name();
		node->file = file;
		node->line = lineOf(buffer, xml.offset_debug());

		const std::string where = node->where();
		const std::string& type = node->type;

		for (pugi::xml_attribute a = xml.first_attribute(); a; a = a.next_attribute())
			node->attrs[a.name()] = a.value();

		auto known = knownAttributes(type);
		for (auto& it : node->attrs)
			if (known.count(it.first) == 0)
				warn(where, "<" + type + "> has unknown attribute '" + it.first + "' (ignored)");

		// Required attributes.
		auto require = [&](const std::string& name) -> bool
		{
			if (!node->attr(name).empty())
				return true;

			error(where, "<" + type + "> needs " + name + "=\"...\", skipped");
			return false;
		};

		if (type == "menu" && !require("id")) return nullptr;
		if (type == "remove" && !require("id")) return nullptr;
		if (type == "option" && !node->has("value")) { error(where, "<option> needs value=\"...\", skipped"); return nullptr; }
		if (type == "builtin" && !require("name")) return nullptr;
		if (type == "action" && (!require("label") || !require("run"))) return nullptr;
		if (type == "info" && !require("label")) return nullptr;
		if (node->isValueRow() && !require("label")) return nullptr;
		if (type == "slider" && (!require("min") || !require("max"))) return nullptr;

		if (node->isValueRow() && !node->has("key") && !node->has("get"))
			warn(where, "<" + type + "> has neither key nor get: its value is not stored and starts from default");

		// Enumerated attributes.
		auto checkEnum = [&](const std::string& name, const std::set<std::string>& values)
		{
			if (node->has(name) && values.count(node->attr(name)) == 0)
				warn(where, name + "=\"" + node->attr(name) + "\" is not one of the allowed values");
		};

		checkEnum("when", { "change", "close" });
		checkEnum("reboot", { "notice", "prompt" });
		checkEnum("store", { "system", "es" });
		checkEnum("reload", { "true", "false" });
		checkEnum("keep-current", { "true", "false" });
		checkEnum("password", { "true", "false" });
		checkEnum("show-output", { "true", "false" });
		checkEnum("save-first", { "true", "false" });
		checkEnum("arrow", { "true", "false" });

		if (node->has("if"))
		{
			std::string parseError;
			if (Condition::parse(node->attr("if"), parseError) == nullptr)
			{
				error(where, "bad if=\"" + node->attr("if") + "\": " + parseError + ". Skipped.");
				return nullptr;
			}
		}

		// Children.
		for (pugi::xml_node child = xml.first_child(); child; child = child.next_sibling())
		{
			if (child.type() != pugi::node_element)
				continue;

			std::string childType = child.name();
			std::string childWhere = file + ":" + std::to_string(lineOf(buffer, child.offset_debug()));

			bool allowed = false;
			if (type == "menu" || type == "group" || type == "submenu")
				allowed = ROW_TYPES.count(childType) > 0 || (type == "menu" && childType == "remove");
			else if (type == "list" || type == "info")
				allowed = childType == "option";

			if (!allowed)
			{
				if (ROW_TYPES.count(childType) == 0 && childType != "option" && childType != "remove")
					error(childWhere, "unknown element <" + childType + ">, skipped");
				else
					error(childWhere, "<" + childType + "> is not allowed inside <" + type + ">, skipped");
				continue;
			}

			auto parsed = parseElement(&child, file, buffer, type);
			if (parsed != nullptr)
				node->children.push_back(parsed);
		}

		if (type == "list" && node->children.empty() && !node->has("options"))
		{
			error(where, "<list> needs <option> children or options=\"command\", skipped");
			return nullptr;
		}

		if (type == "submenu" && node->children.empty() && !node->has("menu"))
		{
			error(where, "<submenu> needs menu=\"id\" or inline rows, skipped");
			return nullptr;
		}

		if (type == "submenu" && !node->has("label") && !node->has("menu"))
		{
			error(where, "<submenu> with inline rows needs a label, skipped");
			return nullptr;
		}

		return node;
	}

	void MenuConfig::mergeMenu(const NodePtr& incoming)
	{
		const std::string id = incoming->id();

		NodePtr target;
		auto it = mMenus.find(id);
		if (it == mMenus.cend())
		{
			target = std::make_shared<Node>();
			target->type = "menu";
			target->file = incoming->file;
			target->line = incoming->line;
			mMenus[id] = target;
			mMenuOrder.push_back(id);
		}
		else
			target = it->second;

		// A later file can override the menu's own attributes (title, apply...).
		for (auto& attr : incoming->attrs)
			target->attrs[attr.first] = attr.second;

		for (auto& child : incoming->children)
			mergeChild(target, child);
	}

	void MenuConfig::mergeChild(const NodePtr& target, const NodePtr& child)
	{
		if (child->type == "remove")
		{
			NodePtr parent;
			size_t index;
			if (findEntry(target, child->id(), parent, index))
				parent->children.erase(parent->children.begin() + index);
			else
				warn(child->where(), "nothing with id '" + child->id() + "' to remove in menu '" + target->id() + "'");

			return;
		}

		std::string before = child->attr("before");
		std::string after = child->attr("after");
		child->attrs.erase("before");
		child->attrs.erase("after");

		NodePtr oldParent;
		size_t oldIndex = 0;
		bool exists = findEntry(target, child->id(), oldParent, oldIndex);

		if (exists && before.empty() && after.empty())
		{
			oldParent->children[oldIndex] = child; // replace in place
			return;
		}

		if (exists)
			oldParent->children.erase(oldParent->children.begin() + oldIndex);

		const std::string& anchor = before.empty() ? after : before;
		if (!anchor.empty())
		{
			NodePtr anchorParent;
			size_t anchorIndex = 0;
			if (findEntry(target, anchor, anchorParent, anchorIndex))
			{
				anchorParent->children.insert(anchorParent->children.begin() + anchorIndex + (before.empty() ? 1 : 0), child);
				return;
			}

			warn(child->where(), "'" + anchor + "' not found in menu '" + target->id() + "', added at the end instead");
		}

		target->children.push_back(child);
	}

	void MenuConfig::removeGlobal(const NodePtr& removeNode)
	{
		const std::string id = removeNode->id();

		auto it = mMenus.find(id);
		if (it != mMenus.end())
		{
			mMenus.erase(it);
			mMenuOrder.erase(std::remove(mMenuOrder.begin(), mMenuOrder.end(), id), mMenuOrder.end());
			return;
		}

		for (auto& menuId : mMenuOrder)
		{
			NodePtr parent;
			size_t index;
			if (findEntry(mMenus[menuId], id, parent, index))
			{
				parent->children.erase(parent->children.begin() + index);
				return;
			}
		}

		warn(removeNode->where(), "nothing with id '" + id + "' to remove");
	}

	NodePtr MenuConfig::getMenu(const std::string& id) const
	{
		auto it = mMenus.find(id);
		return it == mMenus.cend() ? nullptr : it->second;
	}

	int MenuConfig::getErrorCount() const
	{
		return (int)std::count_if(mDiagnostics.cbegin(), mDiagnostics.cend(), [](const Diagnostic& d) { return d.level == Diagnostic::ERROR; });
	}

	void MenuConfig::dump(std::ostream& out) const
	{
		for (auto& id : mMenuOrder)
		{
			auto it = mMenus.find(id);
			if (it != mMenus.cend())
				dumpNode(it->second, out, 0);
		}
	}

	void MenuConfig::warn(const std::string& where, const std::string& message)
	{
		mDiagnostics.push_back({ Diagnostic::WARNING, where, message });
	}

	void MenuConfig::error(const std::string& where, const std::string& message)
	{
		mDiagnostics.push_back({ Diagnostic::ERROR, where, message });
	}
}
