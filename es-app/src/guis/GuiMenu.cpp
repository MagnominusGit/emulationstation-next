#include "guis/GuiMenu.h"

#include "components/OptionListComponent.h"
#include "components/SliderComponent.h"
#include "components/SwitchComponent.h"
#include "guis/GuiCollectionSystemsOptions.h"
#include "guis/GuiDetectDevice.h"
#include "guis/GuiGeneralScreensaverOptions.h"
#include "guis/GuiMsgBox.h"
#include "guis/GuiScraperStart.h"
#include "guis/GuiHashStart.h"
#include "guis/GuiThemeInstaller.h"
#include "guis/GuiBezelInstaller.h"
#include "guis/GuiBatoceraStore.h"
#include "guis/GuiSettings.h"
#include "guis/GuiRetroAchievements.h"
#include "guis/GuiGamelistOptions.h"
#include "guis/GuiImageViewer.h"
#include "guis/GuiNetPlaySettings.h"
#include "guis/GuiRetroAchievementsSettings.h"
#include "guis/GuiSystemInformation.h"
#include "guis/GuiControllersSettings.h"
#include "guis/GuiAnalogSticksLedControls.h"
#include "views/UIModeController.h"
#include "views/ViewController.h"
#include "CollectionSystemManager.h"
#include "EmulationStation.h"
#include "Scripting.h"
#include "SystemData.h"
#include "VolumeControl.h"
#include <SDL_events.h>
#include <algorithm>
#include "utils/Platform.h"
#include "utils/FileSystemUtil.h"

#include "SystemConf.h"
#include "ApiSystem.h"
#include "InputManager.h"
#include "AudioManager.h"
#include "FavoriteMusicManager.h"
#include "guis/GuiFavoriteMusicSelector.h"

#include "guis/GuiUpdate.h"
#include "guis/GuiInstallStart.h"
#include "guis/GuiTextEditPopupKeyboard.h"
#include "guis/GuiBackupStart.h"
#include "guis/GuiTextEditPopup.h"
#include "guis/GuiWifi.h"
#include "guis/GuiBluetoothPair.h"
#include "guis/GuiBluetoothDevices.h"
#include "scrapers/ThreadedScraper.h"
#include "FileSorts.h"
#include "ThreadedHasher.h"
#include "ThreadedBluetooth.h"
#include "views/gamelist/IGameListView.h"
#include "components/MultiLineMenuEntry.h"
#include "components/BatteryIndicatorComponent.h"
#include "GuiLoading.h"
#include "guis/GuiBios.h"
#include "guis/GuiKeyMappingEditor.h"
#include "Gamelist.h"
#include "TextToSpeech.h"
#include "Paths.h"
#include "menus/GuiConfigMenu.h"
#include "menus/MenuBuiltins.h"
#include "menus/MenuConfig.h"
#include <set> 

#if !WIN32
#include <vector>
#include <string>
#include <utility>
#include <array>
#include <memory>
#include <sstream>
#include <cstdio>
#endif

#if WIN32
#include "Win32ApiSystem.h"
#endif

#define fake_gettext_fade _("fade")
#define fake_gettext_fastfade _("fast fade")
#define fake_gettext_slide _("slide")
#define fake_gettext_fastslide _("fast slide")
#define fake_gettext_fadeslide _("fade & slide")
#define fake_gettext_instant _("instant")

#define fake_gettext_system       _("System")
#define fake_gettext_architecture _("Architecture")
#define fake_gettext_diskformat   _("Disk format")
#define fake_gettext_temperature  _("Temperature")
#define fake_gettext_avail_memory _("Available memory")
#define fake_gettext_battery      _("Battery")
#define fake_gettext_model        _("Model")
#define fake_gettext_cpu_model    _("Cpu model")
#define fake_gettext_cpu_number   _("Cpu number")
#define fake_gettext_cpu_frequency _("Cpu max frequency")
#define fake_gettext_cpu_feature  _("Cpu feature")

#define fake_gettext_available_memory               _("Available Memory")
#define fake_gettext_display_resolution             _("Display Resolution")
#define fake_gettext_display_refresh_rate           _("Display Refresh Rate")
#define fake_gettext_opengl_driver_version          _("OpenGL Driver Version")
#define fake_gettext_vulkan_driver_name             _("Vulkan Driver Name")
#define fake_gettext_vulkan_driver_version          _("Vulkan Driver Version")
#define fake_gettext_data_partition_format          _("Data Partition Format")
#define fake_gettext_data_partition_available_space _("Data Partition Available Space")
#define fake_gettext_network_ip_address             _("Network IP Address")
#define fake_gettext_uefi_boot                      _("UEFI Boot")
#define fake_gettext_secure_boot                    _("Secure Boot")

#define fake_gettext_simple_bilinear_simple	pgettext("game_options", "SHARP-BILINEAR-SIMPLE")
#define fake_gettext_scanlines				pgettext("game_options", "SCANLINES")
#define fake_gettext_retro					pgettext("game_options", "RETRO")
#define fake_gettext_enhanced				pgettext("game_options", "ENHANCED")
#define fake_gettext_curvature				pgettext("game_options", "CURVATURE")
#define fake_gettext_zfast					pgettext("game_options", "ZFAST")
#define fake_gettext_flatten_glow			pgettext("game_options", "FLATTEN-GLOW")
#define fake_gettext_rgascaling				pgettext("game_options", "RGA SCALING")

#define fake_gettext_glvendor		_("VENDOR")
#define fake_gettext_glvrenderer	_("RENDERER")
#define fake_gettext_glversion		_("VERSION")
#define fake_gettext_glslversion	_("SHADERS")

#define fake_gettext_disk_internal _("INTERNAL")
#define fake_gettext_disk_external _("ANY EXTERNAL")

#define fake_gettext_resolution_max_1K  _("maximum 1920x1080")
#define fake_gettext_resolution_max_640 _("maximum 640x480")

GuiMenu::GuiMenu(Window *window, bool animate) : GuiComponent(window), mMenu(window, _("MAIN MENU").c_str())
{
	registerMenuBuiltins();

	// Menus defined in menus.d replace the built-in main menu.
	if (!addMainMenuEntriesFromConfig())
		addDefaultMainMenuEntries();

	addChild(&mMenu);
	addVersionInfo();
	setSize(mMenu.getSize());

	if (animate)
	{
		if (Renderer::ScreenSettings::fullScreenMenus())
			animateTo(Vector2f((Renderer::getScreenWidth() - getSize().x()) / 2, (Renderer::getScreenHeight() - getSize().y()) / 2));
		else
			animateTo(Vector2f((Renderer::getScreenWidth() - mSize.x()) / 2, Renderer::getScreenHeight() * 0.15f));
	}
	else
	{
		if (Renderer::ScreenSettings::fullScreenMenus())
			setPosition((Renderer::getScreenWidth() - mSize.x()) / 2, (Renderer::getScreenHeight() - mSize.y()) / 2);
		else
			setPosition((Renderer::getScreenWidth() - mSize.x()) / 2, Renderer::getScreenHeight() * 0.15f);
	}
}

void GuiMenu::addDefaultMainMenuEntries()
{
	Window* window = mWindow;

	// MAIN MENU
	bool isFullUI = !UIModeController::getInstance()->isUIModeKid() && !UIModeController::getInstance()->isUIModeKiosk();

	// KODI >
	// GAMES SETTINGS >
	// CONTROLLER & BLUETOOTH >
	// USER INTERFACE SETTINGS >
	// SOUND SETTINGS >
	// NETWORK >
	// SCRAPER >
	// SYSTEM SETTINGS >
	// QUIT >

	// KODI
#ifdef _ENABLE_KODI_
	if (SystemConf::getInstance()->getBool("kodi.enabled", true) && ApiSystem::getInstance()->isScriptingSupported(ApiSystem::KODI))
		addEntry(_("KODI MEDIA CENTER").c_str(), false, [this] 
	{ 
		Window *window = mWindow;
		delete this;
		if (!ApiSystem::getInstance()->launchKodi(window))
			LOG(LogWarning) << "Shutdown terminated with non-zero result!";

	}, "iconKodi");	
#endif

	if (ApiSystem::getInstance()->isScriptingSupported(ApiSystem::RETROACHIVEMENTS) &&
		SystemConf::getInstance()->getBool("global.retroachievements") &&
		Settings::getInstance()->getBool("RetroachievementsMenuitem") && 
		SystemConf::getInstance()->get("global.retroachievements.username") != "")
		addEntry(_("RETROACHIEVEMENTS").c_str(), true, [this] {
				if (!checkNetwork())
					return;
				GuiRetroAchievements::show(mWindow); }, "iconRetroachievements");
	
	if (isFullUI)
	{
#if defined(BATOCERA) || defined(ROCKNIX)
		addConfigMenuEntry(_("GAME SETTINGS"), "game-settings", "iconGames");
		addEntry(GuiControllersSettings::getControllersSettingsLabel(), true, [window] { GuiControllersSettings::openControllersSettings(window); }, "iconControllers");
		addEntry(_("USER INTERFACE SETTINGS").c_str(), true, [this] { openUISettings(); }, "iconUI");
		addEntry(_("GAME COLLECTION SETTINGS").c_str(), true, [this] { openCollectionSystemSettings(); }, "iconAdvanced");
		addConfigMenuEntry(_("SOUND SETTINGS"), "sound-settings", "iconSound");

		if (ApiSystem::getInstance()->isScriptingSupported(ApiSystem::WIFI))
			addEntry(_("NETWORK SETTINGS").c_str(), true, [this] { openNetworkSettings(); }, "iconNetwork");
#else
		if (ApiSystem::getInstance()->isScriptingSupported(ApiSystem::GAMESETTINGS))
			addConfigMenuEntry(_("GAME SETTINGS"), "game-settings", "iconGames");

		addEntry(_("USER INTERFACE SETTINGS").c_str(), true, [this] { openUISettings(); }, "iconUI");

		if (ApiSystem::getInstance()->isScriptingSupported(ApiSystem::GAMESETTINGS))		
			addEntry(GuiControllersSettings::getControllersSettingsLabel(), true, [window] { GuiControllersSettings::openControllersSettings(window); }, "iconControllers");
		else
			addEntry(_("CONFIGURE INPUT"), true, [this] { openConfigInput(); }, "iconControllers");

		addConfigMenuEntry(_("SOUND SETTINGS"), "sound-settings", "iconSound");
		addEntry(_("GAME COLLECTION SETTINGS").c_str(), true, [this] { openCollectionSystemSettings(); }, "iconAdvanced");

		if (!ApiSystem::getInstance()->isScriptingSupported(ApiSystem::GAMESETTINGS))
		{
			for (auto system : SystemData::sSystemVector)
			{
				if (system->isCollection() || system->getEmulators().size() == 0 || (system->getEmulators().size() == 1 && system->getEmulators().begin()->cores.size() <= 1))
					continue;

				addEntry(_("EMULATOR SETTINGS"), true, [this] { openEmulatorSettings(); }, "iconGames");
				break;
			}
		}
#endif

		addEntry(_("SCRAPER").c_str(), true, [this] { openScraperSettings(); }, "iconScraper");		

		addConfigMenuEntry(_("UPDATES & DOWNLOADS"), "updates", "iconUpdates");
		addConfigMenuEntry(_("SYSTEM SETTINGS"), "system-settings", "iconSystem");
	}
	else
	{
		addEntry(_("INFORMATION").c_str(), true, [this] { openSystemInformations(); }, "iconSystem");
		addEntry(_("UNLOCK USER INTERFACE MODE").c_str(), true, [this] { exitKidMode(); }, "iconAdvanced");
	}

#ifdef WIN32
	addEntry(_("QUIT"), !Settings::getInstance()->getBool("ShowOnlyExit") || !Settings::getInstance()->getBool("ShowExit"), [this] { openQuitMenu(); }, "iconQuit");
#else
	addEntry(_("QUIT").c_str(), true, [this] { openQuitMenu(); }, "iconQuit");
#endif
}

// A row that opens a menu from menus.d. Left out, with an error in the log, if no menu file defines it.
static void addConfigMenuRow(Window* window, GuiSettings* s, const std::string& label, const std::string& menuId)
{
	if (menus::MenuConfig::getInstance().getMenu(menuId) == nullptr)
	{
		LOG(LogError) << "Menus: no menu '" << menuId << "' in menus.d, leaving out " << label;
		return;
	}

	s->addEntry(label, true, [window, menuId] { menus::GuiConfigMenu::open(window, menuId); });
}

void GuiMenu::addConfigMenuEntry(const std::string& label, const std::string& menuId, const std::string& iconName)
{
	if (menus::MenuConfig::getInstance().getMenu(menuId) == nullptr)
	{
		LOG(LogError) << "Menus: no menu '" << menuId << "' in menus.d, leaving out " << label;
		return;
	}

	Window* window = mWindow;
	addEntry(label, true, [window, menuId] { menus::GuiConfigMenu::open(window, menuId); }, iconName);
}

GuiMenu::~GuiMenu()
{
	menus::MenuBuiltins::unregisterOwner(this);
}

bool GuiMenu::addMainMenuEntriesFromConfig()
{
	auto mainMenu = menus::MenuConfig::getInstance().getMenu("main");
	if (mainMenu == nullptr)
		return false;

	mMainMenuBuilder = std::unique_ptr<menus::MenuBuilder>(new menus::MenuBuilder(mWindow, &mMenu, nullptr));
	mMainMenuBuilder->build(mainMenu);

	if (mMainMenuBuilder->getRowCount() == 0)
	{
		// Never leave the user without a menu.
		LOG(LogError) << "Menus: the 'main' menu from menus.d has no visible rows, using the built-in main menu";
		mMainMenuBuilder.reset();
		mMenu.clear();
		return false;
	}

	if (mainMenu->has("title"))
		mMenu.setTitle(_(mainMenu->attr("title").c_str()));

	return true;
}

// Names that menus.d files can use for the parts of the menu that are still C++:
// <submenu menu="name"> opens these when no menu file defines a menu with that id.

void GuiMenu::registerMenuBuiltins()
{
	using menus::MenuBuiltins;

	MenuBuiltins::registerOpener("controllers", [](Window* window) { GuiControllersSettings::openControllersSettings(window); },
		[] { return GuiControllersSettings::getControllersSettingsLabel(); }, this);
	MenuBuiltins::registerOpener("ui-settings", [this](Window*) { openUISettings(); }, nullptr, this);
	MenuBuiltins::registerOpener("collections", [this](Window*) { openCollectionSystemSettings(); }, nullptr, this);
	MenuBuiltins::registerOpener("network-settings", [this](Window*) { openNetworkSettings(); }, nullptr, this);
	MenuBuiltins::registerOpener("scraper", [this](Window*) { openScraperSettings(); }, nullptr, this);
	MenuBuiltins::registerOpener("system-information", [this](Window*) { openSystemInformations(); }, nullptr, this);
	MenuBuiltins::registerOpener("unlock-ui-mode", [this](Window*) { exitKidMode(); }, nullptr, this);
	MenuBuiltins::registerOpener("quit", [this](Window*) { openQuitMenu(); }, nullptr, this);
	MenuBuiltins::registerOpener("retroachievements", [this](Window*)
	{
		if (!checkNetwork())
			return;

		GuiRetroAchievements::show(mWindow);
	}, nullptr, this);

	// Submenus of System Settings and others, for later phases.
	MenuBuiltins::registerOpener("services", [this](Window*) { openServicesSettings(); }, nullptr, this);
	MenuBuiltins::registerOpener("retroachievements-settings", [this](Window*) { openRetroachievementsSettings(); }, nullptr, this);
	MenuBuiltins::registerOpener("netplay-settings", [this](Window*) { openNetplaySettings(); }, nullptr, this);
	MenuBuiltins::registerOpener("missing-bios", [this](Window*) { openMissingBiosSettings(); }, nullptr, this);
	MenuBuiltins::registerOpener("format-drive", [this](Window*) { openFormatDriveSettings(); }, nullptr, this);
	MenuBuiltins::registerOpener("screensaver", [this](Window*) { openScreensaverOptions(); }, nullptr, this);
	MenuBuiltins::registerOpener("input-config", [this](Window*) { openConfigInput(); }, nullptr, this);
	MenuBuiltins::registerOpener("analog-sticks-led", [this](Window*) { openAnalogSticksLedControls(); }, nullptr, this);

	// After a language change: rebuild the main menu in the new language.
	MenuBuiltins::registerHook("reload-main-menu", [this](Window* window)
	{
		delete this; // drops this hook from the registry; runHook called a copy
		window->pushGui(new GuiMenu(window, false));
	}, this);

#ifdef _ENABLE_KODI_
	MenuBuiltins::registerRows("kodi", [this](menus::BuiltinRowContext& context)
	{
		std::string label = context.node->has("label") ? _(context.node->attr("label").c_str()) : _("KODI MEDIA CENTER");
		context.menu->addEntry(label, false, [this]
		{
			Window *window = mWindow;
			delete this;
			if (!ApiSystem::getInstance()->launchKodi(window))
				LOG(LogWarning) << "Shutdown terminated with non-zero result!";
		}, context.node->attr("icon", "iconKodi"));
	}, this);
#endif
}

void GuiMenu::openScraperSettings()
{		
	mWindow->pushGui(new GuiScraperStart(mWindow));
}

void GuiMenu::openConfigInput()
{
	Window* window = mWindow;
	window->pushGui(new GuiMsgBox(window, _("ARE YOU SURE YOU WANT TO CONFIGURE THE INPUT?"), 
		_("YES"), [window] { window->pushGui(new GuiDetectDevice(window, false, nullptr)); }, 
		_("NO"), nullptr)
	);
}

void GuiMenu::addVersionInfo()
{
	std::string  buildDate = (Settings::getInstance()->getBool("Debug") ? std::string( "   (" + Utils::String::toUpper(PROGRAM_BUILT_STRING) + ")") : (""));

	auto theme = ThemeData::getMenuTheme();

	mVersion = std::make_shared<TextComponent>(mWindow);
	mVersion->setFont(theme->Footer.font);
	mVersion->setColor(theme->Footer.color);

	mVersion->setLineSpacing(0);

	std::string label;

	if (!ApiSystem::getInstance()->getVersion().empty())
	{
		if (ApiSystem::getInstance()->getApplicationName() == "ROCKNIX")
			label = "ROCKNIX " + ApiSystem::getInstance()->getVersion() + " (" + ApiSystem::getInstance()->getVersion(true) + ")";
		else
		{
			std::string aboutInfo = ApiSystem::getInstance()->getApplicationName() + " V" + ApiSystem::getInstance()->getVersion();
			label = aboutInfo + buildDate;
		}		
	}
		
	if (!label.empty())
	{
		if (Renderer::ScreenSettings::fullScreenMenus())
		{
			mMenu.setSubTitle(label);
			mMenu.addButton(_("BACK"), _("go back"), [&] { delete this; });
		}
		else
		{
			mVersion->setHorizontalAlignment(ALIGN_CENTER);
			mVersion->setVerticalAlignment(ALIGN_CENTER);
			mVersion->setText(label);
			mMenu.setButtonGrid(mVersion);
		}
	}
}

void GuiMenu::openScreensaverOptions() 
{
	mWindow->pushGui(new GuiGeneralScreensaverOptions(mWindow));
}

