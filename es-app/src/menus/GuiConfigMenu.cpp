#include "menus/GuiConfigMenu.h"

#include "menus/MenuBuiltins.h"
#include "menus/MenuCommand.h"
#include "menus/MenuCondition.h"

#include "components/MenuComponent.h"
#include "components/OptionListComponent.h"
#include "components/SliderComponent.h"
#include "components/SwitchComponent.h"
#include "components/TextComponent.h"
#include "guis/GuiMsgBox.h"
#include "LocaleES.h"
#include "Log.h"
#include "Settings.h"
#include "SystemConf.h"
#include "ThemeData.h"
#include "Window.h"
#include "utils/Platform.h"
#include "utils/StringUtil.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace menus
{
	namespace
	{
		// Labels in menu files are gettext msgids, so existing translations apply.
		std::string tr(const std::string& text)
		{
			if (text.empty())
				return text;

			return _(text.c_str());
		}

		std::string trim(const std::string& s)
		{
			size_t start = s.find_first_not_of(" \t\r\n");
			if (start == std::string::npos)
				return "";

			size_t end = s.find_last_not_of(" \t\r\n");
			return s.substr(start, end - start + 1);
		}

		bool isInteger(float v)
		{
			return std::fabs(v - std::round(v)) < 0.0001f;
		}

		float toFloat(const std::string& s, float fallback)
		{
			if (s.empty())
				return fallback;

			char* end = nullptr;
			float v = std::strtof(s.c_str(), &end);
			return end == s.c_str() ? fallback : v;
		}

		std::string formatNumber(float v, bool integral)
		{
			if (integral)
				return std::to_string((long long)std::llround(v));

			std::ostringstream out;
			out << v;
			return out.str();
		}

		std::string readKey(const std::string& key, bool es)
		{
			if (key.empty())
				return "";

			if (!es)
				return SystemConf::getInstance()->get(key);

			auto settings = Settings::getInstance();
			switch (settings->getSettingType(key))
			{
			case SettingType::Bool: return settings->getBool(key) ? "1" : "0";
			case SettingType::Int: return std::to_string(settings->getInt(key));
			case SettingType::Float: { std::ostringstream out; out << settings->getFloat(key); return out.str(); }
			default: return settings->getString(key);
			}
		}

		void collectIds(const NodePtr& node, std::set<std::string>& ids)
		{
			for (auto& child : node->children)
			{
				if (child->type == "option")
					continue;

				if (!child->id().empty())
					ids.insert(child->id());

				// Inline submenus are separate screens.
				if (child->type == "group")
					collectIds(child, ids);
			}
		}
	}

	struct MenuBuilder::Entry
	{
		NodePtr node;
		std::string id;
		std::string loaded; // UI value when the menu opened, for change detection
		std::function<std::string()> read;
		std::function<void(const std::string&)> write; // sets the UI without side effects
		ApplyGroup* group = nullptr;
		bool isSwitch = false;
		std::string onValue = "1";
		std::string offValue = "0";
	};

	struct MenuBuilder::ApplyGroup
	{
		NodePtr node;
		std::vector<Entry*> members;
	};

	// Everything needed to apply one change, copied out so it can outlive the menu (deferred confirmations).
	struct MenuBuilder::ApplyPlan
	{
		struct Store
		{
			std::string key;
			bool es = false;
			std::string value;
			bool boolValue = false;
		};

		std::string label;
		std::string command;
		std::string failureMessage;
		bool showOutput = false;
		bool saveFirst = false; // store and write to disk before the command, for commands that read the setting
		std::string message;    // shown after success
		std::string reboot;
		std::string rebootMessage;
		std::string hook;
		std::vector<Store> stores;
	};

	MenuBuilder::MenuBuilder(Window* window, MenuComponent* menu, GuiSettings* settings, const MenuScope* scope)
		: mWindow(window), mMenu(menu), mSettings(settings), mSuppressCallbacks(0), mGeneratedIds(0), mRowCount(0), mRebootNotice(false)
	{
		if (scope != nullptr)
			mScope = *scope;
	}

	MenuBuilder::~MenuBuilder()
	{
	}

	void MenuBuilder::build(const NodePtr& menuNode, const std::map<std::string, CarriedValue>& carry, const std::string& focusId)
	{
		mMenuNode = menuNode;
		mCarry = carry;
		mFocusId = focusId;

		mDeclaredIds.clear();
		collectIds(menuNode, mDeclaredIds);

		ApplyGroup* top = nullptr;
		if (menuNode->has("apply"))
		{
			mGroups.push_back(std::unique_ptr<ApplyGroup>(new ApplyGroup()));
			mGroups.back()->node = menuNode;
			top = mGroups.back().get();
		}

		addChildren(menuNode, top);
		mPendingHeaders.clear();
	}

	void MenuBuilder::addChildren(const NodePtr& parent, ApplyGroup* group)
	{
		for (auto& child : parent->children)
		{
			if (child->type == "option" || child->type == "remove")
				continue;

			if (!isVisible(child))
				continue;

			if (child->type != "group")
			{
				addRow(child, group);
				continue;
			}

			ApplyGroup* childGroup = group;
			if (child->has("apply"))
			{
				mGroups.push_back(std::unique_ptr<ApplyGroup>(new ApplyGroup()));
				mGroups.back()->node = child;
				childGroup = mGroups.back().get();
			}

			// The header is only added once a visible row follows it, so empty groups vanish.
			size_t headerCount = mPendingHeaders.size();
			bool hasHeader = !child->attr("label").empty();
			if (hasHeader)
				mPendingHeaders.push_back(tr(child->attr("label")));

			addChildren(child, childGroup);

			if (hasHeader && mPendingHeaders.size() > headerCount)
				mPendingHeaders.resize(headerCount);
		}
	}

	void MenuBuilder::flushHeaders()
	{
		for (auto& header : mPendingHeaders)
			mMenu->addGroup(header);

		mPendingHeaders.clear();
	}

	void MenuBuilder::addRow(const NodePtr& node, ApplyGroup* group)
	{
		const std::string& type = node->type;
		const bool focus = !mFocusId.empty() && node->id() == mFocusId;
		auto theme = ThemeData::getMenuTheme();

		if (type == "submenu")
		{
			std::string label = tr(node->attr("label"));
			if (label.empty())
				label = MenuBuiltins::getDefaultLabel(node->attr("menu"));
			if (label.empty())
				label = node->attr("menu");

			flushHeaders();
			auto open = [this, node] { openSubmenu(node); };
			if (node->has("description"))
				mMenu->addWithDescription(label, tr(node->attr("description")), nullptr, open, node->attr("icon"), focus);
			else
				mMenu->addEntry(label, true, open, node->attr("icon"), focus);
			mRowCount++;
			return;
		}

		if (type == "action")
		{
			flushHeaders();
			// Like GuiSettings: a described row that runs something has a one-line description.
			auto run = [this, node] { runAction(node); };
			if (node->has("description"))
				mMenu->addWithDescription(tr(node->attr("label")), tr(node->attr("description")), nullptr, run, node->attr("icon"), focus);
			else
				mMenu->addEntry(tr(node->attr("label")), node->attr("arrow") != "false", run, node->attr("icon"), focus);
			mRowCount++;
			return;
		}

		if (type == "builtin")
		{
			flushHeaders();

			BuiltinRowContext context;
			context.window = mWindow;
			context.menu = mMenu;
			context.node = node.get();
			if (mSettings != nullptr)
			{
				GuiSettings* settings = mSettings;
				context.addSaveFunc = [settings](const std::function<void()>& func) { settings->addSaveFunc(func); };
				context.close = [settings] { settings->close(); };
				context.requestRebootNotice = [this] { mRebootNotice = true; };
				context.requestHook = [this](const std::string& name) { mHooks.insert(name); };
				context.settings = settings;

				std::string focusId = node->id();
				context.requestRebuild = [this, focusId]
				{
					if (onReload != nullptr)
					{
						auto callback = onReload;
						callback(getPendingValues(), focusId);
					}
				};
			}
			context.scope = &mScope;
			context.focus = focus;

			if (MenuBuiltins::insertRows(node->attr("name"), context))
				mRowCount++;
			else
				LOG(LogWarning) << "Menus: " << node->where() << ": no builtin rows named '" << node->attr("name") << "'";

			return;
		}

		if (type == "info")
		{
			// <option> children show a label for the value, e.g. CONNECTED for 1.
			std::string value = loadValue(node, nullptr);
			for (auto& child : node->children)
				if (child->type == "option" && child->attr("value") == value && child->has("label"))
					value = tr(child->attr("label"));

			auto text = std::make_shared<TextComponent>(mWindow, value, theme->Text.font, theme->Text.color, ALIGN_RIGHT);

			flushHeaders();
			if (node->has("description"))
				mMenu->addWithDescription(tr(node->attr("label")), tr(node->attr("description")), text, nullptr, "", focus, true);
			else
				mMenu->addWithLabel(tr(node->attr("label")), text, nullptr, "", focus);

			mRowCount++;
			return;
		}

		if (node->isValueRow())
			addValueRow(node, group);
	}

	void MenuBuilder::addValueRow(const NodePtr& node, ApplyGroup* group)
	{
		if (mSettings == nullptr)
		{
			LOG(LogWarning) << "Menus: " << node->where() << ": <" << node->type << "> rows aren't supported in this menu, skipped";
			return;
		}

		auto owned = std::unique_ptr<Entry>(new Entry());
		Entry* e = owned.get();
		e->node = node;
		e->group = group;
		e->id = node->id().empty() ? "#" + std::to_string(++mGeneratedIds) : node->id();

		auto carried = mCarry.find(e->id);
		const bool hasCarry = carried != mCarry.cend();
		const std::string raw = hasCarry ? carried->second.current : loadValue(node, nullptr);
		const std::string label = tr(node->attr("label"));
		const bool focus = !mFocusId.empty() && node->id() == mFocusId;

		std::shared_ptr<GuiComponent> component;

		if (node->type == "switch")
		{
			e->isSwitch = true;
			e->onValue = node->attr("on", "1");
			e->offValue = node->attr("off", "0");

			auto sw = std::make_shared<SwitchComponent>(mWindow);
			sw->setState(raw == e->onValue || (e->onValue == "1" && isTruthy(raw)));

			e->read = [sw, e] { return sw->getState() ? e->onValue : e->offValue; };
			e->write = [this, sw, e](const std::string& value)
			{
				mSuppressCallbacks++;
				sw->setState(value == e->onValue);
				mSuppressCallbacks--;
			};

			sw->setOnChangedCallback([this, e] { onEntryChanged(e); });
			component = sw;
		}
		else if (node->type == "list")
		{
			// `title` is the picker's title when it differs from the row label.
			auto list = std::make_shared<OptionListComponent<std::string>>(mWindow, node->has("title") ? tr(node->attr("title")) : label, false);
			struct Option
			{
				std::string value;
				std::string label;
				std::string description; // shown under the option in the picker
			};
			auto options = std::make_shared<std::vector<Option>>();

			for (auto& child : node->children)
				if (child->type == "option")
					options->push_back({ child->attr("value"), child->has("label") ? tr(child->attr("label")) : child->attr("value"), tr(child->attr("description")) });

			if (node->has("options"))
			{
				auto command = substitute(node->attr("options"), [this](const std::string& name, std::string& value) { return lookup(name, nullptr, value); });
				for (auto& option : parseOptions(runCommand(command).output))
					options->push_back({ option.first, option.second, "" });
			}

			// Rows like DISPLAY MODE only make sense with a choice to make.
			if (node->has("min-options") && (int)options->size() < std::atoi(node->attr("min-options").c_str()))
				return;

			auto isOption = [options](const std::string& value)
			{
				return std::any_of(options->cbegin(), options->cend(), [&value](const Option& o) { return o.value == value; });
			};

			// A value that isn't among the options is kept (keep-current), or replaced by
			// `default` if that is an option, or else by the first option.
			std::string selected = raw;
			if (!isOption(raw))
			{
				if (node->attr("keep-current") == "true" && !raw.empty())
					options->push_back({ raw, raw, "" });
				else if (node->has("default") && isOption(node->attr("default")))
					selected = node->attr("default");
			}

			if (options->empty())
				options->push_back({ raw, raw, "" }); // an empty list can't be read

			auto fill = [list, options](const std::string& selected)
			{
				list->clear();

				bool any = false;
				for (auto& option : *options)
				{
					bool select = !any && option.value == selected;
					any = any || select;
					if (option.description.empty())
						list->add(option.label, option.value, select, false);
					else
						list->addEx(option.label, option.description, option.value, select, false, false);
				}

				if (any)
					list->invalidate();
				else
					list->selectFirstItem();
			};

			fill(selected);

			e->read = [list] { return list->getSelected(); };
			e->write = [this, fill](const std::string& value)
			{
				mSuppressCallbacks++;
				fill(value);
				mSuppressCallbacks--;
			};

			list->setSelectedChangedCallback([this, e](const std::string&) { onEntryChanged(e); });
			component = list;
		}
		else if (node->type == "slider")
		{
			float min = toFloat(node->attr("min"), 0);
			float max = toFloat(node->attr("max"), 100);
			float step = toFloat(node->attr("step"), 1);
			float scale = toFloat(node->attr("scale"), 1);
			if (scale == 0)
				scale = 1;

			bool integral = isInteger(min) && isInteger(max) && isInteger(step) && isInteger(scale);

			auto slider = std::make_shared<SliderComponent>(mWindow, min, max, step, tr(node->attr("unit")));
			slider->setValue(toFloat(raw, min * scale) / scale);

			e->read = [slider, scale, integral] { return formatNumber(slider->getValue() * scale, integral); };
			e->write = [this, slider, scale](const std::string& value)
			{
				mSuppressCallbacks++;
				slider->setValue(toFloat(value, 0) / scale);
				mSuppressCallbacks--;
			};

			slider->setOnValueChanged([this, e](const float&) { onEntryChanged(e); });
			component = slider;
		}
		else if (node->type == "text")
		{
			auto value = std::make_shared<std::string>(raw);

			e->read = [value] { return *value; };
			e->write = [value](const std::string& newValue) { *value = newValue; };

			flushHeaders();
			mSettings->addInputTextRow(label, raw, node->attr("password") == "true", nullptr, [this, e, value](const std::string& newValue)
			{
				*value = newValue;
				onEntryChanged(e);
			});
		}

		e->loaded = hasCarry ? carried->second.loaded : e->read();

		if (component != nullptr)
		{
			flushHeaders();
			if (node->has("description"))
				mMenu->addWithDescription(label, tr(node->attr("description")), component, nullptr, "", focus, true); // wraps, as GuiSettings does
			else
				mMenu->addWithLabel(label, component, nullptr, "", focus);
		}

		mById[e->id] = e;
		if (group != nullptr)
			group->members.push_back(e);

		mEntries.push_back(std::move(owned));
		mRowCount++;
	}

	bool MenuBuilder::isVisible(const NodePtr& node)
	{
		if (!node->has("if"))
			return true;

		ConditionContext context;
		context.valueOf = [this](const std::string& id, std::string& value, bool& truthy)
		{
			auto it = mById.find(id);
			if (it == mById.cend() || it->second->read == nullptr)
				return false;

			value = it->second->read();
			if (it->second->isSwitch)
				truthy = value == it->second->onValue;
			else
			{
				std::string lower = Utils::String::toLower(trim(value));
				truthy = !lower.empty() && lower != "0" && lower != "false" && lower != "off" && lower != "no";
			}

			return true;
		};

		context.scopeTest = [this, node](const std::string& kind, const std::string& arg)
		{
			bool known = false;
			bool result = mScope.test(kind, arg, known);
			if (!known)
				LOG(LogWarning) << "Menus: " << node->where() << ": unknown test " << kind << ":" << arg;

			return result;
		};

		return evaluateCondition(node->attr("if"), context);
	}

	bool MenuBuilder::isImmediate(const Entry* entry) const
	{
		const NodePtr& node = entry->node;
		return node->attr("when") == "change" || (node->attr("reload") == "true" && node->hasOwnApply());
	}

	std::string MenuBuilder::loadValue(const NodePtr& node, Entry* self)
	{
		std::string value;

		if (node->has("get"))
		{
			auto command = substitute(node->attr("get"), [this, self](const std::string& name, std::string& v) { return lookup(name, self, v); });
			value = firstLine(runCommand(command).output);
		}

		if (value.empty() && node->has("key"))
			value = readKey(keyOf(node), node->attr("store") == "es");

		if (value.empty() && node->has("default-get"))
		{
			auto command = substitute(node->attr("default-get"), [this, self](const std::string& name, std::string& v) { return lookup(name, self, v); });
			value = firstLine(runCommand(command).output);
		}

		if (value.empty())
			value = node->attr("default");

		return value;
	}

	bool MenuBuilder::lookup(const std::string& name, Entry* self, std::string& value)
	{
		if (name == "value" && self != nullptr && self->read != nullptr)
		{
			value = self->read();
			return true;
		}

		auto it = mById.find(name);
		if (it != mById.cend() && it->second->read != nullptr)
		{
			value = it->second->read();
			return true;
		}

		// Declared in this menu but hidden by its condition.
		if (mDeclaredIds.count(name))
		{
			value.clear();
			return true;
		}

		// {config}, {system}, {emulator}, {core}
		return mScope.lookup(name, value);
	}

	std::string MenuBuilder::keyOf(const NodePtr& node) const
	{
		std::string key = node->attr("key");
		if (key.find('{') == std::string::npos)
			return key;

		for (const char* name : { "config", "system", "emulator", "core" })
		{
			std::string value;
			mScope.lookup(name, value);
			key = Utils::String::replace(key, std::string("{") + name + "}", value);
		}

		return key;
	}

	void MenuBuilder::onEntryChanged(Entry* e)
	{
		if (mSuppressCallbacks > 0)
			return;

		const bool reload = e->node->attr("reload") == "true";

		if (!isImmediate(e))
		{
			// Applied when the menu closes. A reload keeps the pending value and rebuilds the menu.
			if (reload)
				requestReload(e);

			return;
		}

		const std::string previous = e->loaded;
		auto apply = [this, e, previous, reload]
		{
			ApplyPlan plan = makePlan(e->node, e, { e });
			if (execute(mWindow, plan, &mRebootNotice, &mHooks))
			{
				e->loaded = e->read();

				// A slider changes on every step: its value is written to disk when the menu closes.
				if (e->node->type != "slider")
				{
					SystemConf::getInstance()->saveSystemConf();
					Settings::getInstance()->saveFile();
				}
			}
			else
				e->write(previous);

			if (reload)
				requestReload(e);
		};

		if (e->node->has("confirm"))
			mWindow->pushGui(new GuiMsgBox(mWindow, tr(e->node->attr("confirm")), _("YES"), apply, _("NO"), [e, previous] { e->write(previous); }));
		else
			apply();
	}

	void MenuBuilder::requestReload(Entry* e)
	{
		if (onReload == nullptr)
			return;

		auto callback = onReload;
		callback(getPendingValues(), e->id);
	}

	MenuBuilder::ApplyPlan MenuBuilder::makePlan(const NodePtr& node, Entry* self, const std::vector<Entry*>& stored)
	{
		ApplyPlan plan;
		plan.label = tr(node->has("label") ? node->attr("label") : node->attr("title"));
		plan.failureMessage = _("COULD NOT APPLY THE SETTING");

		std::string command = node->attr("apply");
		if (self != nullptr && self->isSwitch)
		{
			bool on = self->read() == self->onValue;
			if (on && node->has("apply-on"))
				command = node->attr("apply-on");
			else if (!on && node->has("apply-off"))
				command = node->attr("apply-off");
		}

		if (!command.empty())
			plan.command = substitute(command, [this, self](const std::string& name, std::string& value) { return lookup(name, self, value); });

		plan.showOutput = node->attr("show-output") == "true";
		plan.saveFirst = node->attr("save-first") == "true";
		plan.message = tr(node->attr("message"));
		plan.reboot = node->attr("reboot");
		plan.rebootMessage = tr(node->attr("reboot-message"));
		plan.hook = node->attr("hook");

		for (Entry* entry : stored)
		{
			if (!entry->node->has("key"))
				continue;

			ApplyPlan::Store store;
			store.key = keyOf(entry->node);
			store.es = entry->node->attr("store") == "es";
			store.value = entry->read();
			store.boolValue = isTruthy(store.value); // on="0" off="1" stores an inverted bool
			plan.stores.push_back(store);
		}

		return plan;
	}

	void MenuBuilder::writeStores(const ApplyPlan& plan)
	{
		for (auto& store : plan.stores)
		{
			if (!store.es)
			{
				SystemConf::getInstance()->set(store.key, store.value);
				continue;
			}

			auto settings = Settings::getInstance();
			switch (settings->getSettingType(store.key))
			{
			case SettingType::Bool: settings->setBool(store.key, store.boolValue); break;
			case SettingType::Int: settings->setInt(store.key, std::atoi(store.value.c_str())); break;
			case SettingType::Float: settings->setFloat(store.key, (float)std::atof(store.value.c_str())); break;
			default: settings->setString(store.key, store.value); break;
			}
		}
	}

	// The values the stores would replace, to put back if a save-first command fails.
	MenuBuilder::ApplyPlan MenuBuilder::currentValues(const ApplyPlan& plan)
	{
		ApplyPlan previous;
		for (auto store : plan.stores)
		{
			if (!store.es)
				store.value = SystemConf::getInstance()->get(store.key);
			else
			{
				auto settings = Settings::getInstance();
				switch (settings->getSettingType(store.key))
				{
				case SettingType::Bool: store.boolValue = settings->getBool(store.key); break;
				case SettingType::Int: store.value = std::to_string(settings->getInt(store.key)); break;
				case SettingType::Float: store.value = std::to_string(settings->getFloat(store.key)); break;
				default: store.value = settings->getString(store.key); break;
				}
			}

			previous.stores.push_back(store);
		}

		return previous;
	}

	bool MenuBuilder::execute(Window* window, const ApplyPlan& plan, bool* rebootNotice, std::set<std::string>* hooks)
	{
		ApplyPlan previous;
		if (plan.saveFirst)
		{
			// The command reads the setting itself (e.g. a service restart), so it has to be on disk first.
			previous = currentValues(plan);
			writeStores(plan);
			SystemConf::getInstance()->saveSystemConf();
			Settings::getInstance()->saveFile();
		}

		CommandResult result;
		result.exitCode = 0;

		if (!plan.command.empty())
			result = runCommand(plan.command);

		const std::string output = trim(result.output);

		// With show-output, `message` introduces the output in the same box, which then shows
		// whenever there is output, success or not (the USB network address, a login URL).
		const bool messageIntroducesOutput = plan.showOutput && !plan.message.empty();
		const std::string outputText = messageIntroducesOutput ? plan.message + output : output;

		if (!result.ok())
		{
			LOG(LogError) << "Menus: '" << plan.command << "' failed with " << result.exitCode << ", value not stored";

			if (plan.saveFirst)
			{
				writeStores(previous);
				SystemConf::getInstance()->saveSystemConf();
				Settings::getInstance()->saveFile();
			}

			if (plan.showOutput && !output.empty())
				window->pushGui(new GuiMsgBox(window, outputText));
			else if (!plan.failureMessage.empty())
				window->displayNotificationMessage(plan.label.empty() ? plan.failureMessage : plan.failureMessage + ": " + plan.label);

			return false;
		}

		if (!plan.saveFirst)
			writeStores(plan);

		if (plan.showOutput && !output.empty())
			window->pushGui(new GuiMsgBox(window, outputText));

		if (!plan.message.empty() && !messageIntroducesOutput)
			window->pushGui(new GuiMsgBox(window, plan.message));

		if (plan.reboot == "notice")
		{
			if (rebootNotice != nullptr)
				*rebootNotice = true;
			else
				window->displayNotificationMessage(_U("  ") + _("REBOOT REQUIRED TO APPLY THE NEW CONFIGURATION"));
		}
		else if (plan.reboot == "prompt")
		{
			window->pushGui(new GuiMsgBox(window, plan.rebootMessage.empty() ? _("REBOOT REQUIRED TO APPLY THE NEW CONFIGURATION") : plan.rebootMessage,
				_("Reboot now"), [] { Utils::Platform::quitES(Utils::Platform::QuitMode::REBOOT); },
				_("later"), nullptr));
		}

		if (!plan.hook.empty())
		{
			if (hooks != nullptr)
				hooks->insert(plan.hook);
			else
				MenuBuiltins::runHook(plan.hook, window);
		}

		return true;
	}

	void MenuBuilder::confirmLater(const std::string& text, const ApplyPlan& plan)
	{
		// The menu is closing: the box must not refer back to it.
		Window* window = mWindow;
		window->pushGui(new GuiMsgBox(window, text, _("YES"), [window, plan]
		{
			if (execute(window, plan, nullptr, nullptr))
			{
				SystemConf::getInstance()->saveSystemConf();
				Settings::getInstance()->saveFile();
			}
		}, _("NO"), nullptr));
	}

	void MenuBuilder::applyOnClose()
	{
		std::vector<ApplyGroup*> dirtyGroups;

		for (auto& owned : mEntries)
		{
			Entry* e = owned.get();
			if (e->read == nullptr || isImmediate(e) || e->read() == e->loaded)
				continue;

			if (e->node->hasOwnApply() || e->group == nullptr)
			{
				ApplyPlan plan = makePlan(e->node, e, { e });
				if (e->node->has("confirm"))
					confirmLater(tr(e->node->attr("confirm")), plan);
				else
					execute(mWindow, plan, &mRebootNotice, &mHooks);
			}

			if (e->group != nullptr && std::find(dirtyGroups.cbegin(), dirtyGroups.cend(), e->group) == dirtyGroups.cend())
				dirtyGroups.push_back(e->group);
		}

		for (ApplyGroup* group : dirtyGroups)
		{
			// The group's command applied every member's value, so all of them are stored
			// (rows with their own apply store themselves).
			std::vector<Entry*> stored;
			for (Entry* member : group->members)
				if (!isImmediate(member) && !member->node->hasOwnApply())
					stored.push_back(member);

			ApplyPlan plan = makePlan(group->node, nullptr, stored);
			if (group->node->has("confirm"))
				confirmLater(tr(group->node->attr("confirm")), plan);
			else
				execute(mWindow, plan, &mRebootNotice, &mHooks);
		}
	}

	void MenuBuilder::finalize()
	{
		if (mRebootNotice)
			mWindow->displayNotificationMessage(_U("  ") + _("REBOOT REQUIRED TO APPLY THE NEW CONFIGURATION"));

		for (auto& hook : mHooks)
			MenuBuiltins::runHook(hook, mWindow);

		mRebootNotice = false;
		mHooks.clear();
	}

	std::map<std::string, CarriedValue> MenuBuilder::getPendingValues() const
	{
		std::map<std::string, CarriedValue> pending;
		for (auto& owned : mEntries)
		{
			if (owned->read == nullptr)
				continue;

			std::string current = owned->read();
			if (current != owned->loaded)
				pending[owned->id] = { owned->loaded, current };
		}

		return pending;
	}

	void MenuBuilder::takeNotices(MenuBuilder& other)
	{
		mRebootNotice = mRebootNotice || other.mRebootNotice;
		mHooks.insert(other.mHooks.cbegin(), other.mHooks.cend());
	}

	void MenuBuilder::openSubmenu(const NodePtr& node)
	{
		MenuScope scope = mScope.forSubmenu();

		if (!node->children.empty())
		{
			GuiConfigMenu::open(mWindow, node, scope);
			return;
		}

		const std::string target = node->attr("menu");
		if (GuiConfigMenu::open(mWindow, target, scope))
			return;

		if (MenuBuiltins::open(target, mWindow, scope))
			return;

		LOG(LogError) << "Menus: " << node->where() << ": no menu or builtin named '" << target << "'";
	}

	void MenuBuilder::runAction(const NodePtr& node)
	{
		ApplyPlan plan;
		plan.label = tr(node->attr("label"));
		plan.command = substitute(node->attr("run"), [this](const std::string& name, std::string& value) { return lookup(name, nullptr, value); });
		plan.failureMessage = _("COMMAND FAILED");
		plan.showOutput = node->attr("show-output") == "true";
		plan.message = tr(node->attr("message"));
		plan.reboot = node->attr("reboot");
		plan.rebootMessage = tr(node->attr("reboot-message"));
		plan.hook = node->attr("hook");

		Window* window = mWindow;
		auto run = [window, plan] { execute(window, plan, nullptr, nullptr); };

		if (node->has("confirm"))
			window->pushGui(new GuiMsgBox(window, tr(node->attr("confirm")), _("YES"), run, _("NO"), nullptr));
		else
			run();
	}

	// GuiConfigMenu

	namespace
	{
		std::string titleOf(const NodePtr& node)
		{
			return tr(node->has("title") ? node->attr("title") : node->attr("label"));
		}
	}

	bool GuiConfigMenu::open(Window* window, const std::string& menuId, const MenuScope& scope)
	{
		if (menuId.empty())
			return false;

		auto node = MenuConfig::getInstance().getMenu(menuId);
		if (node == nullptr)
			return false;

		open(window, node, scope);
		return true;
	}

	void GuiConfigMenu::open(Window* window, const NodePtr& menuNode, const MenuScope& scope)
	{
		window->pushGui(new GuiConfigMenu(window, menuNode, scope));
	}

	GuiConfigMenu::GuiConfigMenu(Window* window, const NodePtr& menuNode, const MenuScope& scope)
		: GuiSettings(window, scope.title.empty() ? titleOf(menuNode) : scope.title), mMenuNode(menuNode), mScope(scope), mAlive(std::make_shared<bool>(true))
	{
		if (!scope.subtitle.empty())
			setSubTitle(scope.subtitle);

		setupBuilder();
		mBuilder->build(menuNode);
	}

	GuiConfigMenu::~GuiConfigMenu()
	{
		*mAlive = false;
	}

	void GuiConfigMenu::setupBuilder()
	{
		mBuilder = std::unique_ptr<MenuBuilder>(new MenuBuilder(mWindow, &getMenu(), this, &mScope));

		clearSaveFuncs();
		addSaveFunc([this] { mBuilder->applyOnClose(); });
		onFinalize([this] { mBuilder->finalize(); });

		std::shared_ptr<bool> alive = mAlive;
		mBuilder->onReload = [this, alive](const std::map<std::string, CarriedValue>& carry, const std::string& focusId)
		{
			// Not now: we are inside a callback of a row that the rebuild destroys.
			mWindow->postToUiThread([this, alive, carry, focusId]
			{
				if (*alive)
					rebuild(carry, focusId);
			});
		};
	}

	void GuiConfigMenu::rebuild(const std::map<std::string, CarriedValue>& carry, const std::string& focusId)
	{
		std::unique_ptr<MenuBuilder> old = std::move(mBuilder);

		getMenu().clear();
		setupBuilder();
		mBuilder->takeNotices(*old);
		mBuilder->build(mMenuNode, carry, focusId);
		getMenu().updateSize();
	}
}
