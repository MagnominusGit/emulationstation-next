// Builtins for the game option menus that stay in C++: the emulator/core picker (it
// rebuilds the menu, as later rows depend on the choice), decoration sets (a list with
// thumbnails), the rows es_features.cfg defines, LAUNCH THIS GAME AT STARTUP (two keys
// from the game), the list of systems, and SCALING AND SHARPENING (its options depend on
// the device's maximum render size).
// Moved here from GuiMenu.cpp (openGamesSettings, popSpecificConfigurationGui).

#include "menus/MenuBuiltins.h"
#include "menus/MenuConfig.h"
#include "menus/MenuScope.h"

#include "CustomFeatures.h"
#include "FileData.h"
#include "LocaleES.h"
#include "SystemConf.h"
#include "SystemData.h"
#include "Window.h"
#include "components/MenuComponent.h"
#include "components/OptionListComponent.h"
#include "components/SwitchComponent.h"
#include "guis/GuiMenu.h"
#include "guis/GuiMoonlight.h"
#include "guis/GuiSettings.h"
#include "utils/Platform.h"
#include "utils/StringUtil.h"
#include "views/ViewController.h"

#include <cstdlib>

namespace menus
{
	namespace
	{
		std::string tr(const std::string& text)
		{
			return text.empty() ? text : _(text.c_str());
		}

		std::string labelOf(BuiltinRowContext& c, const std::string& defaultLabel)
		{
			return c.node->has("label") ? tr(c.node->attr("label")) : defaultLabel;
		}

		// Per system or game when configName is set; there DEFAULT inherits the global value.
		void openScalingSettings(Window* window, const std::string& configName)
		{
			// per system or game when configName is set, DEFAULT inherits the global value
			const bool global = configName.empty();
			const std::string key = (global ? "" : configName + ".") + "rocknix.scaling.";
			auto s = new GuiSettings(window, _("SCALING AND SHARPENING").c_str());

			int maxRender = atoi(Utils::Platform::GetEnv("DEVICE_SCANOUT_MAX_RENDER").c_str());
			if (maxRender <= 0)
				maxRender = 400;

			auto render = std::make_shared<OptionListComponent<std::string>>(window, _("RENDER RESOLUTION"));
			std::string selected = SystemConf::getInstance()->get(key + "render");
			if (global && selected.empty())
				selected = "off";
			if (!global)
				render->add(_("DEFAULT"), "", selected.empty());
			render->add(_("OFF"), "off", selected == "off");
			render->add(_("MATCH EMULATOR"), "internal", selected == "internal");
			render->addGroup(_("EMULATOR + DISPLAY"));
			for (const auto& e : std::vector<std::pair<std::string, std::string>>{ { _("0.25X ORIGINAL"), "0.25x" }, { _("0.5X ORIGINAL"), "0.5x" }, { _("0.75X ORIGINAL"), "0.75x" }, { _("1X ORIGINAL"), "1x" }, { _("2X ORIGINAL"), "2x" }, { _("3X ORIGINAL"), "3x" }, { _("4X ORIGINAL"), "4x" }, { _("5X ORIGINAL"), "5x" }, { _("6X ORIGINAL"), "6x" }, { _("8X ORIGINAL"), "8x" } })
				render->add(e.first, e.second, e.second == selected);
			render->addGroup(_("DISPLAY ONLY"));
			for (const auto& e : std::vector<std::pair<std::string, std::string>>{ { _("25% OF SCREEN"), "25" }, { _("33% OF SCREEN"), "33" }, { _("40% OF SCREEN"), "40" }, { _("50% OF SCREEN"), "50" }, { _("59% OF SCREEN"), "59" }, { _("67% OF SCREEN"), "67" }, { _("77% OF SCREEN"), "77" }, { _("100% OF SCREEN"), "100" }, { _("140% OF SCREEN"), "140" }, { _("200% OF SCREEN"), "200" }, { _("300% OF SCREEN"), "300" }, { _("400% OF SCREEN"), "400" } })
				if (atoi(e.second.c_str()) <= maxRender)
					render->add(e.first, e.second, e.second == selected);
			if (!render->hasSelection())
				render->add(selected, selected, true);
			s->addWithDescription(_("RENDER RESOLUTION"), _("Multiples set the emulator's resolution and the display scales it to the screen; percentages only size the window."), render);
			s->addSaveFunc([render, key] { if (render->changed()) SystemConf::getInstance()->set(key + "render", render->getSelected()); });

			auto addList = [&](const std::string& label, const std::string& description, const std::string& setting, const std::string& fallback, std::vector<std::pair<std::string, std::string>> values)
			{
				auto list = std::make_shared<OptionListComponent<std::string>>(window, label);
				std::string value = SystemConf::getInstance()->get(key + setting);
				if (global && value.empty())
					value = fallback;
				if (!global)
					values.insert(values.begin(), { _("DEFAULT"), "" });
				list->addRange(values, value);
				s->addWithDescription(label, description, list);
				s->addSaveFunc([list, key, setting] { if (list->changed()) SystemConf::getInstance()->set(key + setting, list->getSelected()); });
			};
			// the display controller's filter and sharpening knobs, where the kernel exposes them
			if (!Utils::Platform::GetEnv("DEVICE_SCANOUT_SHARPNESS").empty())
			{
				addList(_("SCALING FILTER"), _("Used when the render resolution differs from the screen."), "filter", "hardware", { { _("SMOOTH"), "hardware" }, { _("EDGE-AWARE"), "hardware_edge" }, { _("NEAREST"), "hardware_nearest" } });
				addList(_("EDGE STRENGTH"), _("How strongly the edge-aware filter follows edges."), "edge", "32", { { _("LOW"), "16" }, { _("MEDIUM"), "32" }, { _("HIGH"), "96" }, { _("MAXIMUM"), "255" } });
				addList(_("SHARPENING"), _("Sharpens the image on the display, scaled or not."), "sharpness", "0", { { _("OFF"), "0" }, { _("LOW"), "2" }, { _("MEDIUM"), "5" }, { _("HIGH"), "8" }, { _("MAXIMUM"), "10" } });
			}

			window->pushGui(s);
		}
	}