void GuiMenu::openCollectionSystemSettings() 
{
	if (ThreadedScraper::isRunning() || ThreadedHasher::isRunning())
	{
		mWindow->pushGui(new GuiMsgBox(mWindow, _("THIS FUNCTION IS DISABLED WHILE THE SCRAPER IS RUNNING")));
		return;
	}

	mWindow->pushGui(new GuiCollectionSystemsOptions(mWindow));
}

void GuiMenu::addEntry(const std::string& name, bool add_arrow, const std::function<void()>& func, const std::string iconName)
{
	auto theme = ThemeData::getMenuTheme();
	std::shared_ptr<Font> font = theme->Text.font;
	unsigned int color = theme->Text.color;

	ComponentListRow row;

	MenuComponent::addMenuIcon(mWindow, row, iconName);

	auto text = std::make_shared<TextComponent>(mWindow, name, font, color);
	row.addElement(text, true);

	if (EsLocale::isRTL())
		text->setHorizontalAlignment(Alignment::ALIGN_RIGHT);

	if (add_arrow)
	{
		std::shared_ptr<ImageComponent> bracket = makeArrow(mWindow);

		if (EsLocale::isRTL())
			bracket->setFlipX(true);

		row.addElement(bracket, false);
	}

	row.makeAcceptInputHandler(func);
	mMenu.addRow(row);
}

bool GuiMenu::input(InputConfig* config, Input input)
{
	if(GuiComponent::input(config, input))
		return true;

	if((config->isMappedTo(BUTTON_BACK, input) || config->isMappedTo("start", input)) && input.value != 0)
	{
		delete this;
		return true;
	}

	return false;
}

std::vector<HelpPrompt> GuiMenu::getHelpPrompts()
{
	std::vector<HelpPrompt> prompts;
	prompts.push_back(HelpPrompt("up/down", _("CHOOSE"))); 
	prompts.push_back(HelpPrompt(BUTTON_OK, _("SELECT"))); 
	prompts.push_back(HelpPrompt("start", _("CLOSE"), [&] { delete this; }));
	return prompts;
}

class ExitKidModeMsgBox : public GuiSettings
{
	public: ExitKidModeMsgBox(Window* window, const std::string& title, const std::string& text) : GuiSettings(window, title) { addEntry(text); }

	bool input(InputConfig* config, Input input) override
	{
		Window* window = mWindow;
		if (UIModeController::getInstance()->listen(config, input))
		{
			// window->pushGui(new GuiMsgBox(window, _("THE USER INTERFACE MODE IS NOW UNLOCKED"), _("OK")));
			return true;
		}

		return GuiComponent::input(config, input);
	}
};

void GuiMenu::exitKidMode()
{
	if (Settings::getInstance()->getString("UIMode") == "Basic")
		Settings::getInstance()->setString("UIMode", "Full");
	else
		mWindow->pushGui(new ExitKidModeMsgBox(mWindow, _("UNLOCK USER INTERFACE MODE"), _("ENTER THE CODE NOW TO UNLOCK")));
}

void GuiMenu::openSystemInformations()
{
	mWindow->pushGui(new GuiSystemInformation(mWindow));
}

void GuiMenu::openServicesSettings()
{
	auto s = new GuiSettings(mWindow, _("SERVICES").c_str());

	auto services = ApiSystem::getInstance()->getServices();
	for(unsigned int i = 0; i < services.size(); i++) {
	  auto service_enabled = std::make_shared<SwitchComponent>(mWindow);
	  service_enabled->setState(services[i].enabled);
	  s->addWithLabel(services[i].name, service_enabled);
	  service_enabled->setOnChangedCallback([services, i, service_enabled]()
	  {
	    ApiSystem::getInstance()->enableService(services[i].name, service_enabled->getState());
	  });
	}

	mWindow->pushGui(s);
}

void GuiMenu::openDmdSettings()
{
	auto s = new GuiSettings(mWindow, _("DMD").c_str());
	Window* window = mWindow;

	// server
	auto services = ApiSystem::getInstance()->getServices();
	std::string current_server = "";
	for(unsigned int i = 0; i < services.size(); i++) {
	  if(services[i].enabled) {
	    if(services[i].name == "dmd_real")      current_server = "dmd_real";
	    if(services[i].name == "dmd_simulator") current_server = "dmd_simulator";
	  }
	}
	auto server = std::make_shared< OptionListComponent<std::string> >(window, _("SERVER"), false);
	server->addRange({ { _("DISABLED"), "" }, { _("DMDSERVER (for real dmd)"), "dmd_real" }, { _("SIMULATOR (for web dmd)"), "dmd_simulator" } }, current_server);
	s->addWithDescription(_("SERVER"), _("dmd server"), server);

	// format
	auto format = std::make_shared< OptionListComponent<std::string> >(window, _("FORMAT"), false);
	std::string current_format = SystemConf::getInstance()->get("dmd.format");
	format->addRange({ { _("AUTO"), "" }, { "SD", "sd" }, { "HD", "hd" } }, current_format);
	s->addWithDescription(_("FORMAT"), _("dmd matrix size"), format);

	s->addGroup("ZEDMD");

	// zedmd.brightness
	auto zedmd_brightness = std::make_shared< OptionListComponent<std::string> >(window, _("BRIGHTNESS"), false);
	std::string current_zedmd_brightness = SystemConf::getInstance()->get("dmd.zedmd.brightness");
	zedmd_brightness->addRange({ { _("AUTO"), "" }, { "0", "0" }, { "1", "1" }, { "2", "2" }, { "3", "3" }, { "4", "4" }, { "5", "5" }, { "6", "6" }, { "7", "7" }, { "8", "8" }, { "9", "9" }, { "10", "10" }, { "11", "11" }, { "12", "12" }, { "13", "13" }, { "14", "14" }, { "15", "15" } }, current_zedmd_brightness);
	s->addWithLabel(_("BRIGHTNESS"), zedmd_brightness);

	s->addSaveFunc([window, server, format, zedmd_brightness, current_server, current_format, current_zedmd_brightness] {
	  bool needRestart = false;
	  bool needSave    = false;

	  if(current_format != format->getSelected()) {
	    SystemConf::getInstance()->set("dmd.format", format->getSelected());
	    needSave = true;
	  }
	  if(current_zedmd_brightness != zedmd_brightness->getSelected()) {
	    SystemConf::getInstance()->set("dmd.zedmd.brightness", zedmd_brightness->getSelected());
	    needRestart = true;
	    needSave = true;
	  }

	  if(server->getSelected() != current_server) {
	    needRestart = true;
	  }

	  if(needSave) {
	    SystemConf::getInstance()->saveSystemConf();
	  }

	  if(needRestart) {
	    bool stopped = false;
	    bool started = false;

	    // stop the existing server
	    if(current_server != "") {
	      ApiSystem::getInstance()->enableService(current_server, false);
	      stopped = true;
	    }
	    // start the new server
	    if(server->getSelected() != "") {
	      ApiSystem::getInstance()->enableService(server->getSelected(), true);
	      started = true;
	    }

	    if(stopped && !started) {
	      window->displayNotificationMessage(_U("\uF011  ") + _("DMDSERVER stopped"));
	    } else if(stopped && started) {
	      window->displayNotificationMessage(_U("\uF011  ") + _("DMDSERVER restarted"));
	    } else if(!stopped && started) {
	      window->displayNotificationMessage(_U("\uF011  ") + _("DMDSERVER started"));
	    }
	  }
	});

	window->pushGui(s);
}

void GuiMenu::openMultiScreensSettings()
{
	auto s = new GuiSettings(mWindow, _("MULTISCREENS").c_str());
	Window* window = mWindow;

#ifdef BATOCERA
	s->addGroup(_("BACKGLASS / INFORMATION SCREEN"));
	
	// video device2
	std::vector<std::string> availableVideo2 = ApiSystem::getInstance()->getAvailableVideoOutputDevices();
	if (availableVideo2.size())
	{
	        if (ApiSystem::getInstance()->isScriptingSupported(ApiSystem::BACKGLASS)) {
			// theme
			auto themes = ApiSystem::getInstance()->backglassThemes();
			auto selectedTheme = SystemConf::getInstance()->get("backglass.theme");
			auto theme = std::make_shared<OptionListComponent<std::string> >(mWindow, _("THEME"), false);
			
			std::vector<std::string> themeList;
			for (auto it = themes.begin(); it != themes.end(); it++)
			  themeList.push_back(*it);
			std::sort(themeList.begin(), themeList.end(), [](const std::string& a, const std::string& b) -> bool { return Utils::String::toLower(a).compare(Utils::String::toLower(b)) < 0; });

			theme->add(_("AUTO"), "auto", selectedTheme == "" || selectedTheme == "auto");
			for (auto themeName : themeList)
			  theme->add(themeName, themeName, themeName == selectedTheme);
			
			s->addWithLabel(_("THEME"), theme);
			s->addSaveFunc([theme]
			{
			  std::string oldTheme = SystemConf::getInstance()->get("backglass.theme");
			  if (oldTheme != theme->getSelected()) {
			    SystemConf::getInstance()->set("backglass.theme", theme->getSelected());
			    SystemConf::getInstance()->saveSystemConf();
			    ApiSystem::getInstance()->restartBackglass();
			  }
			});
		}

		auto optionsVideo2 = std::make_shared<OptionListComponent<std::string> >(mWindow, _("VIDEO OUTPUT"), false);
		std::string currentDevice2 = SystemConf::getInstance()->get("global.videooutput2");
		std::string currentDevice = SystemConf::getInstance()->get("global.videooutput");
		if (currentDevice2.empty()) currentDevice2 = "auto";

		bool vfound = false;
		for (auto it = availableVideo2.begin(); it != availableVideo2.end(); it++)
		{
		        if(currentDevice == (*it)) continue; // ignore the device of the first screen
			optionsVideo2->add((*it), (*it), currentDevice2 == (*it));
			if (currentDevice2 == (*it))
				vfound = true;
		}

		if (!vfound && currentDevice2 != "none")
			optionsVideo2->add(currentDevice2, currentDevice2, true);
		// add the none value
		optionsVideo2->add(_("NONE"), "none", currentDevice2 == "none");

		s->addWithLabel(_("VIDEO OUTPUT"), optionsVideo2);
		s->addSaveFunc([this, optionsVideo2, currentDevice2, s] 
		{
			if (optionsVideo2->changed()) 
			{
				SystemConf::getInstance()->set("global.videooutput2", optionsVideo2->getSelected());
				SystemConf::getInstance()->saveSystemConf();
				s->setVariable("exitreboot", true);
			}
		});

		// video resolution2
		if (ApiSystem::getInstance()->isScriptingSupported(ApiSystem::RESOLUTION)) {
		  auto videoModeOptionList2 = createVideoResolutionModeOptionList(mWindow, "es", "resolution2", optionsVideo2->getSelected() == "auto" ? "none" : optionsVideo2->getSelected());
		  s->addWithDescription(_("VIDEO MODE"), _("Sets the display's resolution."), videoModeOptionList2);
		  s->addSaveFunc([this, videoModeOptionList2, s] {
		    if(videoModeOptionList2->changed()) {
		      SystemConf::getInstance()->set("es.resolution2", videoModeOptionList2->getSelected());
		      SystemConf::getInstance()->saveSystemConf();
		      s->setVariable("exitreboot", true);
		    }
		  });
		}

		// video rotation2
		auto optionsRotation2 = std::make_shared<OptionListComponent<std::string> >(mWindow, _("ROTATION"), false);

		std::string selectedRotation2 = SystemConf::getInstance()->get("display.rotate2");
		if (selectedRotation2.empty())
		  selectedRotation2 = "auto";

		optionsRotation2->add(_("AUTO"),          "auto", selectedRotation2 == "auto");
		optionsRotation2->add(_("0 DEGREES"),        "0", selectedRotation2 == "0");
		optionsRotation2->add(_("90 DEGREES"),       "1", selectedRotation2 == "1");
		optionsRotation2->add(_("180 DEGREES"),      "2", selectedRotation2 == "2");
		optionsRotation2->add(_("270 DEGREES"),      "3", selectedRotation2 == "3");

		s->addWithLabel(_("SCREEN ROTATION"), optionsRotation2);

		s->addSaveFunc([this, optionsRotation2, selectedRotation2, s]
		{
		  if (optionsRotation2->changed()) {
		    SystemConf::getInstance()->set("display.rotate2", optionsRotation2->getSelected());
		    SystemConf::getInstance()->saveSystemConf();
		    s->setVariable("exitreboot", true);
		  }
		});
	}

	s->addGroup(_("DMD SCREEN"));

	// video device3
	std::vector<std::string> availableVideo3 = ApiSystem::getInstance()->getAvailableVideoOutputDevices();
	if (availableVideo3.size())
	{
		auto optionsVideo3 = std::make_shared<OptionListComponent<std::string> >(mWindow, _("VIDEO OUTPUT"), false);
		std::string currentDevice3 = SystemConf::getInstance()->get("global.videooutput3");
		std::string currentDevice = SystemConf::getInstance()->get("global.videooutput");
		if (currentDevice3.empty()) currentDevice3 = "auto";

		bool vfound = false;
		for (auto it = availableVideo3.begin(); it != availableVideo3.end(); it++)
		{
		        if(currentDevice == (*it)) continue; // ignore the device of the first screen
			optionsVideo3->add((*it), (*it), currentDevice3 == (*it));
			if (currentDevice3 == (*it))
				vfound = true;
		}

		if (!vfound)
			optionsVideo3->add(currentDevice3, currentDevice3, true);

		s->addWithLabel(_("VIDEO OUTPUT"), optionsVideo3);
		s->addSaveFunc([this, optionsVideo3, currentDevice3, s] 
		{
			if (optionsVideo3->changed()) 
			{
				SystemConf::getInstance()->set("global.videooutput3", optionsVideo3->getSelected());
				SystemConf::getInstance()->saveSystemConf();
				s->setVariable("exitreboot", true);
			}
		});

		// video resolution3
		if (ApiSystem::getInstance()->isScriptingSupported(ApiSystem::RESOLUTION)) {
		  auto videoModeOptionList3 = createVideoResolutionModeOptionList(mWindow, "es", "resolution3", optionsVideo3->getSelected() == "auto" ? "none" : optionsVideo3->getSelected());
		  s->addWithDescription(_("VIDEO MODE"), _("Sets the display's resolution."), videoModeOptionList3);
		  s->addSaveFunc([this, videoModeOptionList3, s] {
		    if(videoModeOptionList3->changed()) {
		      SystemConf::getInstance()->set("es.resolution3", videoModeOptionList3->getSelected());
		      SystemConf::getInstance()->saveSystemConf();
		      s->setVariable("exitreboot", true);
		    }
		  });
		}

		// video rotation3
		auto optionsRotation3 = std::make_shared<OptionListComponent<std::string> >(mWindow, _("ROTATION"), false);

		std::string selectedRotation3 = SystemConf::getInstance()->get("display.rotate3");
		if (selectedRotation3.empty())
		  selectedRotation3 = "auto";

		optionsRotation3->add(_("AUTO"),          "auto", selectedRotation3 == "auto");
		optionsRotation3->add(_("0 DEGREES"),        "0", selectedRotation3 == "0");
		optionsRotation3->add(_("90 DEGREES"),       "1", selectedRotation3 == "1");
		optionsRotation3->add(_("180 DEGREES"),      "2", selectedRotation3 == "2");
		optionsRotation3->add(_("270 DEGREES"),      "3", selectedRotation3 == "3");

		s->addWithLabel(_("SCREEN ROTATION"), optionsRotation3);

		s->addSaveFunc([this, optionsRotation3, selectedRotation3, s]
		{
		  if (optionsRotation3->changed()) 
		    {
		      SystemConf::getInstance()->set("display.rotate3", optionsRotation3->getSelected());
		      SystemConf::getInstance()->saveSystemConf();
		      s->setVariable("exitreboot", true);
		    }
		});
	}
#endif

	s->onFinalize([s, window]
	{
	  if (s->getVariable("exitreboot") && Settings::getInstance()->getBool("ExitOnRebootRequired"))
	    {
	      Utils::Platform::quitES(Utils::Platform::QuitMode::QUIT);
	      return;
	    }
	});

	window->pushGui(s);
}

bool GuiMenu::checkNetwork()
{
	if (ApiSystem::getInstance()->getIpAddress() == "NOT CONNECTED")
	{
		mWindow->pushGui(new GuiMsgBox(mWindow, _("YOU ARE NOT CONNECTED TO A NETWORK"), _("OK"), nullptr));
		return false;
	}

	return true;
}

void GuiMenu::openRetroachievementsSettings()
{
	mWindow->pushGui(new GuiRetroAchievementsSettings(mWindow));
}

void GuiMenu::openNetplaySettings()
{
	mWindow->pushGui(new GuiNetPlaySettings(mWindow));	
}

void GuiMenu::openAnalogSticksLedControls()
{
	mWindow->pushGui(new GuiAnalogSticksLedControls(mWindow));	
}

void GuiMenu::addDecorationSetOptionListComponent(Window* window, GuiSettings* parentWindow, const std::vector<DecorationSetInfo>& sets, const std::string& configName)
{
	auto decorations = std::make_shared<OptionListComponent<std::string> >(window, _("DECORATION SET"), false);
	decorations->setRowTemplate([window, sets](std::string data, ComponentListRow& row) { createDecorationItemTemplate(window, sets, data, row); });

	std::vector<std::string> items = { _("AUTO"), _("NONE") };
	for (auto set : sets)
		items.push_back(set.name);

	std::string bezel = SystemConf::getInstance()->get(configName + ".bezel");

	for (auto item : items)
		decorations->add(item, item, (bezel == item) || (bezel == "none" && item == _("NONE")) || (bezel == "" && item == _("AUTO")));

	if (!decorations->hasSelection())
		decorations->selectFirstItem();

	parentWindow->addWithLabel(_("DECORATION SET"), decorations);
	parentWindow->addSaveFunc([decorations, configName]
	{
		SystemConf::getInstance()->set(configName + ".bezel", decorations->getSelected() == _("NONE") ? "none" : decorations->getSelected() == _("AUTO") ? "" : decorations->getSelected());
	});
}



