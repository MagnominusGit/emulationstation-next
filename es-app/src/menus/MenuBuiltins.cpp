#include "menus/MenuBuiltins.h"
#include "menus/MenuScope.h"

#include "ApiSystem.h"
#include "AudioManager.h"
#include "Log.h"
#include "PowerSaver.h"
#include "Settings.h"
#include "SystemData.h"
#include "TextToSpeech.h"
#include "VolumeControl.h"
#include "renderers/Renderer.h"
#include "utils/FileSystemUtil.h"
#include "views/UIModeController.h"
#include "views/ViewController.h"

#include <iterator>
#include <map>
#include <set>

namespace menus
{
	void registerFrontendBuiltins(); // FrontendBuiltins.cpp
	void registerSystemBuiltins();   // SystemBuiltins.cpp
	void registerGamesBuiltins();    // GamesBuiltins.cpp
	void registerNetworkBuiltins();  // NetworkBuiltins.cpp

	namespace
	{
		struct OpenerEntry
		{
			MenuBuiltins::ScopedOpener opener;
			MenuBuiltins::LabelFunc label;
			void* owner;
		};

		struct RowsEntry
		{
			MenuBuiltins::RowInserter inserter;
			void* owner;
		};

		struct HookEntry
		{
			MenuBuiltins::Hook hook;
			void* owner = nullptr;
		};

		struct Registry
		{
			std::map<std::string, OpenerEntry> openers;
			std::map<std::string, RowsEntry> rows;
			std::map<std::string, MenuBuiltins::Predicate> predicates;
			std::map<std::string, HookEntry> hooks;
		};

		void registerDefaults(Registry& r)
		{
			r.predicates["ui-full"] = []
			{
				auto ui = UIModeController::getInstance();
				return !ui->isUIModeKid() && !ui->isUIModeKiosk();
			};
			r.predicates["volume-control"] = [] { return VolumeControl::getInstance()->isAvailable(); };
			r.predicates["tts"] = [] { return TextToSpeech::getInstance()->isAvailable(); };
			r.predicates["netplay"] = [] { return SystemData::isNetplayActivated(); };
			// Two or more backlights, as on dual-screen devices.
			r.predicates["dual-backlight"] = []
			{
				std::vector<BrightnessDevice> backlights;
				return ApiSystem::getInstance()->getBrightness(backlights) && backlights.size() >= 2;
			};
			// Compiled in only when ES is built with RetroAchievements credentials.
			r.predicates["retroachievements"] = [] { return ApiSystem::getInstance()->isScriptingSupported(ApiSystem::RETROACHIVEMENTS); };

			r.hooks["reload-views"].hook = [](Window* window) { ViewController::get()->reloadAll(window); };
			r.hooks["set-swap-interval"].hook = [](Window*) { Renderer::setSwapInterval(); };
			r.hooks["log-init"].hook = [](Window*) { Log::init(); };
			registerFrontendBuiltins();
			registerSystemBuiltins();
			registerGamesBuiltins();
			registerNetworkBuiltins();

			r.hooks["reset-file-cache"].hook = [](Window*) { Utils::FileSystem::FileSystemCache::reset(); };

			// Starts or stops the frontend music to match audio.bgmusic.
			r.hooks["background-music"].hook = [](Window*)
			{
				if (Settings::getInstance()->getBool("audio.bgmusic"))
					AudioManager::getInstance()->playRandomMusic();
				else
					AudioManager::getInstance()->stopMusic();
			};

			// Rebuilds the playlist for the current system after the music folder settings changed.
			r.hooks["music-playlist"].hook = [](Window*)
			{
				auto system = ViewController::get()->getState().getSystem();
				if (system != nullptr)
					AudioManager::getInstance()->changePlaylist(system->getTheme(), true);
			};

			// Applies PowerSaverMode. Navigation sounds don't play in INSTANT mode, so they are turned off.
			r.hooks["power-saver"].hook = [](Window*)
			{
				std::string mode = Settings::getInstance()->getString("PowerSaverMode");
				if (mode == "instant")
					Settings::getInstance()->setBool("EnableSounds", false);

				PowerSaver::init();
			};

			// Navigation sounds don't play in the INSTANT power saver mode, so leave it.
			r.hooks["navigation-sounds"].hook = [](Window*)
			{
				if (Settings::getInstance()->getBool("EnableSounds") && PowerSaver::getMode() == PowerSaver::INSTANT)
				{
					Settings::getInstance()->setPowerSaverMode("default");
					PowerSaver::init();
				}
			};
		}