	void registerGamesBuiltins()
	{
		// Emulator and core for a system or game. Later rows depend on them, so a change is
		// stored at once and the menu is rebuilt (other unsaved changes are kept).
		MenuBuiltins::registerRows("emulator", [](BuiltinRowContext& c)
		{
			if (c.scope == nullptr || c.scope->system == nullptr || !c.scope->system->hasEmulatorSelection())
				return;

			MenuScope scope = *c.scope;
			std::string currentEmulator = scope.emulator();
			std::string currentCore = scope.core();
			std::string label = labelOf(c, _("Emulator"));

			auto emulChoice = std::make_shared<OptionListComponent<std::string>>(c.window, label, false);
			emulChoice->add(_("AUTO"), "", false);
			for (auto& emul : scope.system->getEmulators())
			{
				if (emul.cores.size() == 0)
					emulChoice->add(emul.name, emul.name, emul.name == currentEmulator);
				else
				{
					for (auto& core : emul.cores)
					{
						bool selected = (emul.name == currentEmulator && core.name == currentCore);

						if (emul.name == core.name)
							emulChoice->add(emul.name, emul.name + "/" + core.name, selected);
						else
							emulChoice->add(emul.name + ": " + Utils::String::replace(core.name, "_", " "), emul.name + "/" + core.name, selected);
					}
				}
			}

			if (!emulChoice->hasSelection())
				emulChoice->selectFirstItem();

			auto rebuild = c.requestRebuild;
			emulChoice->setSelectedChangedCallback([scope, emulChoice, rebuild](const std::string&)
			{
				std::string newEmul;
				std::string newCore;

				auto values = Utils::String::split(emulChoice->getSelected(), '/');
				if (values.size() > 0)
					newEmul = values[0];

				if (values.size() > 1)
					newCore = values[1];

				if (scope.game != nullptr)
				{
					scope.game->setEmulator(newEmul);
					scope.game->setCore(newCore);
				}
				else
				{
					SystemConf::getInstance()->set(scope.config + ".emulator", newEmul);
					SystemConf::getInstance()->set(scope.config + ".core", newCore);
				}

				if (rebuild != nullptr)
					rebuild();
			});

			c.menu->addWithLabel(label, emulChoice, nullptr, "", c.focus);
		});

		// DECORATION SET, with a thumbnail per set. Needs at least one installed set.
		MenuBuiltins::registerRows("decoration-set", [](BuiltinRowContext& c)
		{
			if (c.settings == nullptr)
				return;

			if (c.scope != nullptr && c.scope->system != nullptr)
			{
				auto sets = GuiMenu::getDecorationsSets(c.scope->system);
				if (sets.size() > 0)
					GuiMenu::addDecorationSetOptionListComponent(c.window, c.settings, sets, c.scope->config);
			}
			else
			{
				auto sets = GuiMenu::getDecorationsSets(ViewController::get()->getState().getSystem());
				if (sets.size() > 0)
					GuiMenu::addDecorationSetOptionListComponent(c.window, c.settings, sets);
			}
		});

		// The rows es_features.cfg defines for the current emulator and core...
		MenuBuiltins::registerRows("emulator-features", [](BuiltinRowContext& c)
		{
			if (c.settings == nullptr || c.scope == nullptr || c.scope->system == nullptr)
				return;

			SystemData* system = c.scope->system;
			std::string emulator = c.scope->emulator();
			std::string core = c.scope->core();
			auto customFeatures = system->getCustomFeatures(emulator, core);

			GuiMenu::addFeatures(customFeatures, c.window, c.settings, c.scope->config, system->getName(),
				emulator.empty() ? system->getEmulator(true) : emulator, core.empty() ? system->getCore(true) : core, _("SETTINGS"), true);
		});

		// ...and its <globalFeatures>, for GAME SETTINGS.
		MenuBuiltins::registerRows("global-features", [](BuiltinRowContext& c)
		{
			if (c.settings != nullptr)
				GuiMenu::addFeatures(CustomFeatures::GlobalFeatures, c.window, c.settings, "global", "", "", "", _("DEFAULT GLOBAL SETTINGS"));
		});

#ifndef WIN32
		// Stores the game and its launch command, which the boot reads.
		MenuBuiltins::registerRows("launch-at-startup", [](BuiltinRowContext& c)
		{
			if (c.addSaveFunc == nullptr || c.scope == nullptr || c.scope->game == nullptr)
				return;

			FileData* fileData = c.scope->game;
			std::string gamePath = fileData->getFullPath();

			auto bootgame = std::make_shared<SwitchComponent>(c.window);
			bootgame->setState(SystemConf::getInstance()->get("global.bootgame.path") == gamePath);
			c.menu->addWithLabel(labelOf(c, _("LAUNCH THIS GAME AT STARTUP")), bootgame);
			c.addSaveFunc([bootgame, fileData, gamePath]
			{
				if (bootgame->changed())
				{
					SystemConf::getInstance()->set("global.bootgame.path", bootgame->getState() ? gamePath : "");
					SystemConf::getInstance()->set("global.bootgame.cmd", bootgame->getState() ? fileData->getlaunchCommand(false) : "");
				}
			});
		});
#endif

		MenuBuiltins::registerRows("update-gamelists", [](BuiltinRowContext& c)
		{
			Window* window = c.window;
			c.menu->addEntry(labelOf(c, _("UPDATE GAMELISTS")), false, [window] { GuiMenu::updateGameLists(window); });
		});

		MenuBuiltins::registerRows("moonlight", [](BuiltinRowContext& c)
		{
			Window* window = c.window;
			c.menu->addEntry(labelOf(c, _("MOONLIGHT GAME STREAMING")), false, [window] { GuiMoonlight::show(window); });
		});

		// PER SYSTEM ADVANCED CONFIGURATION: the systems that have options.
		MenuBuiltins::registerOpener("per-system-settings", [](Window* window)
		{
			GuiSettings* configuration = new GuiSettings(window, _("PER SYSTEM ADVANCED CONFIGURATION").c_str());

			std::vector<SystemData*> systems = SystemData::sSystemVector;
			for (auto system : systems)
			{
				if (system->isCollection() || !system->isGameSystem())
					continue;

				if (system->hasPlatformId(PlatformIds::PLATFORM_IGNORE))
					continue;

				if (!system->hasFeatures() && !system->hasEmulatorSelection())
					continue;

				configuration->addEntry(system->getFullName(), true, [system, window] { GuiMenu::popSystemConfigurationGui(window, system); });
			}

			window->pushGui(configuration);
		}, [] { return _("PER SYSTEM ADVANCED CONFIGURATION"); });

		MenuBuiltins::registerScopedOpener("scaling-sharpening", [](Window* window, const MenuScope& scope)
		{
			openScalingSettings(window, scope.isGlobal() ? "" : scope.config);
		}, [] { return _("SCALING AND SHARPENING"); });

		// Without es_features.cfg, a few rows are limited to the systems they were written for.
		MenuBuiltins::registerPredicate("features-loaded", [] { return CustomFeatures::FeaturesLoaded; });

		// Some emulator can configure controllers itself.
		MenuBuiltins::registerPredicate("autocontrollers", []
		{
			return SystemData::sSystemVector.any([](auto sys) { return !sys->getCompatibleCoreNames(EmulatorFeatures::autocontrollers).empty(); });
		});
	}
}
