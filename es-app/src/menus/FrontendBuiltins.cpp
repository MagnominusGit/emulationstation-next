// Builtins for the parts of the ported menus that are ES-internal: gamelist tools,
// caches, the live volume slider and the favourite music settings.
// Moved here from GuiMenu.cpp (Developer options, Sound settings, System management).

#include "menus/MenuBuiltins.h"
#include "menus/MenuConfig.h"

#include "ApiSystem.h"
#include "AudioManager.h"
#include "FavoriteMusicManager.h"
#include "Gamelist.h"
#include "guis/GuiLoading.h"
#include "LocaleES.h"
#include "Paths.h"
#include "Settings.h"
#include "SystemConf.h"
#include "SystemData.h"
#include "ThreadedHasher.h"
#include "VolumeControl.h"
#include "Window.h"
#include "components/MenuComponent.h"
#include "components/SliderComponent.h"
#include "components/SwitchComponent.h"
#include "guis/GuiFavoriteMusicSelector.h"
#include "guis/GuiMsgBox.h"
#include "math/Misc.h"
#include "utils/FileSystemUtil.h"
#include "utils/StringUtil.h"
#include "views/ViewController.h"

#include <cmath>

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

		// An action row as GuiMenu draws it: with a description if the config gives one, else a plain entry.
		void addActionRow(BuiltinRowContext& c, const std::string& defaultLabel, bool arrow, const std::function<void()>& func)
		{
			const std::string label = labelOf(c, defaultLabel);
			if (c.node->has("description"))
				c.menu->addWithDescription(label, tr(c.node->attr("description")), nullptr, func);
			else
				c.menu->addEntry(label, arrow, func, c.node->attr("icon"));
		}

		void forEachSystemWithSplash(Window* window, const std::function<void(SystemData*)>& func)
		{
			int idx = 0;
			for (auto system : SystemData::sSystemVector)
			{
				window->renderSplashScreen(_("Cleaning") + ": " + system->getFullName(), (float)idx / (float)SystemData::sSystemVector.size());
				func(system);
				idx++;
			}

			window->closeSplashScreen();
		}
	}

	void registerFrontendBuiltins()
	{
		MenuBuiltins::registerRows("clean-gamelists", [](BuiltinRowContext& c)
		{
			Window* window = c.window;
			addActionRow(c, _("CLEAN GAMELISTS & REMOVE UNUSED MEDIA"), true, [window]
			{
				window->pushGui(new GuiMsgBox(window, _("ARE YOU SURE?"), _("YES"), [window]
				{
					forEachSystemWithSplash(window, [](SystemData* system) { cleanupGamelist(system); });
				}, _("NO"), nullptr));
			});
		});

		MenuBuiltins::registerRows("reset-gamelist-usage", [](BuiltinRowContext& c)
		{
			Window* window = c.window;
			addActionRow(c, _("RESET GAMELISTS USAGE DATA"), true, [window]
			{
				window->pushGui(new GuiMsgBox(window, _("ARE YOU SURE?"), _("YES"), [window]
				{
					forEachSystemWithSplash(window, [](SystemData* system) { resetGamelistUsageData(system); });
					ViewController::reloadAllGames(window, false);
				}, _("NO"), nullptr));
			});
		});

		MenuBuiltins::registerRows("reset-file-extensions", [](BuiltinRowContext& c)
		{
			Window* window = c.window;
			addActionRow(c, _("RESET FILE EXTENSIONS"), true, [window]
			{
				for (auto system : SystemData::sSystemVector)
					Settings::getInstance()->setString(system->getName() + ".HiddenExt", "");

				Settings::getInstance()->saveFile();
				ViewController::reloadAllGames(window, false);
			});
		});

		MenuBuiltins::registerRows("redetect-lang-region", [](BuiltinRowContext& c)
		{
			Window* window = c.window;
			addActionRow(c, _("REDETECT ALL GAMES' LANG/REGION"), false, [window]
			{
				window->pushGui(new GuiLoading<int>(window, _("PLEASE WAIT"), [](auto gui)
				{
					for (auto system : SystemData::sSystemVector)
					{
						if (system->isCollection() || !system->isGameSystem())
							continue;

						for (auto game : system->getRootFolder()->getFilesRecursive(GAME))
							game->detectLanguageAndRegion(true);
					}

					return 0;
				}));
			});
		});

		MenuBuiltins::registerRows("find-netplay-achievements", [](BuiltinRowContext& c)
		{
			Window* window = c.window;
			addActionRow(c, _("FIND ALL GAMES WITH NETPLAY/ACHIEVEMENTS"), false, [window] { ThreadedHasher::start(window, ThreadedHasher::HASH_ALL, true); });
		});

		MenuBuiltins::registerRows("clear-caches", [](BuiltinRowContext& c)
		{
			Window* window = c.window;
			addActionRow(c, _("CLEAR CACHES"), true, [window]
			{
				auto rootPath = Utils::FileSystem::getGenericPath(Paths::getUserEmulationStationPath());

				Utils::FileSystem::deleteDirectoryFiles(rootPath + "/tmp/");
				Utils::FileSystem::deleteDirectoryFiles(Utils::FileSystem::getTempPath());
				Utils::FileSystem::deleteDirectoryFiles(Utils::FileSystem::getPdfTempPath());

				ViewController::reloadAllGames(window, false);
			});
		});

		// Shown only while a game is set to launch at startup. The description names the game.
		MenuBuiltins::registerRows("boot-game", [](BuiltinRowContext& c)
		{
			std::string path = SystemConf::getInstance()->get("global.bootgame.path");
			if (path.empty())
				return;

			std::string gamelabel = Utils::FileSystem::getStem(path) + " [" + Utils::FileSystem::getStem(Utils::FileSystem::getParent(path)) + "]";
			auto close = c.close;

			c.menu->addWithDescription(labelOf(c, _("STOP LAUNCHING THIS GAME AT STARTUP")), gamelabel, nullptr, [close]
			{
				SystemConf::getInstance()->set("global.bootgame.path", "");
				SystemConf::getInstance()->set("global.bootgame.cmd", "");

				if (close != nullptr)
					close();
				else
					SystemConf::getInstance()->saveSystemConf();
			});
		});

		// The description shows the address, which depends on the hostname.
		MenuBuiltins::registerRows("public-web-access", [](BuiltinRowContext& c)
		{
			auto hostName = Utils::String::toLower(ApiSystem::getInstance()->getHostsName());

			auto webAccess = std::make_shared<SwitchComponent>(c.window);
			webAccess->setState(Settings::getInstance()->getBool("PublicWebAccess"));
			c.menu->addWithDescription(labelOf(c, _("ENABLE PUBLIC WEB API ACCESS")),
				Utils::String::format(_("Allow public web access API using %s").c_str(), std::string("http://" + hostName + ":1234").c_str()), webAccess,
				nullptr, "", false, true);

			if (c.addSaveFunc == nullptr)
				return;

			auto rebootNotice = c.requestRebootNotice;
			c.addSaveFunc([webAccess, rebootNotice]
			{
				if (Settings::getInstance()->setBool("PublicWebAccess", webAccess->getState()) && rebootNotice != nullptr)
					rebootNotice();
			});
		});

		// The mixer volume, changed live while the slider moves.
		MenuBuiltins::registerRows("system-volume", [](BuiltinRowContext& c)
		{
			auto volume = std::make_shared<SliderComponent>(c.window, 0.f, 100.f, 1.f, "%");
			volume->setValue((float)VolumeControl::getInstance()->getVolume());
			volume->setOnValueChanged([](const float& newVal) { VolumeControl::getInstance()->setVolume((int)Math::round(newVal)); });
			c.menu->addWithLabel(labelOf(c, _("SYSTEM VOLUME")), volume);

			if (c.addSaveFunc == nullptr)
				return;

			c.addSaveFunc([volume]
			{
				VolumeControl::getInstance()->setVolume((int)Math::round(volume->getValue()));
#if !WIN32
				SystemConf::getInstance()->set("audio.volume", std::to_string((int)round(volume->getValue())));
#endif
			});
		});

		// Only possible when the favourites playlist has songs.
		MenuBuiltins::registerRows("favorite-music", [](BuiltinRowContext& c)
		{
			auto favoriteSwitch = std::make_shared<SwitchComponent>(c.window);
			std::string favoritesFile = FavoriteMusicManager::getFavoriteMusicFilePath();
			bool hasFavorites = false;
			if (Utils::FileSystem::exists(favoritesFile))
				hasFavorites = !FavoriteMusicManager::loadFavoriteSongs(favoritesFile).empty();

			bool shouldUseFavorites = Settings::getInstance()->getBool("audio.useFavoriteMusic") && hasFavorites;
			if (Settings::getInstance()->getBool("audio.useFavoriteMusic") && !hasFavorites)
			{
				Settings::getInstance()->setBool("audio.useFavoriteMusic", false);
				Settings::getInstance()->saveFile();
			}

			favoriteSwitch->setState(shouldUseFavorites);
			c.menu->addWithDescription(labelOf(c, _("PLAY ONLY SONGS FROM YOUR FAVORITES PLAYLIST")), "", favoriteSwitch, nullptr);

			if (c.addSaveFunc == nullptr)
				return;

			c.addSaveFunc([favoriteSwitch, hasFavorites]
			{
				bool useFavorite = favoriteSwitch->getState() && hasFavorites;
				Settings::getInstance()->setBool("audio.useFavoriteMusic", useFavorite);
				Settings::getInstance()->saveFile();
				AudioManager::getInstance()->playRandomMusic(useFavorite);
			});
		});

		MenuBuiltins::registerOpener("favorite-songs", [](Window* window) { GuiFavoriteMusicSelector::openSelectFavoriteSongs(window, false, true); },
			[] { return _("SELECTION OF FAVORITE SONGS"); });
	}
}