void GuiMenu::addFeatureItem(Window* window, GuiSettings* settings, const CustomFeature& feat, const std::string& configName, const std::string& system, const std::string& emulator, const std::string& core)
{	
	if (feat.preset == "hidden")
		return;

	std::string storageName = configName + "." + feat.value;
	
	if (configName == "global" && Utils::String::startsWith(feat.value, configName + "."))
		storageName = feat.value;
			
	if (feat.preset == "input")
	{
		settings->addInputTextConfigRow(pgettext("game_options", feat.name.c_str()), storageName, false);
		return;
	}
	
	if (feat.preset == "password")
	{
		settings->addInputTextConfigRow(pgettext("game_options", feat.name.c_str()), storageName, true);
		return;
	}
	
	if (feat.preset == "image")
	{
		settings->addFileBrowser(pgettext("game_options", feat.name.c_str()), storageName, GuiFileBrowser::IMAGES);
		return;
	}

	if (feat.preset == "video")
	{
		settings->addFileBrowser(pgettext("game_options", feat.name.c_str()), storageName, GuiFileBrowser::VIDEO);
		return;
	}

	if (feat.preset == "folder")
	{
		settings->addFileBrowser(pgettext("game_options", feat.name.c_str()), storageName, GuiFileBrowser::DIRECTORY);
		return;
	}

	if (feat.preset == "document")
	{
		settings->addFileBrowser(pgettext("game_options", feat.name.c_str()), storageName, GuiFileBrowser::MANUALS);
		return;
	}

	if (feat.preset == "files")
	{
		settings->addFileBrowser(pgettext("game_options", feat.name.c_str()), storageName, GuiFileBrowser::FILES);
		return;
	}

	std::string storedValue = SystemConf::getInstance()->get(storageName);
	
	std::string inheritedValue;
	if (!Utils::String::startsWith(storageName, "global."))
	{
		std::string systemSetting = storageName;

		bool querySystemSetting = false;

		// Look if we are using a "per-game" setting, then compute the system setting name
		auto gameInfoStart = storageName.find("[\"");
		if (gameInfoStart != std::string::npos)
		{
			auto gameInfoEnd = storageName.find("\"]");
			if (gameInfoEnd != std::string::npos)
			{
				systemSetting = storageName.substr(0, gameInfoStart) + storageName.substr(gameInfoEnd + 2);
				querySystemSetting = true;
			}
		}
	
		// First find the global option
		auto dotPos = systemSetting.find(".");
		if (dotPos != std::string::npos)
		{
			std::string globalSetting = "global." + systemSetting.substr(dotPos + 1);
			std::string globalStoredValue = SystemConf::getInstance()->get(globalSetting);
			if (!globalStoredValue.empty() && globalStoredValue != "auto" && globalStoredValue != storedValue)
				inheritedValue = globalStoredValue;
		}

		// Then take the system option
		if (querySystemSetting)
		{
			std::string systemStoredValue = SystemConf::getInstance()->get(systemSetting);
			if (!systemStoredValue.empty() && systemStoredValue != "auto" && systemStoredValue != storedValue)
				inheritedValue = systemStoredValue;
		}
	}

	if (feat.preset == "switch" || feat.preset == "switch_default_off")
	{
		auto switchComponent = std::make_shared<SwitchComponent>(window);
		switchComponent->setState(storedValue == "1");

		if (!feat.description.empty())
			settings->addWithDescription(pgettext("game_options", feat.name.c_str()), pgettext("game_options", feat.description.c_str()), switchComponent);
		else
			settings->addWithLabel(pgettext("game_options", feat.name.c_str()), switchComponent);

		settings->addSaveFunc([storageName, switchComponent] { SystemConf::getInstance()->set(storageName, switchComponent->getState() ? "1" : ""); });
		return;
	}

	if (feat.preset == "switchauto")
	{
		auto switchComponent = std::make_shared<SwitchComponent>(window);
		switchComponent->setHasAuto(true);
		switchComponent->setAutoState(storedValue == "");
		switchComponent->setState(storedValue == "1");

		if (!feat.description.empty())
			settings->addWithDescription(pgettext("game_options", feat.name.c_str()), pgettext("game_options", feat.description.c_str()), switchComponent);
		else
			settings->addWithLabel(pgettext("game_options", feat.name.c_str()), switchComponent);

		settings->addSaveFunc([storageName, switchComponent] { SystemConf::getInstance()->set(storageName, switchComponent->getAutoState() ? "" : (switchComponent->getState() ? "1" : "0")); });
		return;
	}

	if (feat.preset == "switchon" || feat.preset == "switch_default_on")
	{
		auto switchComponent = std::make_shared<SwitchComponent>(window);
		switchComponent->setState(storedValue != "0");

		if (!feat.description.empty())
			settings->addWithDescription(pgettext("game_options", feat.name.c_str()), pgettext("game_options", feat.description.c_str()), switchComponent);
		else
			settings->addWithLabel(pgettext("game_options", feat.name.c_str()), switchComponent);

		settings->addSaveFunc([storageName, switchComponent] { SystemConf::getInstance()->set(storageName, switchComponent->getState() ? "" : "0"); });
		return;
	}

	if (feat.preset == "switchoff" || feat.preset == "switch_default_off_reverse_value")
	{
		auto switchComponent = std::make_shared<SwitchComponent>(window);
		switchComponent->setState(storedValue != "1");

		if (!feat.description.empty())
			settings->addWithDescription(pgettext("game_options", feat.name.c_str()), pgettext("game_options", feat.description.c_str()), switchComponent);
		else
			settings->addWithLabel(pgettext("game_options", feat.name.c_str()), switchComponent);

		settings->addSaveFunc([storageName, switchComponent] { SystemConf::getInstance()->set(storageName, switchComponent->getState() ? "" : "1"); });
		return;
	}

	if (feat.preset == "slider")
	{
		std::vector<std::string> tokens = Utils::String::split(feat.preset_parameters, ' ');

		float slider_from    =   0.0f;
		float slider_to      = 100.0f;
		float slider_step    =   1.0f;
		float slider_default =   0.0f;
		std::string slider_suffix = "";

		if (tokens.size() >= 1) slider_from    = Utils::String::toFloat(tokens.at(0));
		if (tokens.size() >= 2) slider_to      = Utils::String::toFloat(tokens.at(1));
		if (tokens.size() >= 3) slider_step    = Utils::String::toFloat(tokens.at(2));
		if (tokens.size() >= 4) slider_default = Utils::String::toFloat(tokens.at(3));
		if (tokens.size() >= 5) slider_suffix  = tokens.at(4);

		auto sliderComponent = std::make_shared<SliderComponent>(window, slider_from, slider_to, slider_step, slider_suffix);
		if(storedValue == "") {
		  sliderComponent->setValue(slider_default);
		} else {
		  sliderComponent->setValue(Utils::String::toFloat(storedValue));
		}

		if (!feat.description.empty())
			settings->addWithDescription(pgettext("game_options", feat.name.c_str()), pgettext("game_options", feat.description.c_str()), sliderComponent);
		else
			settings->addWithLabel(pgettext("game_options", feat.name.c_str()), sliderComponent);

		settings->addSaveFunc([storageName, sliderComponent] { SystemConf::getInstance()->set(storageName, std::to_string(sliderComponent->getValue())); });
		return;
	}

	if (feat.preset == "sliderauto")
	{
		std::vector<std::string> tokens = Utils::String::split(feat.preset_parameters, ' ');
		float slider_from = 0.0f;
		float slider_to = 100.0f;
		float slider_step = 1.0f;
		std::string slider_suffix = "";

		// Parse parameters from the preset
		if (tokens.size() >= 1) slider_from = Utils::String::toFloat(tokens.at(0));
		if (tokens.size() >= 2) slider_to = Utils::String::toFloat(tokens.at(1));
		if (tokens.size() >= 3) slider_step = Utils::String::toFloat(tokens.at(2));
		if (tokens.size() >= 4) slider_suffix = tokens.at(3);

		auto sliderComponent = std::make_shared<SliderComponent>(window, slider_from, slider_to, slider_step, slider_suffix, true);

		if (storedValue.empty())
		{
			// Set to AUTO if no saved value exists
			sliderComponent->setAuto(true);
		}
		else
		{
			// Set to the stored value
			sliderComponent->setValue(Utils::String::toFloat(storedValue));
		}

		// Add the slider to the settings menu
		if (!feat.description.empty())
			settings->addWithDescription(pgettext("game_options", feat.name.c_str()), pgettext("game_options", feat.description.c_str()), sliderComponent);
		else
			settings->addWithLabel(pgettext("game_options", feat.name.c_str()), sliderComponent);

		// Save the slider value
		settings->addSaveFunc([storageName, sliderComponent] {
			float value = sliderComponent->getValue();

			// If the value is AUTO, save an empty string
			if (sliderComponent->getAuto())
			{
				SystemConf::getInstance()->set(storageName, "");
			}
			else
			{
				// Save the actual slider value
				SystemConf::getInstance()->set(storageName, std::to_string(value));
			}
			});

		return;
	}

	auto item = std::make_shared<OptionListComponent<std::string>>(window, pgettext("game_options", feat.name.c_str()));

	if (feat.preset == "shaders" || feat.preset == "shaderset")
	{
		item->add(_("AUTO"), "auto", storedValue.empty() || storedValue == "auto");

#if !defined(ROCKNIX)
		auto shaders = ApiSystem::getInstance()->getShaderList(configName != "global" ? system : "", configName != "global" ? emulator : "", configName != "global" ? core : "");
		if (shaders.size() > 0)
		{
#endif
			item->add(_("NONE"), "none", storedValue == "none");

#if !defined(ROCKNIX)
			for (auto shader : shaders)
			  item->add(pgettext("game_options", Utils::String::toUpper(shader).c_str()), shader, storedValue == shader);
		}
#else
			std::string shader;
			for(std::stringstream ss(Utils::Platform::GetShOutput(R"(/usr/bin/getshaders)")); getline(ss, shader, ','); )
				item->add(pgettext("game_options", Utils::String::toUpper(shader).c_str()), shader, storedValue == shader);
#endif
	}
	else if (feat.preset == "videofilters")
	{
		item->add(_("AUTO"), "auto", storedValue.empty() || storedValue == "auto");

#if !defined(ROCKNIX)
		auto videofilters = ApiSystem::getInstance()->getVideoFilterList(configName != "global" ? system : "", configName != "global" ? emulator : "", configName != "global" ? core : "");
		if (videofilters.size() > 0)
		{
#endif
			item->add(_("NONE"), "none", storedValue == "none");

#if !defined(ROCKNIX)
			for (auto videofilter : videofilters)
				item->add(pgettext("game_options", Utils::String::toUpper(videofilter).c_str()), videofilter, storedValue == videofilter);
		}
#else
			std::string videofilter;
			for(std::stringstream ss(Utils::Platform::GetShOutput(R"(/usr/bin/getfilters)")); getline(ss, videofilter, ','); )
				item->add(pgettext("game_options", Utils::String::toUpper(videofilter).c_str()), videofilter, storedValue == videofilter);
#endif
	}
	else if (feat.preset == "decorations" || feat.preset == "bezel")
	{
		item->add(_("AUTO"), "auto", storedValue.empty() || storedValue == "auto");

		auto sets = GuiMenu::getDecorationsSets(ViewController::get()->getState().getSystem());
		if (sets.size() > 0)
		{
			item->setRowTemplate([window, sets](std::string data, ComponentListRow& row) { createDecorationItemTemplate(window, sets, data, row); });
			item->add(_("NONE"), "none", storedValue == "none");

			for (auto set : sets)
				item->add(set.name, set.name, storedValue == set.name);
		}
	}
	else if (feat.preset == "videomodes" || feat.preset == "videomode")
	{
		item->add(_("AUTO"), "auto", storedValue.empty() || storedValue == "auto");

		auto modes = ApiSystem::getInstance()->getVideoModes();
		for (auto videoMode : modes)
		{
			std::vector<std::string> tokens = Utils::String::split(videoMode, ':');
			if (tokens.size() == 0)
				continue;

			std::string vname;
			for (unsigned int i = 1; i < tokens.size(); i++)
			{
				if (i > 1)
					vname += ":";

				vname += tokens.at(i);
			}

			item->add(_(vname.c_str()), tokens.at(0), storedValue == tokens.at(0));
		}
	}
	else if (feat.preset == "runners")
	{
		item->add(_("AUTO"), "auto", storedValue.empty() || storedValue == "auto");

		auto runners = ApiSystem::getInstance()->getCustomRunners();
		for (auto customRunner : runners)
		{
			item->add(_(customRunner.c_str()), customRunner, storedValue == customRunner);
		}
	}
	else
	{
		item->add(_("AUTO"), "", storedValue.empty() || storedValue == "auto");

		for (auto fval : feat.choices)
			item->add(pgettext("game_options", fval.name.c_str()), fval.value, storedValue == fval.value);
	}

	if (!item->hasSelection())
		item->selectFirstItem();

	std::string desc = pgettext("game_options", feat.description.c_str());

	if (!inheritedValue.empty())
	{
		auto displayName = item->getItemDisplayName(inheritedValue);
		if (!displayName.empty())
		{
			if (desc.empty())
				desc = _("Current setting") + " : " + displayName;
			else
				desc = desc + "\r\n" + _("Current setting") + " : " + displayName;
		}
	}

	if (!desc.empty())
		settings->addWithDescription(pgettext("game_options", feat.name.c_str()), desc, item);
	else
		settings->addWithLabel(pgettext("game_options", feat.name.c_str()), item);

	settings->addSaveFunc([item, storageName] { SystemConf::getInstance()->set(storageName, item->getSelected()); });
}

static std::string getFeatureMenuDescription(const std::string& configName, const VectorEx<CustomFeature>& items)
{
	std::string description;

	for (auto item : items)
	{
		std::string storageName = configName + "." + item.value;
		std::string storedValue = SystemConf::getInstance()->get(storageName);
		if (!storedValue.empty())
		{
			std::string text = pgettext("game_options", item.name.c_str());

			for (auto ch : item.choices)
			{
				if (ch.value == storedValue)
				{
					storedValue = ch.name;
					break;
				}
			}

			if (item.preset == "switchoff" || item.preset == "switch_default_off_reverse_value")
			{
				if (storedValue == "0")
					storedValue = _("ON");
				else if (storedValue == "1")
					storedValue = _("OFF");
			}
			else if (Utils::String::startsWith(item.preset, "switch"))
			{
				if (storedValue == "0")
					storedValue = _("OFF");
				else if (storedValue == "1")
					storedValue = _("ON");
			}

			text += " : " + Utils::String::toUpper(storedValue);

			if (description.empty())
				description = text;
			else
				description = description + "\r\n" + text;
		}
	}

	return description;
}


void GuiMenu::addFeatures(const VectorEx<CustomFeature>& features, Window* window, GuiSettings* settings, const std::string& configName, const std::string& system, const std::string& emulator, const std::string& core, const std::string& defaultGroupName, bool addDefaultGroupOnlyIfNotFirst)
{
	bool firstGroup = true;
	
	auto groups = features.groupBy([](auto x) { return x.group; });
	for (auto group : groups)
	{
		settings->removeLastRowIfGroup();

		if (!group.first.empty())
			settings->addGroup(pgettext("game_options", group.first.c_str()));
		else if (!defaultGroupName.empty())
		{
			if (!addDefaultGroupOnlyIfNotFirst || !firstGroup)
				settings->addGroup(defaultGroupName); // _("DEFAULT GLOBAL SETTINGS")
		}

		firstGroup = false;

		std::set<std::string> processed;

		for (auto feat : group.second)
		{
			if (feat.submenu.empty())
			{
				addFeatureItem(window, settings, feat, configName, system, emulator, core);
				continue;
			}

			if (processed.find(feat.submenu) != processed.cend())
				continue;

			processed.insert(feat.submenu);

			auto items = features.where([feat](auto x) { return x.preset != "hidden" && x.submenu == feat.submenu; });
			if (items.size() > 0)
			{
				std::string label = Utils::String::toUpper(pgettext("game_options", feat.submenu.c_str()));
				std::string description = getFeatureMenuDescription(configName, items);

				std::shared_ptr<MultiLineMenuEntry> entry = std::make_shared<MultiLineMenuEntry>(window, label, description, true);

				ComponentListRow row;
				row.addElement(entry, true);

				auto arrow = makeArrow(window);
				if (EsLocale::isRTL()) arrow->setFlipX(true);
				row.addElement(arrow, false);

				row.makeAcceptInputHandler([window, configName, feat, items, system, emulator, core, settings, entry]
				{
					GuiSettings* groupSettings = new GuiSettings(window, pgettext("game_options", feat.submenu.c_str()));

					for (auto feat : items)
						addFeatureItem(window, groupSettings, feat, configName, system, emulator, core);

					groupSettings->addSaveFunc([settings, entry, configName, items]
					{
						if (entry != nullptr)
						{
							std::string newDesc = getFeatureMenuDescription(configName, items);
							if (newDesc != entry->getDescription())
							{
								entry->setDescription(newDesc);
								settings->updateSize();
							}
						}
					});

					window->pushGui(groupSettings);
				});

				settings->addRow(row);

				/*
				settings->addEntry(pgettext("game_options", feat.submenu.c_str()), true, [window, configName, feat, items, system, emulator, core]
				{
					GuiSettings* groupSettings = new GuiSettings(window, pgettext("game_options", feat.submenu.c_str()));

					for (auto feat : items)
						addFeatureItem(window, groupSettings, feat, configName, system, emulator, core);

					window->pushGui(groupSettings);
				});*/
			}
		}
	}
}

void GuiMenu::openMissingBiosSettings()
{
	GuiBios::show(mWindow);
}

void GuiMenu::updateGameLists(Window* window, bool confirm)
{
	if (ThreadedScraper::isRunning())
	{
		window->pushGui(new GuiMsgBox(window, _("SCRAPER IS RUNNING. DO YOU WANT TO STOP IT?"),
			_("YES"), [] { ThreadedScraper::stop(); }, 
			_("NO"), nullptr));

		return;
	}

	if (ThreadedHasher::isRunning())
	{
		window->pushGui(new GuiMsgBox(window, _("GAME HASHING IS RUNNING. DO YOU WANT TO STOP IT?"),
			_("YES"), [] { ThreadedHasher::stop(); },
			_("NO"), nullptr));

		return;
	}
	
	if (!confirm)
	{
		ViewController::reloadAllGames(window, true, true);
		return;
	}

	window->pushGui(new GuiMsgBox(window, _("REALLY UPDATE GAMELISTS?"), _("YES"), [window]
		{
			Scripting::fireEvent("update-gamelists");
			ViewController::reloadAllGames(window, true, true, true);
		}, 
		_("NO"), nullptr));
}

void GuiMenu::openSystemEmulatorSettings(SystemData* system)
{
	auto theme = ThemeData::getMenuTheme();

	GuiSettings* s = new GuiSettings(mWindow, system->getFullName().c_str());

	auto emul_choice = std::make_shared<OptionListComponent<std::string>>(mWindow, _("Emulator"), false);
	auto core_choice = std::make_shared<OptionListComponent<std::string>>(mWindow, _("Core"), false);

	std::string currentEmul = system->getEmulator(false);
	std::string defaultEmul = system->getDefaultEmulator();

	emul_choice->add(_("AUTO"), "", false);

	bool found = false;
	for (auto emul : system->getEmulators())
	{
		if (emul.name == currentEmul)
			found = true;

		emul_choice->add(emul.name, emul.name, emul.name == currentEmul);
	}

	if (!found)
		emul_choice->selectFirstItem();

	ComponentListRow row;
	row.addElement(std::make_shared<TextComponent>(mWindow, Utils::String::toUpper(_("Emulator")), theme->Text.font, theme->Text.color), true);
	row.addElement(emul_choice, false);

	s->addRow(row);

	emul_choice->setSelectedChangedCallback([this, system, core_choice](std::string emulatorName)
	{
		std::string currentCore = system->getCore(false);
		std::string defaultCore = system->getDefaultCore(emulatorName);

		core_choice->clear();	
		core_choice->add(_("AUTO"), "", false);

		bool found = false;

		for (auto& emulator : system->getEmulators())
		{
			if (emulatorName != emulator.name)
				continue;
			
			for (auto core : emulator.cores)
			{
				core_choice->add(core.name, core.name, currentCore == core.name);
				if (currentCore == core.name)
					found = true;
			}			
		}
	
		if (!found)
			core_choice->selectFirstItem();
		else
			core_choice->invalidate();
	});

	row.elements.clear();
	row.addElement(std::make_shared<TextComponent>(mWindow, Utils::String::toUpper(_("Core")), theme->Text.font, theme->Text.color), true);
	row.addElement(core_choice, false);
	s->addRow(row);

	// force change event to load core list
	emul_choice->invalidate();


	s->addSaveFunc([system, emul_choice, core_choice]
	{
		Settings::getInstance()->setString(system->getName() + ".emulator", emul_choice->getSelected());
		Settings::getInstance()->setString(system->getName() + ".core", core_choice->getSelected());
	});

	mWindow->pushGui(s);
}

