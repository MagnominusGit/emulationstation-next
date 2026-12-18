// Builtins for the parts of System Settings and Updates that stay in C++:
// the language list (tied to ES's own translations), the user interface mode
// (unlock code), one brightness slider per backlight, the R36 Ultra button LED
// (a colour table and a second key, until ledcontrol takes them over) and the
// downloaders and updater, which are ES screens.
// Moved here from GuiMenu.cpp (openSystemSettings, openUpdatesSettings).

#include "menus/MenuBuiltins.h"
#include "menus/MenuConfig.h"

#include "ApiSystem.h"
#include "FileSorts.h"
#include "LocaleES.h"
#include "Log.h"
#include "MetaData.h"
#include "Settings.h"
#include "SystemConf.h"
#include "Window.h"
#include "components/MenuComponent.h"
#include "components/OptionListComponent.h"
#include "components/SliderComponent.h"
#include "guis/GuiBezelInstaller.h"
#include "guis/GuiMsgBox.h"
#include "guis/GuiThemeInstaller.h"
#include "guis/GuiUpdate.h"
#include "math/Misc.h"
#include "utils/Platform.h"
#include "views/UIModeController.h"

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

		bool checkNetwork(Window* window)
		{
			if (ApiSystem::getInstance()->getIpAddress() == "NOT CONNECTED")
			{
				window->pushGui(new GuiMsgBox(window, _("YOU ARE NOT CONNECTED TO A NETWORK"), _("OK"), nullptr));
				return false;
			}

			return true;
		}

		struct Language
		{
			const char* label;
			const char* code;
			const char* alias; // older short code that also selects this language
		};

		const Language LANGUAGES[] =
		{
			{ "العربية", "ar_YE", nullptr },
			{ "CATALÀ", "ca_ES", nullptr },
			{ "ČEŠTINA", "cs_CZ", nullptr },
			{ "CYMRAEG", "cy_GB", nullptr },
			{ "DEUTSCH", "de_DE", nullptr },
			{ "ΕΛΛΗΝΙΚΆ", "el_GR", nullptr },
			{ "ENGLISH (US)", "en_US", "en" },
			{ "ENGLISH (UK)", "en_GB", nullptr },
			{ "ESPAÑOL", "es_ES", "es" },
			{ "ESPAÑOL MEXICANO", "es_MX", nullptr },
			{ "EUSKARA", "eu_ES", nullptr },
			{ "SUOMI", "fi_FI", nullptr },
			{ "FRANÇAIS", "fr_FR", "fr" },
			{ "GALEGO", "gl_ES", nullptr },
			{ "עברית", "he_IL", nullptr },
			{ "HRVATSKI", "hu_HU", nullptr },
			{ "BAHASA INDONESIA", "id_ID", nullptr },
			{ "ITALIANO", "it_IT", nullptr },
			{ "日本語", "ja_JP", nullptr },
			{ "한국어", "ko_KR", "ko" },
			{ "NORSK BOKMÅL", "nb_NO", nullptr },
			{ "NEDERLANDS", "nl_NL", nullptr },
			{ "NORSK NYNORSK", "nn_NO", nullptr },
			{ "OCCITAN", "oc_FR", nullptr },
			{ "POLSKI", "pl_PL", nullptr },
			{ "PORTUGUÊS BRASILEIRO", "pt_BR", nullptr },
			{ "PORTUGUÊS", "pt_PT", nullptr },
			{ "ROMÂNĂ", "ro_RO", nullptr },
			{ "РУССКИЙ", "ru_RU", nullptr },
			{ "SLOVENČINA", "sk_SK", nullptr },
			{ "SVENSKA", "sv_SE", nullptr },
			{ "TÜRKÇE", "tr_TR", nullptr },
			{ "УКРАЇНСЬКА", "uk_UA", nullptr },
			{ "TIẾNG VIỆT", "vi_VN", nullptr },
			{ "简体中文", "zh_CN", nullptr },
			{ "正體中文", "zh_TW", nullptr },
		};
	}

	void registerSystemBuiltins()
	{
		// LANGUAGE (REGION). A change reloads the main menu in the new language, and with
		// gettext asks for a restart (or quits, with ExitOnRebootRequired).
		MenuBuiltins::registerRows("language", [](BuiltinRowContext& c)
		{
			auto list = std::make_shared<OptionListComponent<std::string>>(c.window, _("LANGUAGE"), false);

			std::string language = SystemConf::getInstance()->get("system.language");
			if (language.empty())
				language = "en_US";

			for (auto& l : LANGUAGES)
				list->add(l.label, l.code, language == l.code || (l.alias != nullptr && language == l.alias));

			c.menu->addWithLabel(labelOf(c, _("LANGUAGE (REGION)")), list);

			if (c.addSaveFunc == nullptr)
				return;

			auto requestRebootNotice = c.requestRebootNotice;
			auto requestHook = c.requestHook;
			c.addSaveFunc([list, requestRebootNotice, requestHook]
			{
				if (!list->changed() || !SystemConf::getInstance()->set("system.language", list->getSelected()))
					return;

				FileSorts::reset();
				MetaDataList::initMetadata();

#ifdef HAVE_INTL
				if (Settings::getInstance()->getBool("ExitOnRebootRequired"))
				{
					Utils::Platform::quitES(Utils::Platform::QuitMode::QUIT);
					return;
				}

				if (requestRebootNotice != nullptr)
					requestRebootNotice();
#endif
				if (requestHook != nullptr)
					requestHook("reload-main-menu");
			});
		});

		// USER INTERFACE MODE. Restricted modes show the unlock code and ask first.
		MenuBuiltins::registerRows("ui-mode", [](BuiltinRowContext& c)
		{
			Window* window = c.window;
			auto list = std::make_shared<OptionListComponent<std::string>>(window, _("USER INTERFACE MODE"), false);
			for (auto& mode : UIModeController::getInstance()->getUIModes())
				list->add(_(mode.c_str()), mode, Settings::getInstance()->getString("UIMode") == mode);

			c.menu->addWithDescription(labelOf(c, _("USER INTERFACE MODE")),
				c.node->has("description") ? tr(c.node->attr("description")) : _("Lock down certain config menus for use with guest users/kids."),
				list, nullptr, "", false, true);

			if (c.addSaveFunc == nullptr)
				return;

			c.addSaveFunc([list, window]
			{
				if (!list->changed())
					return;

				std::string selectedMode = list->getSelected();
				if (selectedMode == "Basic" || selectedMode == "Full")
				{
					Settings::getInstance()->setString("UIMode", selectedMode);
					return;
				}

				std::string msg = _("You are changing the user interface to a restricted mode:\nThis will hide most menu options to prevent changes to the system.\nTo unlock and return to the full user interface, enter this code:") + "\n";
				msg += "\"" + UIModeController::getInstance()->getFormattedPassKeyStr() + "\"\n\n";
				msg += _("Do you want to proceed?");
				window->pushGui(new GuiMsgBox(window, msg,
					_("YES"), [selectedMode]
					{
						LOG(LogDebug) << "Setting user interface mode to " << selectedMode;
						Settings::getInstance()->setString("UIMode", selectedMode);
						Settings::getInstance()->saveFile();
					}, _("NO"), nullptr));
			});
		});

		// SCREEN BRIGHTNESS: one slider per backlight (the second only on dual-screen devices),
		// applied live through sysfs and stored as display.brightness, display.brightness2, ...
		MenuBuiltins::registerRows("screen-brightness", [](BuiltinRowContext& c)
		{
			std::vector<BrightnessDevice> brightnesses;
			if (!ApiSystem::getInstance()->getBrightness(brightnesses))
				return;

			const std::string label = labelOf(c, _("SCREEN BRIGHTNESS"));
			const bool dualScreen = Utils::Platform::GetEnv("DEVICE_HAS_DUAL_SCREEN") == "true";

			int n = 0;
			for (auto brightness : brightnesses)
			{
				n++;
				if (n > 1 && !dualScreen)
					break;

				auto slider = std::make_shared<SliderComponent>(c.window, 5.f, 100.f, 5.f, "%");
				slider->setValue(brightness.value);
				slider->setOnValueChanged([n, brightness](const float& newVal)
				{
					BrightnessDevice changed = brightness;
					changed.value = (int)Math::round(newVal);
					ApiSystem::getInstance()->setBrightness(changed);

					std::string suffix = n > 1 ? std::to_string(n) : "";
					SystemConf::getInstance()->set("display.brightness" + suffix, std::to_string((int)Math::round(newVal)));
				});

				c.menu->addWithLabel(n > 1 ? label + " " + std::to_string(n) : label, slider);
			}
		});

		// BUTTON LED COLOR on the R36 Ultra: the colour name goes to color_rgb and its RGB value to led.colour.
		MenuBuiltins::registerRows("r36-button-led", [](BuiltinRowContext& c)
		{
			const std::string current = SystemConf::getInstance()->get("color_rgb");
			auto list = std::make_shared<OptionListComponent<std::string>>(c.window, _("BUTTON LED COLOR"));
			list->add(_("off"), "off", current == "off" || current == "");
			list->add(_("red"), "red", current == "red");
			list->add(_("yellow"), "yellow", current == "yellow");
			list->add(_("green"), "green", current == "green");
			list->add(_("cyan"), "cyan", current == "cyan");
			list->add(_("blue"), "blue", current == "blue");
			list->add(_("purple"), "purple", current == "purple");
			list->add(_("white"), "white", current == "white");
			c.menu->addWithLabel(labelOf(c, _("BUTTON LED COLOR")), list);

			if (c.addSaveFunc == nullptr)
				return;

			c.addSaveFunc([list]
			{
				if (list->changed())
				{
					ApiSystem::getInstance()->setButtonColorR36Ultra(list->getSelected());
					SystemConf::getInstance()->set("color_rgb", list->getSelected());
				}
			});
		});

		// START UPDATE, or APPLY UPDATE once an update is downloaded.
		MenuBuiltins::registerRows("software-update", [](BuiltinRowContext& c)
		{
			Window* window = c.window;
			const bool ready = GuiUpdate::state == GuiUpdateState::State::UPDATE_READY;
			c.menu->addEntry(ready ? _("APPLY UPDATE") : _("START UPDATE"), true, [window]
			{
				if (GuiUpdate::state == GuiUpdateState::State::UPDATE_READY)
					Utils::Platform::quitES(Utils::Platform::QuitMode::RESTART);
				else if (GuiUpdate::state == GuiUpdateState::State::UPDATER_RUNNING)
					window->pushGui(new GuiMsgBox(window, _("UPDATER IS ALREADY RUNNING")));
				else if (checkNetwork(window))
					window->pushGui(new GuiUpdate(window));
			}, c.node->attr("icon"));
		});

		MenuBuiltins::registerOpener("themes-downloader", [](Window* window)
		{
			if (checkNetwork(window))
				window->pushGui(new GuiThemeInstaller(window));
		}, [] { return _("THEMES"); });

		MenuBuiltins::registerOpener("bezel-project", [](Window* window)
		{
			if (checkNetwork(window))
				window->pushGui(new GuiBezelInstaller(window));
		}, [] { return _("THE BEZEL PROJECT"); });
	}
}
