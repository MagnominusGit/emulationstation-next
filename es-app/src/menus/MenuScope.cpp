#include "menus/MenuScope.h"

#include "CustomFeatures.h"
#include "FileData.h"
#include "SystemData.h"

#include <map>

namespace menus
{
	namespace
	{
		// The es_systems feature names a scoped row can test, as in es_systems.cfg.
		bool parseFeature(const std::string& name, EmulatorFeatures::Features& feature)
		{
			static const std::map<std::string, EmulatorFeatures::Features> features =
			{
				{ "ratio", EmulatorFeatures::ratio },
				{ "rewind", EmulatorFeatures::rewind },
				{ "smooth", EmulatorFeatures::smooth },
				{ "shaders", EmulatorFeatures::shaders },
				{ "videofilters", EmulatorFeatures::videofilters },
				{ "pixel_perfect", EmulatorFeatures::pixel_perfect },
				{ "decoration", EmulatorFeatures::decoration },
				{ "latency_reduction", EmulatorFeatures::latency_reduction },
				{ "game_translation", EmulatorFeatures::game_translation },
				{ "autosave", EmulatorFeatures::autosave },
				{ "netplay", EmulatorFeatures::netplay },
				{ "fullboot", EmulatorFeatures::fullboot },
				{ "emulated_wiimotes", EmulatorFeatures::emulated_wiimotes },
				{ "screen_layout", EmulatorFeatures::screen_layout },
				{ "internal_resolution", EmulatorFeatures::internal_resolution },
				{ "videomode", EmulatorFeatures::videomode },
				{ "colorization", EmulatorFeatures::colorization },
				{ "padtokeyboard", EmulatorFeatures::padTokeyboard },
				{ "cheevos", EmulatorFeatures::cheevos },
				{ "autocontrollers", EmulatorFeatures::autocontrollers },
			};

			auto it = features.find(name);
			if (it == features.cend())
				return false;

			feature = it->second;
			return true;
		}
	}

	std::string MenuScope::emulator() const
	{
		if (game != nullptr)
			return game->getEmulator(false);

		return system != nullptr ? system->getEmulator(false) : "";
	}

	std::string MenuScope::core() const
	{
		if (game != nullptr)
			return game->getCore(false);

		return system != nullptr ? system->getCore(false) : "";
	}

	bool MenuScope::lookup(const std::string& name, std::string& value) const
	{
		if (name == "config")
			value = config;
		else if (name == "system")
			value = system != nullptr ? system->getName() : "";
		else if (name == "emulator")
			value = emulator();
		else if (name == "core")
			value = core();
		else
			return false;

		return true;
	}

	bool MenuScope::test(const std::string& kind, const std::string& arg, bool& known) const
	{
		known = true;

		if (kind == "global-feature")
			return CustomFeatures::GlobalFeatures.hasGlobalFeature(arg);

		if (kind == "system")
			return system != nullptr && system->getName() == arg;

		if (kind == "feature")
		{
			EmulatorFeatures::Features feature;
			if (!parseFeature(arg, feature))
			{
				known = false;
				return false;
			}

			return system != nullptr && system->isFeatureSupported(emulator(), core(), feature);
		}

		if (kind == "custom-feature")
			return system != nullptr && system->getCustomFeatures(emulator(), core()).hasFeature(arg);

		known = false;
		return false;
	}

	MenuScope MenuScope::forSubmenu() const
	{
		MenuScope scope = *this;
		scope.title.clear();
		scope.subtitle.clear();
		return scope;
	}

	bool MenuScope::isFeatureName(const std::string& name)
	{
		EmulatorFeatures::Features feature;
		return parseFeature(name, feature);
	}

	MenuScope MenuScope::forSystem(SystemData* system)
	{
		MenuScope scope;
		scope.config = system->getName();
		scope.system = system;
		scope.title = system->getFullName();
		return scope;
	}

	MenuScope MenuScope::forGame(FileData* game)
	{
		MenuScope scope;
		scope.config = game->getConfigurationName();
		scope.system = game->getSourceFileData()->getSystem();
		scope.game = game;
		scope.title = game->getName();
		scope.subtitle = scope.system->getFullName();
		return scope;
	}
}