void GuiMenu::openEmulatorSettings()
{
	GuiSettings* configuration = new GuiSettings(mWindow, _("EMULATOR SETTINGS").c_str());

	Window* window = mWindow;

	// For each activated system
	for (auto system : SystemData::sSystemVector)
	{
		if (system->isCollection())
			continue;

		if (system->getEmulators().size() == 0)
			continue;

		if (system->getEmulators().size() == 1 && system->getEmulators().cbegin()->cores.size() <= 1)
			continue;

		configuration->addEntry(system->getFullName(), true, [this, system] { openSystemEmulatorSettings(system); });
	}

	window->pushGui(configuration);
}

struct ThemeConfigOption
{
	std::string defaultSettingName;
	std::string subset;
	std::shared_ptr<OptionListComponent<std::string>> component;
};

void GuiMenu::openThemeConfiguration(Window* mWindow, GuiComponent* s, std::shared_ptr<OptionListComponent<std::string>> theme_set, const std::string systemTheme)
{
	if (theme_set != nullptr && Settings::getInstance()->getString("ThemeSet") != theme_set->getSelected())
	{
		mWindow->pushGui(new GuiMsgBox(mWindow, _("YOU MUST APPLY THE THEME BEFORE EDITING ITS CONFIGURATION"), _("OK")));
		return;
	}

	Window* window = mWindow;

	auto system = ViewController::get()->getState().getSystem();
	auto theme = system->getTheme();

	auto themeconfig = new GuiSettings(mWindow, (systemTheme.empty() ? _("THEME CONFIGURATION") : _("VIEW CUSTOMIZATION")).c_str());

	auto themeSubSets = theme->getSubSets();

	std::string viewName;
	bool showGridFeatures = true;
	if (!systemTheme.empty())
	{
		auto glv = ViewController::get()->getGameListView(system);
		viewName = glv->getName();
		std::string baseType = theme->getCustomViewBaseType(viewName);

		showGridFeatures = (viewName == "grid" || baseType == "grid");
	}

	// gamelist_style
	std::shared_ptr<OptionListComponent<std::string>> gamelist_style = nullptr;

	if (systemTheme.empty() || showGridFeatures && system != NULL && theme->hasView("grid"))
		themeconfig->addGroup(_("GAMELIST STYLE"));

	if (systemTheme.empty())
	{
		gamelist_style = std::make_shared< OptionListComponent<std::string> >(mWindow, _("GAMELIST VIEW STYLE"), false);

		std::vector<std::pair<std::string, std::string>> styles;
		styles.push_back(std::pair<std::string, std::string>("automatic", _("automatic")));

		bool showViewStyle = true;

		if (system != NULL)
		{
			auto mViews = theme->getViewsOfTheme();

			showViewStyle = mViews.size() > 1;

			for (auto it = mViews.cbegin(); it != mViews.cend(); ++it)
			{
				if (it->first == "basic" || it->first == "detailed" || it->first == "grid" || it->first == "video" || it->first == "gamecarousel")
					styles.push_back(std::pair<std::string, std::string>(it->first, _(it->first.c_str())));
				else
					styles.push_back(*it);
			}
		}
		else
		{
			styles.push_back(std::pair<std::string, std::string>("basic", _("basic")));
			styles.push_back(std::pair<std::string, std::string>("detailed", _("detailed")));
		}

		auto viewPreference = systemTheme.empty() ? Settings::getInstance()->getString("GamelistViewStyle") : system->getSystemViewMode();
		if (!theme->hasView(viewPreference))
			viewPreference = "automatic";

		for (auto it = styles.cbegin(); it != styles.cend(); it++)
			gamelist_style->add(it->second, it->first, viewPreference == it->first);

		if (!gamelist_style->hasSelection())
			gamelist_style->selectFirstItem();

		if (showViewStyle)
			themeconfig->addWithLabel(_("GAMELIST VIEW STYLE"), gamelist_style);
	}

	// Default grid size
	std::shared_ptr<OptionListComponent<std::string>> mGridSize = nullptr;
	if (showGridFeatures && system != NULL && theme->hasView("grid"))
	{
		Vector2f gridOverride =
			systemTheme.empty() ? Vector2f::parseString(Settings::getInstance()->getString("DefaultGridSize")) :
			system->getGridSizeOverride();

		auto ovv = std::to_string((int)gridOverride.x()) + "x" + std::to_string((int)gridOverride.y());

		mGridSize = std::make_shared<OptionListComponent<std::string>>(mWindow, _("DEFAULT GRID SIZE"), false);

		bool found = false;
		for (auto it = GuiGamelistOptions::gridSizes.cbegin(); it != GuiGamelistOptions::gridSizes.cend(); it++)
		{
			bool sel = (gridOverride == Vector2f(0, 0) && *it == "automatic") || ovv == *it;
			if (sel)
				found = true;

			mGridSize->add(_(it->c_str()), *it, sel);
		}

		if (!found)
			mGridSize->selectFirstItem();

		themeconfig->addWithLabel(_("DEFAULT GRID SIZE"), mGridSize);
	}



	std::map<std::string, ThemeConfigOption> options;

	auto subsetNames = theme->getSubSetNames(viewName);
	
	// push appliesTo at end of list
	std::stable_sort(subsetNames.begin(), subsetNames.end(), [themeSubSets](const std::string& a, const std::string& b) -> bool
	{ 
		auto sa = ThemeData::getSubSet(themeSubSets, a);
		auto sb = ThemeData::getSubSet(themeSubSets, b);

		bool aHasApplies = sa.size() > 0 && !sa.cbegin()->appliesTo.empty();
		bool bHasApplies = sb.size() > 0 && !sb.cbegin()->appliesTo.empty();

		return aHasApplies < bHasApplies;
	});

	bool hasThemeOptionGroup = false;
	bool hasApplyToGroup = false;
	for (std::string subset : subsetNames) // theme->getSubSetNames(viewName)
	{
		std::string settingName = "subset." + subset;
		std::string perSystemSettingName = systemTheme.empty() ? "" : "subset." + systemTheme + "." + subset;

		if (subset == "colorset") settingName = "ThemeColorSet";
		else if (subset == "iconset") settingName = "ThemeIconSet";
		else if (subset == "menu") settingName = "ThemeMenu";
		else if (subset == "systemview") settingName = "ThemeSystemView";
		else if (subset == "gamelistview") settingName = "ThemeGamelistView";
		else if (subset == "region") settingName = "ThemeRegionName";

		auto themeColorSets = ThemeData::getSubSet(themeSubSets, subset);

		if (themeColorSets.size() > 0)
		{
			auto selectedColorSet = themeColorSets.end();
			auto selectedName = !perSystemSettingName.empty() ? Settings::getInstance()->getString(perSystemSettingName) : Settings::getInstance()->getString(settingName);

			if (!perSystemSettingName.empty() && selectedName.empty())
				selectedName = Settings::getInstance()->getString(settingName);

			for (auto it = themeColorSets.begin(); it != themeColorSets.end() && selectedColorSet == themeColorSets.end(); it++)
				if (it->name == selectedName)
					selectedColorSet = it;

			std::string displayName;
			if (!themeColorSets.empty())
				displayName = themeColorSets.cbegin()->subSetDisplayName;

			std::shared_ptr<OptionListComponent<std::string>> item = std::make_shared<OptionListComponent<std::string> >(mWindow, displayName.empty() ? _(("THEME " + Utils::String::toUpper(subset)).c_str()) : displayName, false);
			item->setTag(!perSystemSettingName.empty() ? perSystemSettingName : settingName);

			std::string defaultName;
			for (auto it = themeColorSets.begin(); it != themeColorSets.end(); it++)
			{
				std::string displayName = it->displayName;

				if (!systemTheme.empty())
				{
					std::string defaultValue = Settings::getInstance()->getString(settingName);
					if (defaultValue.empty())
						defaultValue = system->getTheme()->getDefaultSubSetValue(subset);

					if (it->name == defaultValue)
					{
						defaultName = Utils::String::toUpper(displayName);
						// displayName = displayName + " (" + _("DEFAULT") + ")";
					}
				}

				item->add(displayName, it->name, it == selectedColorSet);
			}

			if (selectedColorSet == themeColorSets.end())
				item->selectFirstItem();

			if (!themeColorSets.empty())
			{				
				if (!displayName.empty())
				{
					bool hasApplyToSubset = themeColorSets.cbegin()->appliesTo.size() > 0;

					std::string prefix;

					if (systemTheme.empty())
					{
						for (auto subsetName : themeColorSets.cbegin()->appliesTo)
						{
							std::string pfx = theme->getViewDisplayName(subsetName);
							if (!pfx.empty())
							{
								if (prefix.empty())
									prefix = pfx;
								else
									prefix = prefix + ", " + pfx;
							}
						}

						prefix = Utils::String::toUpper(prefix);
					}

					if (hasApplyToSubset && !hasApplyToGroup)
					{
						hasApplyToGroup = true;
						themeconfig->addGroup(_("GAMELIST THEME OPTIONS"));
					}
					else if (!hasApplyToSubset && !hasThemeOptionGroup)
					{
						hasThemeOptionGroup = true;
						themeconfig->addGroup(_("THEME OPTIONS"));
					}

					if (displayName == "-" && item->size() <= 1)
					{
						ComponentListRow row;
						row.selectable = false;

						auto font = ThemeData::getMenuTheme()->TextSmall.font;
						auto text = std::make_shared<TextComponent>(mWindow, "", font, 0); 						
						text->setLineSpacing(1.0f);
						row.addElement(text, true);						

						themeconfig->addRow(row);
					}
					else if (!prefix.empty())
						themeconfig->addWithDescription(displayName, prefix, item);
					else if (!defaultName.empty())
						themeconfig->addWithDescription(displayName, _("DEFAULT VALUE") + " : " + defaultName, item);
					else 
						themeconfig->addWithLabel(displayName + prefix, item);
				}
				else
				{
					if (!hasThemeOptionGroup)
					{
						hasThemeOptionGroup = true;
						themeconfig->addGroup(_("THEME OPTIONS"));
					}

					themeconfig->addWithLabel(_(("THEME " + Utils::String::toUpper(subset)).c_str()), item);
				}
			}

			ThemeConfigOption opt;
			opt.component = item;
			opt.subset = subset;
			opt.defaultSettingName = settingName;
			options[!perSystemSettingName.empty() ? perSystemSettingName : settingName] = opt;
		}
		else
		{
			ThemeConfigOption opt;
			opt.component = nullptr;
			options[!perSystemSettingName.empty() ? perSystemSettingName : settingName] = opt;
		}
	}
	

	if (!systemTheme.empty())
	{
		themeconfig->addGroup(_("GAMELIST OPTIONS"));

		// Show favorites first in gamelists
		auto fav = Settings::getInstance()->getString(system->getName() + ".FavoritesFirst");
		auto favoritesFirst = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW FAVORITES ON TOP"), false);
		std::string defFav = Settings::getInstance()->getBool("FavoritesFirst") ? _("YES") : _("NO");
		favoritesFirst->add(_("AUTO"), "", fav == "" || fav == "auto");
		favoritesFirst->add(_("YES"), "1", fav == "1");
		favoritesFirst->add(_("NO"), "0", fav == "0");
		themeconfig->addWithDescription(_("SHOW FAVORITES ON TOP"), _("DEFAULT VALUE") + " : " + defFav, favoritesFirst);
		themeconfig->addSaveFunc([themeconfig, favoritesFirst, system]
		{
			if (Settings::getInstance()->setString(system->getName() + ".FavoritesFirst", favoritesFirst->getSelected()))
				themeconfig->setVariable("reloadAll", true);
		});

		// Show favorites first in gamelists
		auto defHid = Settings::ShowHiddenFiles() ? _("YES") : _("NO");
		auto curhid = Settings::getInstance()->getString(system->getName() + ".ShowHiddenFiles");
		auto hiddenFiles = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW HIDDEN FILES"), false);
		hiddenFiles->add(_("AUTO"), "", curhid == "" || curhid == "auto");
		hiddenFiles->add(_("YES"), "1", curhid == "1");
		hiddenFiles->add(_("NO"), "0", curhid == "0");
		themeconfig->addWithDescription(_("SHOW HIDDEN FILES"), _("DEFAULT VALUE") + " : " + defHid, hiddenFiles);
		themeconfig->addSaveFunc([themeconfig, hiddenFiles, system]
		{
			if (Settings::getInstance()->setString(system->getName() + ".ShowHiddenFiles", hiddenFiles->getSelected()))
				themeconfig->setVariable("reloadAll", true);
		});

		// Folder View Mode
		auto folderView = Settings::getInstance()->getString("FolderViewMode");
		auto defFol = folderView.empty() ? "" : Utils::String::toUpper(_(folderView.c_str()));
		auto curFol = Settings::getInstance()->getString(system->getName() + ".FolderViewMode");

		auto foldersBehavior = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW FOLDERS"), false);
		foldersBehavior->add(_("AUTO"), "", curFol == "" || curFol == "auto"); //  + " (" + defFol + ")"
		foldersBehavior->add(_("always"), "always", curFol == "always");
		foldersBehavior->add(_("never"), "never", curFol == "never");
		foldersBehavior->add(_("having multiple games"), "having multiple games", curFol == "having multiple games");

		themeconfig->addWithDescription(_("SHOW FOLDERS"), _("DEFAULT VALUE") + " : " + defFol, foldersBehavior);
		themeconfig->addSaveFunc([themeconfig, foldersBehavior, system]
		{
			if (Settings::getInstance()->setString(system->getName() + ".FolderViewMode", foldersBehavior->getSelected()))
				themeconfig->setVariable("reloadAll", true);
		});
		
		// Show parent folder in gamelists
		auto defPf = Settings::getInstance()->getBool("ShowParentFolder") ? _("YES") : _("NO");
		auto curPf = Settings::getInstance()->getString(system->getName() + ".ShowParentFolder");
		auto parentFolder = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW '..' PARENT FOLDER"), false);
		parentFolder->add(_("AUTO"), "", curPf == "" || curPf == "auto");
		parentFolder->add(_("YES"), "1", curPf == "1");
		parentFolder->add(_("NO"), "0", curPf == "0");
		themeconfig->addWithDescription(_("SHOW '..' PARENT FOLDER"), _("DEFAULT VALUE") + " : " + defPf, parentFolder);
		themeconfig->addSaveFunc([themeconfig, parentFolder, system]
		{
			if (Settings::getInstance()->setString(system->getName() + ".ShowParentFolder", parentFolder->getSelected()))
				themeconfig->setVariable("reloadAll", true);
		});

		themeconfig->addGroup(_("ICONS"));

		// Tags
		auto defShowTag = Settings::getInstance()->getString("ShowTags");
		if (defShowTag == "1")
			defShowTag = _("AFTER NAME");
		else if (defShowTag == "2")
			defShowTag = _("NO");
		else
			defShowTag = _("BEFORE NAME");

		auto curShowTag = Settings::getInstance()->getString(system->getName() + ".ShowTags");
		auto showTags = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW TAGS ICONS"), false);
		showTags->addRange({ { _("AUTO"), "auto" }, { _("BEFORE NAME"), "0" }, { _("AFTER NAME"), "1" }, { _("NO") , "2" } }, curShowTag);

		themeconfig->addWithDescription(_("SHOW TAGS ICONS"), _("DEFAULT VALUE") + " : " + defShowTag, showTags);
		themeconfig->addSaveFunc([themeconfig, showTags, system]
			{
				if (Settings::getInstance()->setString(system->getName() + ".ShowTags", showTags->getSelected()))
					themeconfig->setVariable("reloadAll", true);
			});


		// Show flags
		auto defSF = Settings::getInstance()->getString("ShowFlags");
		if (defSF == "1")
			defSF = _("BEFORE NAME");
		else if (defSF == "2")
			defSF = _("AFTER NAME");
		else 
			defSF = _("NO");
		
		auto curSF = Settings::getInstance()->getString(system->getName() + ".ShowFlags");
		auto showRegionFlags = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW REGION FLAG"), false);

		showRegionFlags->addRange({ 
			{ _("AUTO"), "auto" },
			{ _("NO"), "0" },
			{ _("BEFORE NAME") , "1" },
			{ _("AFTER NAME"), "2" } }, 
			curSF);

		themeconfig->addWithDescription(_("SHOW REGION FLAG"), _("DEFAULT VALUE") + " : " + defSF, showRegionFlags);
		themeconfig->addSaveFunc([themeconfig, showRegionFlags, system]
		{
			if (Settings::getInstance()->setString(system->getName() + ".ShowFlags", showRegionFlags->getSelected()))
				themeconfig->setVariable("reloadAll", true);
		});

		// Show SaveStates
		auto defSS = Settings::getInstance()->getBool("ShowSaveStates") ? _("YES") : _("NO");
		auto curSS = Settings::getInstance()->getString(system->getName() + ".ShowSaveStates");
		auto showSaveStates = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW SAVESTATE ICON"), false);
		showSaveStates->add(_("AUTO"), "", curSS == "" || curSS == "auto");
		showSaveStates->add(_("YES"), "1", curSS == "1");
		showSaveStates->add(_("NO"), "0", curSS == "0");
		themeconfig->addWithDescription(_("SHOW SAVESTATE ICON"), _("DEFAULT VALUE") + " : " + defSS, showSaveStates);
		themeconfig->addSaveFunc([themeconfig, showSaveStates, system]
		{
			if (Settings::getInstance()->setString(system->getName() + ".ShowSaveStates", showSaveStates->getSelected()))
				themeconfig->setVariable("reloadAll", true);
		});

		// Show Manual
		auto defMM = Settings::getInstance()->getBool("ShowManualIcon") ? _("YES") : _("NO");
		auto curMM = Settings::getInstance()->getString(system->getName() + ".ShowManualIcon");
		auto showManual = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW MANUAL ICON"), false);
		showManual->add(_("AUTO"), "", curMM == "" || curMM == "auto");
		showManual->add(_("YES"), "1", curMM == "1");
		showManual->add(_("NO"), "0", curMM == "0");
		themeconfig->addWithDescription(_("SHOW MANUAL ICON"), _("DEFAULT VALUE") + " : " + defMM, showManual);
		themeconfig->addSaveFunc([themeconfig, showManual, system]
		{
			if (Settings::getInstance()->setString(system->getName() + ".ShowManualIcon", showManual->getSelected()))
				themeconfig->setVariable("reloadAll", true);
		});

		// Show Cheevos
		auto defCI = Settings::getInstance()->getBool("ShowCheevosIcon") ? _("YES") : _("NO");
		auto curCI = Settings::getInstance()->getString(system->getName() + ".ShowCheevosIcon");
		auto showCheevos = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW RETROACHIEVEMENTS ICON"), false);
		showCheevos->add(_("AUTO"), "", curCI == "" || curCI == "auto");
		showCheevos->add(_("YES"), "1", curCI == "1");
		showCheevos->add(_("NO"), "0", curCI == "0");
		themeconfig->addWithDescription(_("SHOW RETROACHIEVEMENTS ICON"), _("DEFAULT VALUE") + " : " + defCI, showCheevos);
		themeconfig->addSaveFunc([themeconfig, showCheevos, system]
			{
				if (Settings::getInstance()->setString(system->getName() + ".ShowCheevosIcon", showCheevos->getSelected()))
					themeconfig->setVariable("reloadAll", true);
			});
#if !defined(ROCKNIX)
		// Show gun icons
		auto defGI = Settings::getInstance()->getBool("ShowGunIconOnGames") ? _("YES") : _("NO");
		auto curGI = Settings::getInstance()->getString(system->getName() + ".ShowGunIconOnGames");
		auto showGun = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW GUN ICON"), false);
		showGun->add(_("AUTO"), "", curGI == "" || curGI == "auto");
		showGun->add(_("YES"), "1", curGI == "1");
		showGun->add(_("NO"), "0", curGI == "0");
		themeconfig->addWithDescription(_("SHOW GUN ICON"), _("DEFAULT VALUE") + " : " + defGI, showGun);
		themeconfig->addSaveFunc([themeconfig, showGun, system]
			{
				if (Settings::getInstance()->setString(system->getName() + ".ShowGunIconOnGames", showGun->getSelected()))
					themeconfig->setVariable("reloadAll", true);
			});

		// Show wheel icons
		auto defWI = Settings::getInstance()->getBool("ShowWheelIconOnGames") ? _("YES") : _("NO");
		auto curWI = Settings::getInstance()->getString(system->getName() + ".ShowWheelIconOnGames");
		auto showWheel = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW WHEEL ICON"), false);
		showWheel->add(_("AUTO"), "", curWI == "" || curWI == "auto");
		showWheel->add(_("YES"), "1", curWI == "1");
		showWheel->add(_("NO"), "0", curWI == "0");
		themeconfig->addWithDescription(_("SHOW WHEEL ICON"), _("DEFAULT VALUE") + " : " + defWI, showWheel);
		themeconfig->addSaveFunc([themeconfig, showWheel, system]
			{
				if (Settings::getInstance()->setString(system->getName() + ".ShowWheelIconOnGames", showWheel->getSelected()))
					themeconfig->setVariable("reloadAll", true);
			});

		// Show trackball icons
		auto defTI = Settings::getInstance()->getBool("ShowTrackballIconOnGames") ? _("YES") : _("NO");
		auto curTI = Settings::getInstance()->getString(system->getName() + ".ShowTrackballIconOnGames");
		auto showTrackball = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW TRACKBALL ICON"), false);
		showTrackball->add(_("AUTO"), "", curTI == "" || curTI == "auto");
		showTrackball->add(_("YES"), "1", curTI == "1");
		showTrackball->add(_("NO"), "0", curTI == "0");
		themeconfig->addWithDescription(_("SHOW TRACKBALL ICON"), _("DEFAULT VALUE") + " : " + defTI, showTrackball);
		themeconfig->addSaveFunc([themeconfig, showTrackball, system]
			{
				if (Settings::getInstance()->setString(system->getName() + ".ShowTrackballIconOnGames", showTrackball->getSelected()))
					themeconfig->setVariable("reloadAll", true);
			});

		// Show spinner icons
		auto defSI = Settings::getInstance()->getBool("ShowSpinnerIconOnGames") ? _("YES") : _("NO");
		auto curSI = Settings::getInstance()->getString(system->getName() + ".ShowSpinnerIconOnGames");
		auto showSpinner = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW SPINNER ICON"), false);
		showSpinner->add(_("AUTO"), "", curSI == "" || curSI == "auto");
		showSpinner->add(_("YES"), "1", curSI == "1");
		showSpinner->add(_("NO"), "0", curSI == "0");
		themeconfig->addWithDescription(_("SHOW SPINNER ICON"), _("DEFAULT VALUE") + " : " + defSI, showSpinner);
		themeconfig->addSaveFunc([themeconfig, showSpinner, system]
			{
				if (Settings::getInstance()->setString(system->getName() + ".ShowSpinnerIconOnGames", showSpinner->getSelected()))
					themeconfig->setVariable("reloadAll", true);
			});
#endif
		// Show filenames
		auto defFn = Settings::getInstance()->getBool("ShowFilenames") ? _("YES") : _("NO");
		auto curFn = Settings::getInstance()->getString(system->getName() + ".ShowFilenames");

		auto showFilenames = std::make_shared<OptionListComponent<std::string>>(mWindow, _("SHOW FILENAMES INSTEAD"), false);
		showFilenames->add(_("AUTO"), "", curFn == "");
		showFilenames->add(_("YES"), "1", curFn == "1");
		showFilenames->add(_("NO"), "0", curFn == "0");
		themeconfig->addWithDescription(_("SHOW FILENAMES INSTEAD"), _("DEFAULT VALUE") + " : " + defFn, showFilenames);
		themeconfig->addSaveFunc([themeconfig, showFilenames, system]
		{
			if (Settings::getInstance()->setString(system->getName() + ".ShowFilenames", showFilenames->getSelected()))
			{
				SystemData::resetSettings();
				FileData::resetSettings();

		//		themeconfig->setVariable("reloadCollections", true);
				themeconfig->setVariable("reloadAll", true);				
			}
		});
		

		// File extensions
		if (!system->isCollection() && system->isGameSystem())
		{
			auto hiddenExts = Utils::String::split(Settings::getInstance()->getString(system->getName() + ".HiddenExt"), ';');

			auto hiddenCtrl = std::make_shared<OptionListComponent<std::string>>(mWindow, _("FILE EXTENSIONS"), true);

			for (auto ext : system->getExtensions())
			{
				std::string extid = Utils::String::toLower(Utils::String::replace(ext, ".", ""));
				hiddenCtrl->add(ext, extid, std::find(hiddenExts.cbegin(), hiddenExts.cend(), extid) == hiddenExts.cend());
			}

			themeconfig->addWithLabel(_("FILE EXTENSIONS"), hiddenCtrl);
			themeconfig->addSaveFunc([themeconfig, system, hiddenCtrl]
			{
				std::string hiddenSystems;

				std::vector<std::string> sel = hiddenCtrl->getSelectedObjects();

				for (auto ext : system->getExtensions())
				{
					std::string extid = Utils::String::toLower(Utils::String::replace(ext, ".", ""));
					if (std::find(sel.cbegin(), sel.cend(), extid) == sel.cend())
					{
						if (hiddenSystems.empty())
							hiddenSystems = extid;
						else
							hiddenSystems = hiddenSystems + ";" + extid;
					}
				}

				if (Settings::getInstance()->setString(system->getName() + ".HiddenExt", hiddenSystems))
				{
					Settings::getInstance()->saveFile();

					themeconfig->setVariable("reloadAll", true);
					themeconfig->setVariable("forceReloadGames", true);
				}
			});
		}
	}

	if (systemTheme.empty())
	{
		themeconfig->addGroup(_("TOOLS"));

		themeconfig->addEntry(_("RESET CUSTOMIZATIONS"), false, [s, themeconfig, window]
		{
			themeconfig->setVariable("resetTheme", true);
			themeconfig->setVariable("reloadAll", true);
			themeconfig->close();
		});
	}

	//  theme_colorset, theme_iconset, theme_menu, theme_systemview, theme_gamelistview, theme_region,
	themeconfig->addSaveFunc([systemTheme, system, themeconfig, options, gamelist_style, mGridSize, window]
	{
		bool reloadAll = false;

		for (auto option : options)
		{
			ThemeConfigOption& opt = option.second;

			std::string value;

			if (opt.component != nullptr)
			{
				value = opt.component->getSelected();

				if (!systemTheme.empty() && !value.empty())
				{
					std::string defaultValue = Settings::getInstance()->getString(opt.defaultSettingName);
					if (defaultValue.empty())
						defaultValue = system->getTheme()->getDefaultSubSetValue(opt.subset);

					if (value == defaultValue)
						value = "";
				}
				else if (systemTheme.empty() && value == system->getTheme()->getDefaultSubSetValue(opt.subset))
					value = "";
			}

			if (value != Settings::getInstance()->getString(option.first))
				reloadAll |= Settings::getInstance()->setString(option.first, value);
		}

		Vector2f gridSizeOverride(0, 0);

		if (mGridSize != nullptr)
		{
			std::string str = mGridSize->getSelected();
			std::string value = "";

			size_t divider = str.find('x');
			if (divider != std::string::npos)
			{
				std::string first = str.substr(0, divider);
				std::string second = str.substr(divider + 1, std::string::npos);

				gridSizeOverride = Vector2f((float)atof(first.c_str()), (float)atof(second.c_str()));
				value = Utils::String::replace(Utils::String::replace(gridSizeOverride.toString(), ".000000", ""), "0 0", "");
			}

			if (systemTheme.empty())
				reloadAll |= Settings::getInstance()->setString("DefaultGridSize", value);
		}
		else if (systemTheme.empty())
			reloadAll |= Settings::getInstance()->setString("DefaultGridSize", "");

		if (systemTheme.empty())
			reloadAll |= Settings::getInstance()->setString("GamelistViewStyle", gamelist_style == nullptr ? "" : gamelist_style->getSelected());
		else
		{
			std::string viewMode = gamelist_style == nullptr ? system->getSystemViewMode() : gamelist_style->getSelected();
			reloadAll |= system->setSystemViewMode(viewMode, gridSizeOverride);
		}

		if (themeconfig->getVariable("resetTheme"))
		{
			Settings::getInstance()->setString("GamelistViewStyle", "");
			Settings::getInstance()->setString("DefaultGridSize", "");
			Settings::getInstance()->setString("ThemeRegionName", "");
			Settings::getInstance()->setString("ThemeColorSet", "");
			Settings::getInstance()->setString("ThemeIconSet", "");
			Settings::getInstance()->setString("ThemeMenu", "");
			Settings::getInstance()->setString("ThemeSystemView", "");
			Settings::getInstance()->setString("ThemeGamelistView", "");
			Settings::getInstance()->setString("GamelistViewStyle", "");
			Settings::getInstance()->setString("DefaultGridSize", "");

			for (auto sm : Settings::getInstance()->getStringMap())
				if (Utils::String::startsWith(sm.first, "subset."))
					Settings::getInstance()->setString(sm.first, "");

			for (auto system : SystemData::sSystemVector)
			{
				system->setSystemViewMode("automatic", Vector2f(0, 0));

				Settings::getInstance()->setString(system->getName() + ".FavoritesFirst", "");
				Settings::getInstance()->setString(system->getName() + ".ShowHiddenFiles", "");
				Settings::getInstance()->setString(system->getName() + ".FolderViewMode", "");
				Settings::getInstance()->setString(system->getName() + ".ShowFilenames", "");
				Settings::getInstance()->setString(system->getName() + ".ShowParentFolder", "");
			}

			Settings::getInstance()->saveFile();
			std::string path = Paths::getUserEmulationStationPath() + "/themesettings/" + Settings::getInstance()->getString("ThemeSet") + ".cfg";
			if (Utils::FileSystem::exists(path))
				Utils::FileSystem::removeFile(path);
		}

		if (reloadAll || themeconfig->getVariable("reloadAll"))
		{
			if (themeconfig->getVariable("forceReloadGames"))
			{
				ViewController::reloadAllGames(window, false);
			}
			else if (systemTheme.empty())
			{				
				CollectionSystemManager::get()->updateSystemsList();
				ViewController::get()->reloadAll(window);
				window->closeSplashScreen();
			}
			else
			{
				system->loadTheme();
				system->resetFilters();

				ViewController::get()->reloadSystemListViewTheme(system);
				ViewController::get()->reloadGameListView(system);
			}
		}
	});

	mWindow->pushGui(themeconfig);
}