		Registry& registry()
		{
			static Registry instance;
			static bool initialized = false;
			if (!initialized)
			{
				initialized = true;
				registerDefaults(instance);
			}

			return instance;
		}
	}

	void MenuBuiltins::registerOpener(const std::string& name, const Opener& opener, const LabelFunc& defaultLabel, void* owner)
	{
		ScopedOpener scoped = nullptr;
		if (opener != nullptr)
			scoped = [opener](Window* window, const MenuScope&) { opener(window); };

		registry().openers[name] = { scoped, defaultLabel, owner };
	}

	void MenuBuiltins::registerScopedOpener(const std::string& name, const ScopedOpener& opener, const LabelFunc& defaultLabel, void* owner)
	{
		registry().openers[name] = { opener, defaultLabel, owner };
	}

	void MenuBuiltins::registerRows(const std::string& name, const RowInserter& inserter, void* owner)
	{
		registry().rows[name] = { inserter, owner };
	}

	void MenuBuiltins::registerPredicate(const std::string& name, const Predicate& predicate)
	{
		registry().predicates[name] = predicate;
	}

	void MenuBuiltins::registerHook(const std::string& name, const Hook& hook, void* owner)
	{
		registry().hooks[name] = { hook, owner };
	}

	void MenuBuiltins::unregisterOwner(void* owner)
	{
		if (owner == nullptr)
			return;

		auto& r = registry();
		for (auto it = r.openers.begin(); it != r.openers.end(); )
			it = it->second.owner == owner ? r.openers.erase(it) : std::next(it);

		for (auto it = r.rows.begin(); it != r.rows.end(); )
			it = it->second.owner == owner ? r.rows.erase(it) : std::next(it);

		for (auto it = r.hooks.begin(); it != r.hooks.end(); )
			it = it->second.owner == owner ? r.hooks.erase(it) : std::next(it);
	}

	bool MenuBuiltins::hasOpener(const std::string& name)
	{
		return registry().openers.count(name) > 0;
	}

	bool MenuBuiltins::open(const std::string& name, Window* window)
	{
		return open(name, window, MenuScope());
	}

	bool MenuBuiltins::open(const std::string& name, Window* window, const MenuScope& scope)
	{
		auto& r = registry();
		auto it = r.openers.find(name);
		if (it == r.openers.cend() || it->second.opener == nullptr)
			return false;

		// Copy: the opener may replace the registry entry (e.g. by creating a new GuiMenu).
		auto opener = it->second.opener;
		opener(window, scope);
		return true;
	}

	std::string MenuBuiltins::getDefaultLabel(const std::string& name)
	{
		auto& r = registry();
		auto it = r.openers.find(name);
		if (it == r.openers.cend() || it->second.label == nullptr)
			return "";

		return it->second.label();
	}

	bool MenuBuiltins::insertRows(const std::string& name, BuiltinRowContext& context)
	{
		auto& r = registry();
		auto it = r.rows.find(name);
		if (it == r.rows.cend() || it->second.inserter == nullptr)
			return false;

		auto inserter = it->second.inserter;
		inserter(context);
		return true;
	}

	bool MenuBuiltins::evalPredicate(const std::string& name, bool& known)
	{
		auto& r = registry();
		auto it = r.predicates.find(name);
		known = it != r.predicates.cend() && it->second != nullptr;
		return known ? it->second() : false;
	}

	bool MenuBuiltins::runHook(const std::string& name, Window* window)
	{
		auto& r = registry();
		auto it = r.hooks.find(name);
		if (it == r.hooks.cend() || it->second.hook == nullptr)
		{
			LOG(LogWarning) << "Menus: unknown hook '" << name << "'";
			return false;
		}

		// Copy: the hook may destroy its owner, which drops the registry entry.
		auto hook = it->second.hook;
		hook(window);
		return true;
	}

	std::vector<std::string> MenuBuiltins::getNames()
	{
		std::set<std::string> names;
		auto& r = registry();
		for (auto& it : r.openers) names.insert("opener " + it.first);
		for (auto& it : r.rows) names.insert("rows " + it.first);
		for (auto& it : r.predicates) names.insert("predicate " + it.first);
		for (auto& it : r.hooks) names.insert("hook " + it.first);
		return std::vector<std::string>(names.cbegin(), names.cend());
	}
}