void GuiMenu::openUISettings() 
{
	auto pthis = this;
	Window* window = mWindow;

	auto s = new GuiSettings(mWindow, _("USER INTERFACE SETTINGS").c_str());

	// theme set
	auto theme = ThemeData::getMenuTheme();
	auto themeSets = ThemeData::getThemeSets();
	auto system = ViewController::get()->getState().getSystem();

	s->addGroup(_("APPEARANCE"));

	if (system != nullptr && !themeSets.empty())
	{		
		auto selectedSet = themeSets.find(Settings::getInstance()->getString("ThemeSet"));
		if (selectedSet == themeSets.end())
			selectedSet = themeSets.begin();

		auto theme_set = std::make_shared<OptionListComponent<std::string> >(mWindow, _("THEME SET"), false);

		std::vector<std::string> themeList;
		for (auto it = themeSets.begin(); it != themeSets.end(); it++)
			themeList.push_back(it->first);

		std::sort(themeList.begin(), themeList.end(), [](const std::string& a, const std::string& b) -> bool { return Utils::String::toLower(a).compare(Utils::String::toLower(b)) < 0; });

		for (auto themeName : themeList)
			theme_set->add(themeName, themeName, themeName == selectedSet->first);

		//for (auto it = themeSets.begin(); it != themeSets.end(); it++)
		//	theme_set->add(it->first, it->first, it == selectedSet);

		s->addWithLabel(_("THEME SET"), theme_set);
		s->addSaveFunc([s, theme_set, pthis, window, system]
		{
			std::string oldTheme = Settings::getInstance()->getString("ThemeSet");
			if (oldTheme != theme_set->getSelected())
			{			
				saveSubsetSettings();

				Settings::getInstance()->setString("ThemeSet", theme_set->getSelected());

				// theme changed without setting options, forcing options to avoid crash/blank theme
				Settings::getInstance()->setString("ThemeRegionName", "");
				Settings::getInstance()->setString("ThemeColorSet", "");
				Settings::getInstance()->setString("ThemeIconSet", "");
				Settings::getInstance()->setString("ThemeMenu", "");
				Settings::getInstance()->setString("ThemeSystemView", "");
				Settings::getInstance()->setString("ThemeGamelistView", "");
				Settings::getInstance()->setString("GamelistViewStyle", "");
				Settings::getInstance()->setString("DefaultGridSize", "");

				for(auto sm : Settings::getInstance()->getStringMap())
					if (Utils::String::startsWith(sm.first, "subset."))
						Settings::getInstance()->setString(sm.first, "");

				for (auto sysIt = SystemData::sSystemVector.cbegin(); sysIt != SystemData::sSystemVector.cend(); sysIt++)
					(*sysIt)->setSystemViewMode("automatic", Vector2f(0,0));

				loadSubsetSettings(theme_set->getSelected());

				s->setVariable("reloadCollections", true);
				s->setVariable("reloadAll", true);
				s->setVariable("reloadGuiMenu", true);

				Scripting::fireEvent("theme-changed", theme_set->getSelected(), oldTheme);				
			}
		});

		bool showThemeConfiguration = system->getTheme()->hasSubsets() || system->getTheme()->hasView("grid");
		if (showThemeConfiguration)
		{
			s->addSubMenu(_("THEME CONFIGURATION"), [this, s, theme_set]() { openThemeConfiguration(mWindow, s, theme_set); });
		}
		else // GameList view style only, acts like Retropie for simple themes
		{
			auto gamelist_style = std::make_shared< OptionListComponent<std::string> >(mWindow, _("GAMELIST VIEW STYLE"), false);
			std::vector<std::pair<std::string, std::string>> styles;
			styles.push_back(std::pair<std::string, std::string>("automatic", _("automatic")));

			auto system = ViewController::get()->getState().getSystem();
			if (system != NULL)
			{
				auto mViews = system->getTheme()->getViewsOfTheme();
				for (auto it = mViews.cbegin(); it != mViews.cend(); ++it)
					styles.push_back(*it);
			}
			else
			{
				styles.push_back(std::pair<std::string, std::string>("basic", _("basic")));
				styles.push_back(std::pair<std::string, std::string>("detailed", _("detailed")));
				styles.push_back(std::pair<std::string, std::string>("video", _("video")));
				styles.push_back(std::pair<std::string, std::string>("grid", _("grid")));				
			}

			auto viewPreference = Settings::getInstance()->getString("GamelistViewStyle");
			if (!system->getTheme()->hasView(viewPreference))
				viewPreference = "automatic";

			for (auto it = styles.cbegin(); it != styles.cend(); it++)
				gamelist_style->add(it->second, it->first, viewPreference == it->first);

			s->addWithLabel(_("GAMELIST VIEW STYLE"), gamelist_style);
			s->addSaveFunc([s, gamelist_style, window] {
				if (Settings::getInstance()->setString("GamelistViewStyle", gamelist_style->getSelected()))
				{
					s->setVariable("reloadAll", true);
					s->setVariable("reloadGuiMenu", true);
				}
			});
		}		
	}

#if defined(ROCKNIX)
	s->addGroup(_("CONTROL OPTIONS"));
	auto invertJoy = std::make_shared<SwitchComponent>(mWindow);
	invertJoy->setState(Settings::getInstance()->getBool("InvertButtons"));
	s->addWithDescription(_("SWITCH CONFIRM & CANCEL BUTTONS IN EMULATIONSTATION"), _("Switches the South and East buttons' functionality"), invertJoy);
	s->addSaveFunc([this, s, invertJoy]
	{
		if (Settings::getInstance()->setBool("InvertButtons", invertJoy->getState()))
		{
			InputConfig::AssignActionButtons();
			s->setVariable("reloadAll", true);
		}
	});

	auto invertLongPress = std::make_shared<SwitchComponent>(mWindow);
	invertLongPress->setState(Settings::getInstance()->getBool("GameOptionsAtNorth"));
	s->addWithDescription(_("ACCESS GAME OPTIONS WITH NORTH BUTTON"), _("Switches to short-press North for Savestates & long-press South button for Game Options"), invertLongPress);
	s->addSaveFunc([this, s, invertLongPress]
	{
	if (Settings::getInstance()->setBool("GameOptionsAtNorth", invertLongPress->getState()))
		s->setVariable("reloadAll", true);
	});

	if (Utils::Platform::GetEnv("DEVICE_HAS_TOUCHSCREEN") == "true") {
		auto disableTouchscreen = std::make_shared<SwitchComponent>(mWindow);
		disableTouchscreen->setState(Settings::getInstance()->getBool("DisableTouchscreen"));
		s->addWithLabel(_("DISABLE TOUCHSCREEN IN EMULATIONSTATION"), disableTouchscreen);

		s->addSaveFunc([this, s, disableTouchscreen]
		{
			if (Settings::getInstance()->setBool("DisableTouchscreen", disableTouchscreen->getState()))
				s->setVariable("reloadAll", true);
		});
	};
#endif
	s->addGroup(_("DISPLAY OPTIONS"));
	s->addEntry(_("SCREENSAVER SETTINGS"), true, std::bind(&GuiMenu::openScreensaverOptions, this));
	s->addOptionList(_("LIST TRANSITION"), { { _("auto"), "auto" },{ _("fade"), "fade" },{ _("slide"), "slide" },{ _("fade & slide"), "fade & slide" },{ _("instant"), "instant" } }, "TransitionStyle", true);
	s->addOptionList(_("GAME LAUNCH TRANSITION"), { { _("auto"), "auto" },{ _("fade"), "fade" },{ _("fast fade"), "fast fade" },{ _("slide"), "slide" },{ _("fast slide"), "fast slide" },{ _("instant"), "instant" } }, "GameTransitionStyle", true);

	s->addSwitch(_("GAME MEDIAS DURING FAST SCROLLING"), "ScrollLoadMedias", false); 

	s->addSwitch(_("SHOW CLOCK"), "DrawClock", true);
	s->addSwitch(_("ON-SCREEN HELP"), "ShowHelpPrompts", true, [s] { s->setVariable("reloadAll", true); });

	if (Utils::Platform::queryBatteryInformation().hasBattery)
		s->addOptionList(_("SHOW BATTERY STATUS"), { { _("NO"), "" },{ _("ICON"), "icon" },{ _("ICON AND TEXT"), "text" } }, "ShowBattery", true);

	s->addGroup(_("GAMELIST OPTIONS"));
#if defined(ROCKNIX)
	s->addSwitch(_("SHOW VIDEO PREVIEWS"), "ShowVideoPreviews", true, [s] { s->setVariable("reloadAll", true); });
#endif
	s->addSwitch(_("SHOW FAVORITES ON TOP"), "FavoritesFirst", true, [s] { s->setVariable("reloadAll", true); });
	s->addSwitch(_("SHOW HIDDEN FILES"), "ShowHiddenFiles", true, [s] { s->setVariable("reloadAll", true); });
	s->addOptionList(_("SHOW FOLDERS"), { { _("always"), "always" },{ _("never") , "never" },{ _("having multiple games"), "having multiple games" } }, "FolderViewMode", true, [s] { s->setVariable("reloadAll", true); });
	s->addSwitch(_("SHOW FOLDERS FIRST"), "ShowFoldersFirst", true, [s] { s->setVariable("reloadAll", true); });
	s->addSwitch(_("SHOW '..' PARENT FOLDER"), "ShowParentFolder", true, [s] { s->setVariable("reloadAll", true); });
	s->addSwitch(_("SHOW FILENAMES INSTEAD"), "ShowFilenames", true, [s]
		{
			SystemData::resetSettings();
			FileData::resetSettings();

			s->setVariable("reloadCollections", true);
			s->setVariable("reloadAll", true);
		});
	s->addSwitch(_("IGNORE LEADING ARTICLES WHEN SORTING"), _("Ignore 'The' and 'A' if at the start."), "IgnoreLeadingArticles", true, [s] { s->setVariable("reloadAll", true); });

	s->addGroup(_("ICONS"));
	s->addOptionList(_("SHOW TAGS ICONS"), { { _("BEFORE NAME"), "auto" },{ _("AFTER NAME") , "1" },{ _("NO"), "2" } }, "ShowTags", true, [s] { s->setVariable("reloadAll", true); });
	s->addOptionList(_("SHOW REGION FLAG"), { { _("NO"), "auto" },{ _("BEFORE NAME") , "1" },{ _("AFTER NAME"), "2" } }, "ShowFlags", true, [s] { s->setVariable("reloadAll", true); });
	s->addSwitch(_("SHOW SAVESTATE ICON"), "ShowSaveStates", true, [s] { s->setVariable("reloadAll", true); });
	s->addSwitch(_("SHOW MANUAL ICON"), "ShowManualIcon", true, [s] { s->setVariable("reloadAll", true); });	
	s->addSwitch(_("SHOW RETROACHIEVEMENTS ICON"), "ShowCheevosIcon", true, [s] { s->setVariable("reloadAll", true); });
#if !defined(ROCKNIX)
	s->addSwitch(_("SHOW GUN ICON"), "ShowGunIconOnGames", true, [s] { s->setVariable("reloadAll", true); });
	s->addSwitch(_("SHOW WHEEL ICON"), "ShowWheelIconOnGames", true, [s] { s->setVariable("reloadAll", true); });
	s->addSwitch(_("SHOW TRACKBALL ICON"), "ShowTrackballIconOnGames", true, [s] { s->setVariable("reloadAll", true); });
	s->addSwitch(_("SHOW SPINNER ICON"), "ShowSpinnerIconOnGames", true, [s] { s->setVariable("reloadAll", true); });
#endif
	s->onFinalize([s, pthis, window]
	{
		if (s->getVariable("reloadCollections"))
			CollectionSystemManager::get()->updateSystemsList();

		if (s->getVariable("reloadAll"))
		{
			ViewController::get()->reloadAll(window);
			window->closeSplashScreen();
		}

		if (s->getVariable("reloadGuiMenu"))
		{
			delete pthis;
			window->pushGui(new GuiMenu(window));
		}
	});

	mWindow->pushGui(s);
}

// Provides a complete list of ISO 3166-1 alpha-2 country codes.
std::vector<std::pair<std::string, std::string>> getCountryCodes()
{
    return {
        { "AF", "Afghanistan" }, { "AX", "Åland Islands" }, { "AL", "Albania" }, { "DZ", "Algeria" }, { "AS", "American Samoa" },
        { "AD", "Andorra" }, { "AO", "Angola" }, { "AI", "Anguilla" }, { "AQ", "Antarctica" }, { "AG", "Antigua and Barbuda" },
        { "AR", "Argentina" }, { "AM", "Armenia" }, { "AW", "Aruba" }, { "AU", "Australia" }, { "AT", "Austria" },
        { "AZ", "Azerbaijan" }, { "BS", "Bahamas" }, { "BH", "Bahrain" }, { "BD", "Bangladesh" }, { "BB", "Barbados" },
        { "BY", "Belarus" }, { "BE", "Belgium" }, { "BZ", "Belize" }, { "BJ", "Benin" }, { "BM", "Bermuda" },
        { "BT", "Bhutan" }, { "BO", "Bolivia" }, { "BQ", "Bonaire, Sint Eustatius and Saba" }, { "BA", "Bosnia and Herzegovina" }, { "BW", "Botswana" },
        { "BV", "Bouvet Island" }, { "BR", "Brazil" }, { "IO", "British Indian Ocean Territory" }, { "BN", "Brunei Darussalam" }, { "BG", "Bulgaria" },
        { "BF", "Burkina Faso" }, { "BI", "Burundi" }, { "CV", "Cabo Verde" }, { "KH", "Cambodia" }, { "CM", "Cameroon" },
        { "CA", "Canada" }, { "KY", "Cayman Islands" }, { "CF", "Central African Republic" }, { "TD", "Chad" }, { "CL", "Chile" },
        { "CN", "China" }, { "CX", "Christmas Island" }, { "CC", "Cocos (Keeling) Islands" }, { "CO", "Colombia" }, { "KM", "Comoros" },
        { "CG", "Congo" }, { "CD", "Congo, Democratic Republic of the" }, { "CK", "Cook Islands" }, { "CR", "Costa Rica" }, { "CI", "Côte d'Ivoire" },
        { "HR", "Croatia" }, { "CU", "Cuba" }, { "CW", "Curaçao" }, { "CY", "Cyprus" }, { "CZ", "Czechia" },
        { "DK", "Denmark" }, { "DJ", "Djibouti" }, { "DM", "Dominica" }, { "DO", "Dominican Republic" }, { "EC", "Ecuador" },
        { "EG", "Egypt" }, { "SV", "El Salvador" }, { "GQ", "Equatorial Guinea" }, { "ER", "Eritrea" }, { "EE", "Estonia" },
        { "SZ", "Eswatini" }, { "ET", "Ethiopia" }, { "FK", "Falkland Islands (Malvinas)" }, { "FO", "Faroe Islands" }, { "FJ", "Fiji" },
        { "FI", "Finland" }, { "FR", "France" }, { "GF", "French Guiana" }, { "PF", "French Polynesia" }, { "TF", "French Southern Territories" },
        { "GA", "Gabon" }, { "GM", "Gambia" }, { "GE", "Georgia" }, { "DE", "Germany" }, { "GH", "Ghana" },
        { "GI", "Gibraltar" }, { "GR", "Greece" }, { "GL", "Greenland" }, { "GD", "Grenada" }, { "GP", "Guadeloupe" },
        { "GU", "Guam" }, { "GT", "Guatemala" }, { "GG", "Guernsey" }, { "GN", "Guinea" }, { "GW", "Guinea-Bissau" },
        { "GY", "Guyana" }, { "HT", "Haiti" }, { "HM", "Heard Island and McDonald Islands" }, { "VA", "Holy See" }, { "HN", "Honduras" },
        { "HK", "Hong Kong" }, { "HU", "Hungary" }, { "IS", "Iceland" }, { "IN", "India" }, { "ID", "Indonesia" },
        { "IR", "Iran" }, { "IQ", "Iraq" }, { "IE", "Ireland" }, { "IM", "Isle of Man" }, { "IL", "Israel" },
        { "IT", "Italy" }, { "JM", "Jamaica" }, { "JP", "Japan" }, { "JE", "Jersey" }, { "JO", "Jordan" },
        { "KZ", "Kazakhstan" }, { "KE", "Kenya" }, { "KI", "Kiribati" }, { "KP", "Korea, Democratic People's Republic of" }, { "KR", "Korea, Republic of" },
        { "KW", "Kuwait" }, { "KG", "Kyrgyzstan" }, { "LA", "Lao People's Democratic Republic" }, { "LV", "Latvia" }, { "LB", "Lebanon" },
        { "LS", "Lesotho" }, { "LR", "Liberia" }, { "LY", "Libya" }, { "LI", "Liechtenstein" }, { "LT", "Lithuania" },
        { "LU", "Luxembourg" }, { "MO", "Macao" }, { "MG", "Madagascar" }, { "MW", "Malawi" }, { "MY", "Malaysia" },
        { "MV", "Maldives" }, { "ML", "Mali" }, { "MT", "Malta" }, { "MH", "Marshall Islands" }, { "MQ", "Martinique" },
        { "MR", "Mauritania" }, { "MU", "Mauritius" }, { "YT", "Mayotte" }, { "MX", "Mexico" }, { "FM", "Micronesia" },
        { "MD", "Moldova" }, { "MC", "Monaco" }, { "MN", "Mongolia" }, { "ME", "Montenegro" }, { "MS", "Montserrat" },
        { "MA", "Morocco" }, { "MZ", "Mozambique" }, { "MM", "Myanmar" }, { "NA", "Namibia" }, { "NR", "Nauru" },
        { "NP", "Nepal" }, { "NL", "Netherlands" }, { "NC", "New Caledonia" }, { "NZ", "New Zealand" }, { "NI", "Nicaragua" },
        { "NE", "Niger" }, { "NG", "Nigeria" }, { "NU", "Niue" }, { "NF", "Norfolk Island" }, { "MK", "North Macedonia" },
        { "MP", "Northern Mariana Islands" }, { "NO", "Norway" }, { "OM", "Oman" }, { "PK", "Pakistan" }, { "PW", "Palau" },
        { "PS", "Palestine, State of" }, { "PA", "Panama" }, { "PG", "Papua New Guinea" }, { "PY", "Paraguay" }, { "PE", "Peru" },
        { "PH", "Philippines" }, { "PN", "Pitcairn" }, { "PL", "Poland" }, { "PT", "Portugal" }, { "PR", "Puerto Rico" },
        { "QA", "Qatar" }, { "RE", "Réunion" }, { "RO", "Romania" }, { "RU", "Russian Federation" }, { "RW", "Rwanda" },
        { "BL", "Saint Barthélemy" }, { "SH", "Saint Helena, Ascension and Tristan da Cunha" }, { "KN", "Saint Kitts and Nevis" }, { "LC", "Saint Lucia" }, { "MF", "Saint Martin (French part)" },
        { "PM", "Saint Pierre and Miquelon" }, { "VC", "Saint Vincent and the Grenadines" }, { "WS", "Samoa" }, { "SM", "San Marino" }, { "ST", "Sao Tome and Principe" },
        { "SA", "Saudi Arabia" }, { "SN", "Senegal" }, { "RS", "Serbia" }, { "SC", "Seychelles" }, { "SL", "Sierra Leone" },
        { "SG", "Singapore" }, { "SX", "Sint Maarten (Dutch part)" }, { "SK", "Slovakia" }, { "SI", "Slovenia" }, { "SB", "Solomon Islands" },
        { "SO", "Somalia" }, { "ZA", "South Africa" }, { "GS", "South Georgia and the South Sandwich Islands" }, { "SS", "South Sudan" }, { "ES", "Spain" },
        { "LK", "Sri Lanka" }, { "SD", "Sudan" }, { "SR", "Suriname" }, { "SJ", "Svalbard and Jan Mayen" }, { "SE", "Sweden" },
        { "CH", "Switzerland" }, { "SY", "Syrian Arab Republic" }, { "TW", "Taiwan" }, { "TJ", "Tajikistan" }, { "TZ", "Tanzania" },
        { "TH", "Thailand" }, { "TL", "Timor-Leste" }, { "TG", "Togo" }, { "TK", "Tokelau" }, { "TO", "Tonga" },
        { "TT", "Trinidad and Tobago" }, { "TN", "Tunisia" }, { "TR", "Turkey" }, { "TM", "Turkmenistan" }, { "TC", "Turks and Caicos Islands" },
        { "TV", "Tuvalu" }, { "UG", "Uganda" }, { "UA", "Ukraine" }, { "AE", "United Arab Emirates" }, { "GB", "United Kingdom" },
        { "US", "United States of America" }, { "UM", "United States Minor Outlying Islands" }, { "UY", "Uruguay" }, { "UZ", "Uzbekistan" }, { "VU", "Vanuatu" },
        { "VE", "Venezuela" }, { "VN", "Viet Nam" }, { "VG", "Virgin Islands (British)" }, { "VI", "Virgin Islands (U.S.)" }, { "WF", "Wallis and Futuna" },
        { "EH", "Western Sahara" }, { "YE", "Yemen" }, { "ZM", "Zambia" }, { "ZW", "Zimbabwe" }
    };
}

void GuiMenu::openNetworkSettings(bool selectWifiEnable, bool selectAdhocEnable)
{
	bool baseWifiEnabled = SystemConf::getInstance()->getBool("wifi.enabled");
	bool baseAdhocEnabled = SystemConf::getInstance()->getBool("wifi.adhoc.enabled");

	auto theme = ThemeData::getMenuTheme();
	std::shared_ptr<Font> font = theme->Text.font;
	unsigned int color = theme->Text.color;

	Window *window = mWindow;

	auto s = new GuiSettings(mWindow, _("NETWORK SETTINGS").c_str());
	s->addGroup(_("INFORMATION"));

	auto ips = ApiSystem::getInstance()->getIpAddresses();
	if (ips.empty()) {
		s->addWithLabel(_("IP ADDRESS"), std::make_shared<TextComponent>(mWindow, _("NOT CONNECTED"), font, color));
	}
	else if (ips.size() == 1) {
		s->addWithLabel(_("IP ADDRESS"), std::make_shared<TextComponent>(mWindow, ips[0], font, color));
	}
	else {
		ComponentListRow row;

		auto ipLabel = std::make_shared<TextComponent>(mWindow, _("IP ADDRESS"), font, color);
		row.addElement(ipLabel, true);

		auto ipValue = std::make_shared<TextComponent>(mWindow, ips[0] + " (+)", font, color);
		row.addElement(ipValue, false);

		row.makeAcceptInputHandler([this, ips] {
			std::string ipList = _("AVAILABLE IP ADDRESSES:\n\n");
			for (const auto& ip : ips) {
				ipList += ip + "\n";
			}
			ipList.pop_back();

			mWindow->pushGui(new GuiMsgBox(mWindow, ipList, _("OK"), nullptr));
		});

		s->addRow(row);
	}

	auto status = std::make_shared<TextComponent>(mWindow, ApiSystem::getInstance()->ping() ? _("CONNECTED") : _("NOT CONNECTED"), font, color);
	s->addWithLabel(_("INTERNET STATUS"), status);

	// Network Indicator
	auto networkIndicator = std::make_shared<SwitchComponent>(mWindow);
	networkIndicator->setState(Settings::getInstance()->getBool("ShowNetworkIndicator"));
	s->addWithLabel(_("SHOW NETWORK INDICATOR"), networkIndicator);
	s->addSaveFunc([networkIndicator] { Settings::getInstance()->setBool("ShowNetworkIndicator", networkIndicator->getState()); });

	s->addGroup(_("SETTINGS"));

#if !WIN32
	// Hostname
	s->addInputTextConfigRow(_("HOSTNAME"), "system.hostname", false);
#endif

	// Wifi enable
	auto enable_wifi = std::make_shared<SwitchComponent>(mWindow);
	enable_wifi->setState(baseWifiEnabled);
	s->addWithLabel(_("ENABLE WI-FI"), enable_wifi, selectWifiEnable);

#ifdef RK3399
        // Add option to disable RG552 wifi gpio
        auto internal_wifi = std::make_shared<SwitchComponent>(mWindow);
        bool internalmoduleEnabled = SystemConf::getInstance()->get("internal.wifi") == "1";
        internal_wifi->setState(internalmoduleEnabled);
        s->addWithLabel(_("ENABLE WIFI GPIO"), internal_wifi);
        internal_wifi->setOnChangedCallback([internal_wifi] {
                if (internal_wifi->getState() == false) {
                        Utils::Platform::runSystemCommand("/usr/bin/internalwifi disable", "", nullptr);
                } else {
                        Utils::Platform::runSystemCommand("/usr/bin/internalwifi enable", "", nullptr);
                }
                bool internalwifi = internal_wifi->getState();
                SystemConf::getInstance()->set("internal.wifi", internalwifi ? "1" : "0");
        });
#endif

	// window, title, settingstring,
	const std::string baseSSID = SystemConf::getInstance()->get("wifi.ssid");
	const std::string baseKEY = SystemConf::getInstance()->get("wifi.key");
#if !WIN32
	const std::string baseCountry = SystemConf::getInstance()->get("wifi.country");
#endif

	// Adhoc mode options
	auto enable_adhoc = std::make_shared<SwitchComponent>(mWindow);
	enable_adhoc->setState(baseAdhocEnabled);

	if (baseWifiEnabled)
	{
		if (!baseAdhocEnabled)
		{
			s->addEntry(_("WI-FI NETWORKS"), true, [this] { mWindow->pushGui(new GuiWifi(mWindow, _("WI-FI NETWORKS"))); });
#if !WIN32
		        // Batocera-specific WI-FI COUNTRY option
		        auto country_codes = getCountryCodes();
		        auto country = std::make_shared<OptionListComponent<std::string>>(mWindow, _("WI-FI COUNTRY"), false);

		        country->add(_("N/A"), "", baseCountry.empty());

		        for (auto it = country_codes.cbegin(); it != country_codes.cend(); ++it)
		            country->add(it->second, it->first, baseCountry == it->first);

		        if (country->getSelectedObjects().size() == 0)
		            country->selectFirstItem();

		        s->addWithLabel(_("WI-FI COUNTRY"), country);
		        s->addSaveFunc([country] { SystemConf::getInstance()->set("wifi.country", country->getSelected()); });
#endif
		}

		if (ApiSystem::getInstance()->isWifiAPModeSupported())
			s->addWithLabel(_("LOCAL PLAY MODE"), enable_adhoc, selectAdhocEnable);
	}

	auto optionsAdhocID = std::make_shared<OptionListComponent<std::string> >(mWindow, _("LOCAL PLAY ID"), false);
	std::string selectedAdhocID = SystemConf::getInstance()->get("wifi.adhoc.id");

	if (selectedAdhocID.empty())
		selectedAdhocID = "1";

	optionsAdhocID->add(_("1 (HOST)"),"1", selectedAdhocID == "1");
	optionsAdhocID->add(_("2 (CLIENT 1)"),"2", selectedAdhocID == "2");
	optionsAdhocID->add(_("3 (CLIENT 2)"),"3", selectedAdhocID == "3");
	optionsAdhocID->add(_("4 (CLIENT 3)"),"4", selectedAdhocID == "4");

	if (baseAdhocEnabled)
	{
		s->addWithLabel(_("LOCAL PLAY ID"), optionsAdhocID);
		s->addSaveFunc([optionsAdhocID] { SystemConf::getInstance()->set("wifi.adhoc.id", optionsAdhocID->getSelected()); });
	}


	s->addSaveFunc([baseWifiEnabled, baseSSID, baseKEY,
#if !WIN32
	baseCountry,
#endif
	enable_wifi, window]
	{
		bool wifienabled = enable_wifi->getState();

		SystemConf::getInstance()->setBool("wifi.enabled", wifienabled);

		if (wifienabled)
		{
			std::string newSSID = SystemConf::getInstance()->get("wifi.ssid");
			std::string newKey = SystemConf::getInstance()->get("wifi.key");
#if !WIN32
			std::string newCountry = SystemConf::getInstance()->get("wifi.country");

			if (baseCountry != newCountry || !baseWifiEnabled)
			{
				if (ApiSystem::getInstance()->enableWifi(newSSID, newKey, newCountry))
					window->pushGui(new GuiMsgBox(window, _("WI-FI ENABLED")));
				else
					window->pushGui(new GuiMsgBox(window, _("WI-FI CONFIGURATION ERROR")));
			}
#else
			if (!baseWifiEnabled)
			{
				if (ApiSystem::getInstance()->enableWifi(newSSID, newKey))
					window->pushGui(new GuiMsgBox(window, _("WI-FI ENABLED")));
				else
					window->pushGui(new GuiMsgBox(window, _("WI-FI CONFIGURATION ERROR")));
			}
#endif
		}
		else if (baseWifiEnabled)
			ApiSystem::getInstance()->disableWifi();
	});

	enable_wifi->setOnChangedCallback([this, s, baseWifiEnabled, enable_wifi, baseAdhocEnabled, enable_adhoc]()
	{
		bool wifienabled = enable_wifi->getState();
		bool adhocenabled = enable_adhoc->getState();
		if (baseWifiEnabled != wifienabled || baseAdhocEnabled != adhocenabled)
		{
			SystemConf::getInstance()->setBool("wifi.enabled", wifienabled);

			if (wifienabled)
			{
#if !WIN32
				std::string country = SystemConf::getInstance()->get("wifi.country");
				ApiSystem::getInstance()->enableWifi(SystemConf::getInstance()->get("wifi.ssid"), SystemConf::getInstance()->get("wifi.key"), country);
#else
				ApiSystem::getInstance()->enableWifi(SystemConf::getInstance()->get("wifi.ssid"), SystemConf::getInstance()->get("wifi.key"));
#endif
			}
			else
				ApiSystem::getInstance()->disableWifi();

			delete s;
			openNetworkSettings(true);
		}
	});

	enable_adhoc->setOnChangedCallback([this, s, baseAdhocEnabled, baseWifiEnabled, enable_wifi, enable_adhoc, optionsAdhocID, selectedAdhocID]
	{
		bool wifienabled = enable_wifi->getState();
		bool adhocenabled = enable_adhoc->getState();

		SystemConf::getInstance()->set("wifi.adhoc.id", optionsAdhocID->getSelected());

		SystemConf::getInstance()->set("global.netplay.host", "192.168.80.1");
		SystemConf::getInstance()->set("global.netplay.port", "55435");
		SystemConf::getInstance()->set("global.netplay.relay", "none");

		SystemConf::getInstance()->setBool("wifi.adhoc.enabled", adhocenabled);
		SystemConf::getInstance()->saveSystemConf();

		if (wifienabled)
		{
			ApiSystem::getInstance()->disableWifi();
#if !WIN32
			ApiSystem::getInstance()->enableWifi(SystemConf::getInstance()->get("wifi.ssid"), SystemConf::getInstance()->get("wifi.key"), SystemConf::getInstance()->get("wifi.country"));
#else
			ApiSystem::getInstance()->enableWifi(SystemConf::getInstance()->get("wifi.ssid"), SystemConf::getInstance()->get("wifi.key"));
#endif
		}

		delete s;
		openNetworkSettings(false, true);
	});

	// NETWORK SERVICES
	s->addGroup(_("NETWORK SERVICES"));

       auto sshd_enabled = std::make_shared<SwitchComponent>(mWindow);
	bool sshbaseEnabled = SystemConf::getInstance()->get("ssh.enabled") == "1";
	sshd_enabled->setState(sshbaseEnabled);
	s->addWithLabel(_("ENABLE SSH"), sshd_enabled);
	sshd_enabled->setOnChangedCallback([sshd_enabled] {
		if (sshd_enabled->getState() == false) {
			Utils::Platform::runSystemCommand("systemctl stop sshd", "", nullptr);
			Utils::Platform::runSystemCommand("systemctl disable sshd", "", nullptr);
			Utils::Platform::runSystemCommand("rm /storage/.cache/services/sshd.conf", "", nullptr);
		} else {
			Utils::Platform::runSystemCommand("mkdir -p /storage/.cache/services/", "", nullptr);
			Utils::Platform::runSystemCommand("touch /storage/.cache/services/sshd.conf", "", nullptr);
			Utils::Platform::runSystemCommand("systemctl enable sshd", "", nullptr);
			Utils::Platform::runSystemCommand("systemctl start sshd", "", nullptr);
						}
			bool sshenabled = sshd_enabled->getState();
			SystemConf::getInstance()->set("ssh.enabled", sshenabled ? "1" : "0");
		});

       auto samba_enabled = std::make_shared<SwitchComponent>(mWindow);
	bool smbbaseEnabled = SystemConf::getInstance()->get("samba.enabled") == "1";
	samba_enabled->setState(smbbaseEnabled);
	s->addWithLabel(_("ENABLE SAMBA"), samba_enabled);
	samba_enabled->setOnChangedCallback([samba_enabled] {
		if (samba_enabled->getState() == false) {
			Utils::Platform::runSystemCommand("systemctl stop nmbd", "", nullptr);
			Utils::Platform::runSystemCommand("systemctl stop smbd", "", nullptr);
			Utils::Platform::runSystemCommand("rm /storage/.cache/services/smb.conf", "", nullptr);
		} else {
			Utils::Platform::runSystemCommand("mkdir -p /storage/.cache/services/", "", nullptr);
			Utils::Platform::runSystemCommand("touch /storage/.cache/services/smb.conf", "", nullptr);
			Utils::Platform::runSystemCommand("systemctl start nmbd", "", nullptr);
			Utils::Platform::runSystemCommand("systemctl start smbd", "", nullptr);
						}
			bool sambaenabled = samba_enabled->getState();
			SystemConf::getInstance()->set("samba.enabled", sambaenabled ? "1" : "0");
		});

	auto simple_http_enabled = std::make_shared<SwitchComponent>(mWindow);
	bool simplehttpEnabled = SystemConf::getInstance()->get("simplehttp.enabled") == "1";
	simple_http_enabled->setState(simplehttpEnabled);
	s->addWithLabel(_("ENABLE SIMPLE HTTP SERVER"), simple_http_enabled);
	simple_http_enabled->setOnChangedCallback([simple_http_enabled] {
		if(simple_http_enabled->getState() == false) {
			Utils::Platform::runSystemCommand("systemctl disable --now simple-http-server", "", nullptr);
		} else {
			Utils::Platform::runSystemCommand("systemctl enable --now simple-http-server", "", nullptr);
		}
		bool simplehttpenabled = simple_http_enabled->getState();
		SystemConf::getInstance()->set("simplehttp.enabled", simplehttpenabled ? "1" : "0");
	});

	const std::string usbGadgetScript = "/usr/bin/usbgadget";
	auto optionsUSBGadget = std::make_shared<OptionListComponent<std::string> >(mWindow, _("USB GADGET FUNCTION"), false);
	std::string selectedUSBGadget = std::string(Utils::Platform::GetShOutput(R"(/usr/bin/usbgadget)"));
	if (selectedUSBGadget.empty())
		selectedUSBGadget = "disabled";

	std::string a;
	for(std::stringstream ss(Utils::Platform::GetShOutput(R"(/usr/bin/usbgadget --options)")); getline(ss, a, ' '); ) {
		optionsUSBGadget->add(a, a, a == selectedUSBGadget);
	}
	s->addWithLabel(_("USB GADGET FUNCTION"), optionsUSBGadget);

	s->addSaveFunc([this, window, usbGadgetScript, optionsUSBGadget, selectedUSBGadget] {
		if (optionsUSBGadget->changed()) {
			Utils::Platform::runSystemCommand(usbGadgetScript + " " + optionsUSBGadget->getSelected(), "", nullptr);
			if (optionsUSBGadget->getSelected() == "network") {
				std::string usbip = std::string(Utils::Platform::GetShOutput(R"(/usr/bin/usbgadget address)"));
				mWindow->pushGui(new GuiMsgBox(mWindow, _("USB Networking enabled, the device IP is ") + usbip, _("OK"), nullptr));
			}
		}
	});

	// CLOUD SERVICES
	s->addGroup(_("CLOUD SERVICES"));

       auto enable_syncthing = std::make_shared<SwitchComponent>(mWindow);
	bool syncthingEnabled = SystemConf::getInstance()->get("syncthing.enabled") == "1";
	enable_syncthing->setState(syncthingEnabled);
	s->addWithLabel(_("ENABLE SYNCTHING"), enable_syncthing);
	enable_syncthing->setOnChangedCallback([enable_syncthing] {
		if (enable_syncthing->getState() == false) {
			Utils::Platform::runSystemCommand("systemctl stop syncthing", "", nullptr);
		} else {
			Utils::Platform::runSystemCommand("systemctl start syncthing", "", nullptr);
		}
		bool syncthingenabled = enable_syncthing->getState();
		SystemConf::getInstance()->set("syncthing.enabled", syncthingenabled ? "1" : "0");
	});

       auto mount_cloud = std::make_shared<SwitchComponent>(mWindow);
	bool mntcloudEnabled = SystemConf::getInstance()->get("clouddrive.mounted") == "1";
	mount_cloud->setState(mntcloudEnabled);
	s->addWithLabel(_("MOUNT CLOUD DRIVE"), mount_cloud);
	mount_cloud->setOnChangedCallback([mount_cloud] {
		if (mount_cloud->getState() == false) {
			Utils::Platform::runSystemCommand("rclonectl unmount", "", nullptr);
		} else {
			Utils::Platform::runSystemCommand("rclonectl mount", "", nullptr);
		}
		bool cloudenabled = mount_cloud->getState();
		SystemConf::getInstance()->set("clouddrive.mounted", cloudenabled ? "1" : "0");
	});

	s->addGroup(_("VPN SERVICES"));

	const std::string wireguardConfigFile = "/storage/.config/wireguard/wg0.conf";
	if (Utils::FileSystem::exists(wireguardConfigFile)) {
		auto wireguard = std::make_shared<SwitchComponent>(mWindow);
		bool wgUp = SystemConf::getInstance()->get("wireguard.up") == "1";
		wireguard->setState(wgUp);
		s->addWithLabel(_("WIREGUARD VPN"), wireguard);
		wireguard->setOnChangedCallback([wireguard, wireguardConfigFile] {
			if (wireguard->getState() == false) {
				Utils::Platform::runSystemCommand("wg-quick down " + wireguardConfigFile, "", nullptr);
				Utils::Platform::runSystemCommand("systemctl stop connman-vpn", "", nullptr);
			} else {
				Utils::Platform::runSystemCommand("systemctl start connman-vpn", "", nullptr);
				Utils::Platform::runSystemCommand("wg-quick up " + wireguardConfigFile, "", nullptr);
			}
			SystemConf::getInstance()->set("wireguard.up", wireguard->getState() ? "1" : "0");
		});
	}

	auto tailscale = std::make_shared<SwitchComponent>(mWindow);
	bool tsUp = SystemConf::getInstance()->get("tailscale.up") == "1";
	tailscale->setState(tsUp);
	s->addWithLabel(_("TAILSCALE VPN"), tailscale);
	tailscale->setOnChangedCallback([this, tailscale] {
		bool tsEnabled = tailscale->getState();
		if (tsEnabled) {
			Utils::Platform::runSystemCommand("systemctl start tailscaled", "", nullptr);
			Utils::Platform::runSystemCommand("tailscale up --timeout=7s", "", nullptr);
			tsEnabled = IsTailscaleUp(mWindow);
		} else {
			Utils::Platform::runSystemCommand("tailscale down", "", nullptr);
			Utils::Platform::runSystemCommand("systemctl stop tailscaled", "", nullptr);
		}
		SystemConf::getInstance()->set("tailscale.up", tsEnabled ? "1" : "0");
	});


	auto zerotier = std::make_shared<SwitchComponent>(mWindow);
	bool ztUp = SystemConf::getInstance()->get("zerotier.up") == "1";
	zerotier->setState(ztUp);
	s->addWithLabel(_("ZeroTier One"), zerotier);
	zerotier->setOnChangedCallback([zerotier] {
		bool ztEnabled = zerotier->getState();
		if(ztEnabled) {
			Utils::Platform::runSystemCommand("systemctl start zerotier-one", "", nullptr);
			ztEnabled = IsZeroTierUp();
		} else {
			Utils::Platform::runSystemCommand("systemctl stop zerotier-one", "", nullptr);
		}
		SystemConf::getInstance()->set("zerotier.up", ztEnabled ? "1" : "0");
	});

	mWindow->pushGui(s);
}

bool GuiMenu::IsTailscaleUp(Window* window) {
  bool loggedOut = false;
  std::string tempUrl;
  ApiSystem::executeScriptLegacy("tailscale status", [&](const std::string& line) {
    const std::string prompt = "Log in at: ";
    if (line.find(prompt) == 0) {
      tempUrl = line.substr(prompt.length());
    }
    if (line.find("Logged out.") != std::string::npos) {
      loggedOut = true;
    }
  });
  if (loggedOut && window && !tempUrl.empty()) {
    std::string msg = _("TAILSCALE REAUTHENTICATE:\n") + tempUrl;
    window->pushGui(new GuiMsgBox(window, msg));
  }
  return !loggedOut;
}

bool GuiMenu::IsZeroTierUp(std::string* networkId) {
	bool running = false;
	ApiSystem::executeScriptLegacy("zerotier-cli -D/storage/.config/zerotier/ info", [networkId, &running](std::string line) {
		if (line.find("Error connecting to the ZeroTier") != std::string::npos ) running = false;
		else running = true;
	});
	return running;
}

void GuiMenu::openQuitMenu()
{
  GuiMenu::openQuitMenu_static(mWindow);
}

void GuiMenu::openQuitMenu_static(Window *window, bool quickAccessMenu, bool animate)
{
#ifdef WIN32
	if (!quickAccessMenu && Settings::getInstance()->getBool("ShowOnlyExit") && Settings::getInstance()->getBool("ShowExit"))
	{
		Utils::Platform::quitES(Utils::Platform::QuitMode::QUIT);
		return;
	}
#endif

	auto s = new GuiSettings(window, (quickAccessMenu ? _("QUICK ACCESS") : _("QUIT")).c_str());
	s->setCloseButton("select");

	
	if (quickAccessMenu)
	{
    		s->addGroup(_("QUICK ACCESS"));
            if (AudioManager::getInstance()->isSongPlaying())
            {
                std::string songName = AudioManager::getInstance()->getSongName();
                std::string currentSongPath = AudioManager::getInstance()->getCurrentSongPath();

                if (!songName.empty())
                {
                    s->addWithDescription(_("SKIP TO THE NEXT SONG"),
                                          _("NOW PLAYING") + ": " + songName,
                                          nullptr,
                                          [s, window]()
                                          {
                                              Window* w = window;
                                              AudioManager::getInstance()->playRandomMusic(false);
                                              delete s;
                                              GuiMenu::openQuitMenu_static(w, true, false);
                                          },
                                          "iconSound");

                    std::string favoritesFile = FavoriteMusicManager::getFavoriteMusicFilePath();
                    auto favorites = FavoriteMusicManager::loadFavoriteSongs(favoritesFile);

                    bool inFavorites = false;
                    for (const auto& fav : favorites)
                    {
                        if (fav.first == currentSongPath)
                        {
                            inFavorites = true;
                            break;
                        }
                    }

                    std::string fileNameWithoutExt = Utils::FileSystem::getFileName(currentSongPath);
                    size_t lastDot = fileNameWithoutExt.find_last_of('.');
                    if (lastDot != std::string::npos) {
                        fileNameWithoutExt = fileNameWithoutExt.substr(0, lastDot);
                    }

                    if (inFavorites)
                    {
                        s->addWithDescription(_("REMOVE CURRENT SONG FROM THE FAVORITES PLAYLIST"), "",
                                          nullptr,
                                          [s, window, currentSongPath, fileNameWithoutExt]()
                                          {
                                              Window* w = window;
                                              if (FavoriteMusicManager::getInstance().removeSongFromFavorites(currentSongPath, fileNameWithoutExt, window))
                                              {
                                                  AudioManager::getInstance()->playRandomMusic(true);
                                                  delete s;
                                                  GuiMenu::openQuitMenu_static(w, true, false);
                                              }
                                          },
                                          "iconSound");
                    }
                    else
                    {
                        s->addWithDescription(_("SAVE CURRENT SONG TO THE FAVORITES PLAYLIST"), "",
                                          nullptr,
                                          [s, window, currentSongPath, fileNameWithoutExt]()
                                          {
                                              Window* w = window;
                                              if (FavoriteMusicManager::getInstance().saveSongToFavorites(currentSongPath, fileNameWithoutExt, window))
                                              {
                                                  Settings::getInstance()->saveFile();
                                                  AudioManager::getInstance()->playRandomMusic(true);
                                                  delete s;
                                                  GuiMenu::openQuitMenu_static(w, true, false);
                                              }
                                          },
                                          "iconSound");
                    }
                }
            }
					
		s->addEntry(_("LAUNCH SCREENSAVER"), false, [s, window]
			{
				Window* w = window;
				window->postToUiThread([w]()
					{
						w->startScreenSaver();
						w->renderScreenSaver();
					});
				delete s;

			}, "iconScraper", true);

		if (ApiSystem::getInstance()->isScriptingSupported(ApiSystem::ScriptId::PDFEXTRACTION) && Utils::FileSystem::exists(Paths::getUserManualPath()))
		{
			s->addEntry(_("VIEW USER MANUAL"), false, [s, window]
				{
					GuiImageViewer::showPdf(window, Paths::getUserManualPath());
					delete s;
				}, "iconManual");
		}

		if (ApiSystem::getInstance()->isScriptingSupported(ApiSystem::WRITEPLANEMODE))
		{
			if (ApiSystem::getInstance()->isPlaneMode())
			{
				s->addEntry(_("DISABLE PLANE MODE"), false, [window, s]
					{
						ApiSystem::getInstance()->setPlaneMode(false);
						delete s;
					}, "iconPlanemode");
			}
			else 
			{
				s->addEntry(_("ENABLE PLANE MODE"), false, [window, s]
					{
						ApiSystem::getInstance()->setPlaneMode(true);
						delete s;
					}, "iconPlanemode");
			}
		}
	}
	
	if (quickAccessMenu)
		s->addGroup(_("QUIT"));

	s->addEntry(_("RESTART EMULATIONSTATION"), false, [window] {
		window->pushGui(new GuiMsgBox(window, _("REALLY RESTART EMULATIONSTATION?"),
			_("YES"), [] { Utils::Platform::quitES(Utils::Platform::QuitMode::QUIT); },
			_("NO"), nullptr));
	}, "iconRestart");

	s->addEntry(_("RESTART SYSTEM"), false, [window] {
		window->pushGui(new GuiMsgBox(window, _("REALLY RESTART?"), 
			_("YES"), [] { Utils::Platform::quitES(Utils::Platform::QuitMode::REBOOT); },
			_("NO"), nullptr));
	}, "iconRestart");

	if (ApiSystem::getInstance()->isScriptingSupported(ApiSystem::SUSPEND))
	{
		s->addEntry(_("SUSPEND SYSTEM"), false, [window, s] {
			window->pushGui(new GuiMsgBox(window, _("REALLY SUSPEND ?"),
				_("YES"), [s] { s->close(); ApiSystem::getInstance()->suspend(); },
				_("NO"), nullptr));
		}, "iconFastShutdown");
	}

	s->addEntry(_("SHUTDOWN SYSTEM"), false, [window] {
		window->pushGui(new GuiMsgBox(window, _("REALLY SHUTDOWN?"), 
			_("YES"), [] { Utils::Platform::quitES(Utils::Platform::QuitMode::SHUTDOWN); },
			_("NO"), nullptr));
	}, "iconShutdown");

	s->addWithDescription(_("FAST SHUTDOWN SYSTEM"),_("Shutdown without saving metadata."), nullptr, [window] {
		window->pushGui(new GuiMsgBox(window, _("REALLY SHUTDOWN WITHOUT SAVING METADATA?"), 
			_("YES"), [] { Utils::Platform::quitES(Utils::Platform::QuitMode::FAST_SHUTDOWN); },
			_("NO"), nullptr));
	}, "iconFastShutdown");

#ifdef WIN32
	if (Settings::getInstance()->getBool("ShowExit"))
	{
		s->addEntry(_("QUIT EMULATIONSTATION"), false, [window] {
			window->pushGui(new GuiMsgBox(window, _("REALLY QUIT?"), 
				_("YES"), [] { Utils::Platform::quitES(Utils::Platform::QuitMode::QUIT); },
				_("NO"), nullptr));
		}, "iconQuit");
	}
#endif

	if (quickAccessMenu && animate)
		s->getMenu().animateTo(Vector2f((Renderer::getScreenWidth() - s->getMenu().getSize().x()) / 2, (Renderer::getScreenHeight() - s->getMenu().getSize().y()) / 2));
	else if (quickAccessMenu)
		s->getMenu().setPosition((Renderer::getScreenWidth() - s->getMenu().getSize().x()) / 2, (Renderer::getScreenHeight() - s->getMenu().getSize().y()) / 2);

	window->pushGui(s);
}

void GuiMenu::createDecorationItemTemplate(Window* window, std::vector<DecorationSetInfo> sets, std::string data, ComponentListRow& row)
{
	Vector2f maxSize(Renderer::getScreenWidth() * 0.14, Renderer::getScreenHeight() * 0.14);

	int IMGPADDING = Renderer::getScreenHeight()*0.01f;

	auto theme = ThemeData::getMenuTheme();
	std::shared_ptr<Font> font = theme->Text.font;
	unsigned int color = theme->Text.color;

	// spacer between icon and text
	auto spacer = std::make_shared<GuiComponent>(window);
	spacer->setSize(IMGPADDING, maxSize.y());
	row.addElement(spacer, false);

	std::string label = data;
	if (data.empty())
		label = _("AUTO");
	else if (data == "none")
		label = _("NONE");
	else
		label = Utils::String::toUpper(Utils::String::replace(data, "_", " "));
		
	row.addElement(std::make_shared<TextComponent>(window, label, font, color, ALIGN_LEFT), true);

	std::string imageUrl;

	for (auto set : sets)
		if (set.name == data)
			imageUrl = set.imageUrl;

	// image
	if (!imageUrl.empty())
	{
		auto icon = std::make_shared<ImageComponent>(window);
		icon->setImage(imageUrl, false, maxSize);
		icon->setMaxSize(maxSize);
		icon->setColorShift(theme->Text.color);
		icon->setPadding(IMGPADDING);
		row.addElement(icon, false);
	}
}

// The per-system and per-game options are the "game-options" config menu (menus.d), opened
// in that system's or game's scope.
void GuiMenu::popSystemConfigurationGui(Window* mWindow, SystemData* systemData)
{
	if (!menus::GuiConfigMenu::open(mWindow, "game-options", menus::MenuScope::forSystem(systemData)))
		LOG(LogError) << "Menus: no 'game-options' menu in the menus.d files";
}

void GuiMenu::popGameConfigurationGui(Window* mWindow, FileData* fileData)
{
	if (!menus::GuiConfigMenu::open(mWindow, "game-options", menus::MenuScope::forGame(fileData)))
		LOG(LogError) << "Menus: no 'game-options' menu in the menus.d files";
}

std::shared_ptr<OptionListComponent<std::string>> GuiMenu::createVideoResolutionModeOptionList(Window *window, std::string configname, std::string configoptname, const std::string output) 
{
	auto videoResolutionMode_choice = std::make_shared<OptionListComponent<std::string> >(window, _("VIDEO MODE"), false);

	std::string currentVideoMode = SystemConf::getInstance()->get(configname + "." + configoptname);
	if (currentVideoMode.empty())
		currentVideoMode = std::string("auto");
	
	std::vector<std::string> videoResolutionModeMap = ApiSystem::getInstance()->getVideoModes(output);
	videoResolutionMode_choice->add(_("AUTO"), "auto", currentVideoMode == "auto");
	for (auto videoMode = videoResolutionModeMap.begin(); videoMode != videoResolutionModeMap.end(); videoMode++)
	{
		std::vector<std::string> tokens = Utils::String::split(*videoMode, ':');

		// concatenat the ending words
		std::string vname;
		for (unsigned int i = 1; i < tokens.size(); i++) 
		{
			if (i > 1) 
				vname += ":";

			vname += tokens.at(i);
		}

		videoResolutionMode_choice->add(_(vname.c_str()), tokens.at(0), currentVideoMode == tokens.at(0));
	}

	if (!videoResolutionMode_choice->hasSelection())
		videoResolutionMode_choice->selectFirstItem();

	return videoResolutionMode_choice;
}

std::vector<DecorationSetInfo> GuiMenu::getDecorationsSets(SystemData* system)
{
	std::vector<DecorationSetInfo> sets;
	if (system == nullptr)
		return sets;

	static const size_t pathCount = 3;

	std::vector<std::string> paths = 
	{
#if WIN32
		Paths::getUserEmulationStationPath() + "/decorations", // for win32 testings
#endif
		Paths::getUserDecorationsPath(),
		Paths::getDecorationsPath()
	};
	
	Utils::FileSystem::stringList dirContent;
	std::string folder;

	for (auto path : paths)
	{
		if (!Utils::FileSystem::isDirectory(path))
			continue;

		dirContent = Utils::FileSystem::getDirContent(path);
		for (Utils::FileSystem::stringList::const_iterator it = dirContent.cbegin(); it != dirContent.cend(); ++it)
		{
			if (Utils::FileSystem::isDirectory(*it))
			{
				folder = *it;

				DecorationSetInfo info;
				info.name = folder.substr(path.size() + 1);
				info.path = folder;

				if (system != nullptr && Utils::String::startsWith(info.name, "default"))
				{
					std::string systemImg = path + "/"+ info.name +"/systems/" + system->getName() + ".png";
					if (Utils::FileSystem::exists(systemImg))
						info.imageUrl = systemImg;
				}

				if (info.imageUrl.empty())
				{
					std::string img = folder + "/default.png";
					if (Utils::FileSystem::exists(img))
						info.imageUrl = img;
				}

				sets.push_back(info);
			}
		}
	}

	struct { bool operator()(DecorationSetInfo& a, DecorationSetInfo& b) const { return a.name < b.name; } } compareByName;
	struct { bool operator()(DecorationSetInfo& a, DecorationSetInfo& b) const { return a.name == b.name; } } nameEquals;

	// sort and remove duplicates
	std::sort(sets.begin(), sets.end(), compareByName);
	sets.erase(std::unique(sets.begin(), sets.end(), nameEquals), sets.end());

	return sets;
}


void GuiMenu::openFormatDriveSettings()
{
	Window *window = mWindow;

	auto s = new GuiSettings(mWindow, _("FORMAT DEVICE").c_str());

	// Drive
	auto optionsStorage = std::make_shared<OptionListComponent<std::string> >(window, _("DEVICE TO FORMAT"), false);

	std::vector<std::string> disks = ApiSystem::getInstance()->getFormatDiskList();
	if (disks.size() == 0)
		optionsStorage->add(_("NONE"), "", false);
	else 
	{
		for (auto disk : disks)
		{
			auto idx = disk.find(" ");
			if (idx != std::string::npos)
				optionsStorage->add(disk.substr(idx + 1), disk.substr(0, idx), false);
		}
	}

	optionsStorage->selectFirstItem();
	s->addWithLabel(_("DEVICE TO FORMAT"), optionsStorage);

	// File system
	auto fileSystem = std::make_shared<OptionListComponent<std::string> >(window, _("FILE SYSTEM"), false);

	std::vector<std::string> fileSystems = ApiSystem::getInstance()->getFormatFileSystems();
	if (fileSystems.size() == 0)
		fileSystem->add(_("NONE"), "", false);
	else
	{
		for (auto fs : fileSystems)
			fileSystem->add(fs, fs, false);
	}

	fileSystem->selectFirstItem();
	s->addWithLabel(_("FILE SYSTEM"), fileSystem);

	s->addEntry(_("FORMAT NOW"), false, [s, optionsStorage, fileSystem, window]
		{
			std::string disk = optionsStorage->getSelected();
			std::string fs = fileSystem->getSelected();

			if (disk.empty() || fs.empty())
			{
				window->pushGui(new GuiMsgBox(window, _("SELECTED OPTIONS ARE INVALID")));
				return;
			}

			window->pushGui(new GuiMsgBox(window, _("ARE YOU SURE YOU WANT TO FORMAT THIS DRIVE?"), _("YES"), [s, window, disk, fs]
			{
				ThreadedFormatter::start(window, disk, fs);
				s->close();
			}, _("NO"), nullptr));
			
		});

	mWindow->pushGui(s);
}



void GuiMenu::saveSubsetSettings()
{
	auto currentSystem = ViewController::get()->getState().getSystem();
	if (currentSystem == nullptr || currentSystem->getTheme() == nullptr)
		return;

	std::string fileData;

	auto subsets = currentSystem->getTheme()->getSubSetNames();
	for (auto subset : subsets)
	{
		std::string name = subset;
		std::string value;

		if (name == "colorset")
			value = Settings::getInstance()->getString("ThemeColorSet");
		else if (name == "iconset")
			value = Settings::getInstance()->getString("ThemeIconSet");
		else if (name == "menu")
			value = Settings::getInstance()->getString("ThemeMenu");
		else if (name == "systemview")
			value = Settings::getInstance()->getString("ThemeSystemView");
		else if (name == "gamelistview")
			value = Settings::getInstance()->getString("ThemeGamelistView");
		else if (name == "region")
			value = Settings::getInstance()->getString("ThemeRegionName");
		else
		{
			value = Settings::getInstance()->getString("subset." + name);
			name = "subset." + name;
		}

		if (!value.empty())
			fileData += name + "=" + value + "\r";

		for (auto system : SystemData::sSystemVector)
		{
			value = Settings::getInstance()->getString("subset." + system->getThemeFolder() + "." + subset);
			if (!value.empty())
				fileData += "subset." + system->getThemeFolder() + "." + subset + "=" + value + "\r";
		}
	}

	if (!Settings::getInstance()->getString("GamelistViewStyle").empty() && Settings::getInstance()->getString("GamelistViewStyle") != "automatic")
		fileData += "GamelistViewStyle=" + Settings::getInstance()->getString("GamelistViewStyle") + "\r";

	if (!Settings::getInstance()->getString("DefaultGridSize").empty())
		fileData += "DefaultGridSize=" + Settings::getInstance()->getString("DefaultGridSize") + "\r";

	for (auto system : SystemData::sSystemVector)
	{
		auto defaultView = Settings::getInstance()->getString(system->getName() + ".defaultView");
		if (!defaultView.empty())
			fileData += system->getName() + ".defaultView=" + defaultView + "\r";

		auto gridSizeOverride = Settings::getInstance()->getString(system->getName() + ".gridSize");
		if (!gridSizeOverride.empty())
			fileData += system->getName() + ".gridSize=" + gridSizeOverride + "\r";
	}

	std::string path = Paths::getUserEmulationStationPath() + "/themesettings";
	if (!Utils::FileSystem::exists(path))
		Utils::FileSystem::createDirectory(path);

	std::string themeSet = Settings::getInstance()->getString("ThemeSet");
	std::string fileName = path + "/" + themeSet + ".cfg";

	if (fileData.empty())
	{
		if (Utils::FileSystem::exists(fileName))
			Utils::FileSystem::removeFile(fileName);
	}
	else
		Utils::FileSystem::writeAllText(fileName, fileData);

}

void GuiMenu::loadSubsetSettings(const std::string themeName)
{
	std::string path = Paths::getUserEmulationStationPath() + "/themesettings";
	if (!Utils::FileSystem::exists(path))
		Utils::FileSystem::createDirectory(path);

	std::string fileName = path + "/" + themeName + ".cfg";
	if (!Utils::FileSystem::exists(fileName))
		return;

	std::string line;
	std::ifstream systemConf(fileName);
	if (systemConf && systemConf.is_open())
	{
		while (std::getline(systemConf, line, '\r'))
		{
			int idx = line.find("=");
			if (idx == std::string::npos || line.find("#") == 0 || line.find(";") == 0)
				continue;

			std::string name = line.substr(0, idx);
			std::string value = line.substr(idx + 1);
			if (!name.empty() && !value.empty())
			{
				if (name == "colorset")
					Settings::getInstance()->setString("ThemeColorSet", value);
				else if (name == "iconset")
					Settings::getInstance()->setString("ThemeIconSet", value);
				else if (name == "menu")
					Settings::getInstance()->setString("ThemeMenu", value);
				else if (name == "systemview")
					Settings::getInstance()->setString("ThemeSystemView", value);
				else if (name == "gamelistview")
					Settings::getInstance()->setString("ThemeGamelistView", value);
				else if (name == "region")
					Settings::getInstance()->setString("ThemeRegionName", value);
				else if (name == "GamelistViewStyle")
					Settings::getInstance()->setString("GamelistViewStyle", value);
				else if (name == "DefaultGridSize")
					Settings::getInstance()->setString("DefaultGridSize", value);
				else if (name.find(".defaultView") != std::string::npos)
					Settings::getInstance()->setString(name, value);
				else if (name.find(".gridSize") != std::string::npos)
					Settings::getInstance()->setString(name, value);
				else if (Utils::String::startsWith(name, "subset."))
					Settings::getInstance()->setString(name, value);
			}
		}
		systemConf.close();

		for (auto system : SystemData::sSystemVector)
		{
			auto defaultView = Settings::getInstance()->getString(system->getName() + ".defaultView");
			auto gridSizeOverride = Vector2f::parseString(Settings::getInstance()->getString(system->getName() + ".gridSize"));
			system->setSystemViewMode(defaultView, gridSizeOverride, false);
		}
	}
	else
		LOG(LogError) << "Unable to open " << fileName;
}

void GuiMenu::editKeyboardMappings(Window *window, IKeyboardMapContainer* mapping, bool editable)
{
	window->pushGui(new GuiKeyMappingEditor(window, mapping, editable));
}

bool GuiMenu::hitTest(int x, int y, Transform4x4f& parentTransform, std::vector<GuiComponent*>* pResult)
{
	if (pResult) pResult->push_back(this); // Always return this as it's a fake fullscreen, so we always have click events
	GuiComponent::hitTest(x, y, parentTransform, pResult);
	return true;
}

bool GuiMenu::onMouseClick(int button, bool pressed, int x, int y)
{
	if (pressed && button == 1 && !mMenu.isMouseOver())
	{
		delete this;
		return true;
	}

	return (button == 1);
}

#ifdef BATOCERA
void GuiMenu::openUnmountDriveSettings()
{
	Window *window = mWindow;
	auto s = new GuiSettings(mWindow, _("SAFELY EJECT A DISK").c_str());
	auto optionsStorage = std::make_shared<OptionListComponent<std::string>>(window, _("MERGED DRIVE"), false);

	// Ask the manager for a list of merged drives that can be ejected
	std::vector<std::string> merged_drives = ApiSystem::getInstance()->getEjectableDrives();
    
	bool found = false;
	for(const auto& line : merged_drives)
	{
		size_t delimiter = line.find(":");
		if (delimiter != std::string::npos)
		{
			std::string name = line.substr(0, delimiter);
			std::string path = line.substr(delimiter + 1);
			optionsStorage->add(name, path, false);
			found = true;
		}
	}
	
	if (!found) {
		optionsStorage->add(_("NO MERGED DRIVES FOUND"), "", true);
	} else {
		optionsStorage->selectFirstItem();
	}

	s->addWithLabel(_("MERGED DRIVE"), optionsStorage);

	s->addEntry(_("EJECT"), false, [s, optionsStorage, window]
	{
		std::string path = optionsStorage->getSelected();
		if (path.empty()) {
			window->pushGui(new GuiMsgBox(window, _("NO DRIVE SELECTED")));
			return;
		}

		window->pushGui(new GuiMsgBox(window, "ARE YOU SURE YOU WANT TO EJECT THIS DRIVE?\n\nThis will unmount the drive and remove it from the boot configuration.",
			"YES, EJECT", [s, window, path]
			{
				auto* ac = window->createAsyncNotificationComponent();
				ac->updateText(_("Ejecting..."));

				window->postToUiThread([window, ac, path, s]() {
					bool success = ApiSystem::getInstance()->ejectDrive(path);
					
					window->postToUiThread([window, ac, success, s]() {
						ac->close();

						if (success) {
							window->pushGui(new GuiMsgBox(window, "DEVICE EJECTED SAFELY.\nGAME LISTS WILL REFRESH WHEN YOU CLICK OK.", "OK", [window, s] {
								s->close(); 
                                if (ViewController::get()) {
                                    if (ThreadedScraper::isRunning() || ThreadedHasher::isRunning()) {
                                        return;
                                    }
                                    Scripting::fireEvent("update-gamelists");
                                    ViewController::reloadAllGames(window, true, true);
                                }
							}));
						} else {
							window->pushGui(new GuiMsgBox(window, "FAILED TO EJECT DEVICE.", "OK"));
						}
					});
				});
			}, "NO", nullptr));
	});

	mWindow->pushGui(s);
}
#endif
