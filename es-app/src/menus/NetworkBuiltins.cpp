// Builtins for NETWORK SETTINGS (menus.d/10-network.xml) that stay in C++: the IP address
// (one row, or a row that lists them all), ENABLE WI-FI and LOCAL PLAY MODE (both reconnect
// at once and rebuild the menu, since the rows below them depend on them), and the
// WI-FI NETWORKS scanner.
// Moved here from GuiMenu.cpp (openNetworkSettings).

#include "menus/MenuBuiltins.h"
#include "menus/MenuConfig.h"

#include "ApiSystem.h"
#include "LocaleES.h"
#include "SystemConf.h"
#include "ThemeData.h"
#include "Window.h"
#include "components/MenuComponent.h"
#include "components/SwitchComponent.h"
#include "components/TextComponent.h"
#include "guis/GuiMsgBox.h"
#include "guis/GuiWifi.h"

namespace menus
{
	namespace
	{
		std::string labelOf(BuiltinRowContext& c, const std::string& defaultLabel)
		{
			return c.node->has("label") ? _(c.node->attr("label").c_str()) : defaultLabel;
		}

		bool connectWifi()
		{
			auto conf = SystemConf::getInstance();
			return ApiSystem::getInstance()->enableWifi(conf->get("wifi.ssid"), conf->get("wifi.key"), conf->get("wifi.country"));
		}
	}

	void registerNetworkBuiltins()
	{
		// One address, or the first one with (+): pressing it lists them all.
		MenuBuiltins::registerRows("ip-address", [](BuiltinRowContext& c)
		{
			auto theme = ThemeData::getMenuTheme();
			std::shared_ptr<Font> font = theme->Text.font;
			unsigned int color = theme->Text.color;

			Window* window = c.window;
			std::string label = labelOf(c, _("IP ADDRESS"));
			auto ips = ApiSystem::getInstance()->getIpAddresses();

			if (ips.empty())
				c.menu->addWithLabel(label, std::make_shared<TextComponent>(window, _("NOT CONNECTED"), font, color));
			else if (ips.size() == 1)
				c.menu->addWithLabel(label, std::make_shared<TextComponent>(window, ips[0], font, color));
			else
			{
				ComponentListRow row;
				row.addElement(std::make_shared<TextComponent>(window, label, font, color), true);
				row.addElement(std::make_shared<TextComponent>(window, ips[0] + " (+)", font, color), false);
				row.makeAcceptInputHandler([window, ips]
				{
					std::string ipList = _("AVAILABLE IP ADDRESSES:\n\n");
					for (const auto& ip : ips)
						ipList += ip + "\n";

					ipList.pop_back();
					window->pushGui(new GuiMsgBox(window, ipList, _("OK"), nullptr));
				});

				c.menu->addRow(row, c.focus);
			}
		});

		// ENABLE WI-FI connects or disconnects at once. A new WI-FI COUNTRY, which its own row
		// stores just before this runs, reconnects when the menu closes.
		MenuBuiltins::registerRows("wifi-enable", [](BuiltinRowContext& c)
		{
			if (c.addSaveFunc == nullptr)
				return;

			Window* window = c.window;
			const bool baseWifiEnabled = SystemConf::getInstance()->getBool("wifi.enabled");
			const std::string baseCountry = SystemConf::getInstance()->get("wifi.country");

			auto enableWifi = std::make_shared<SwitchComponent>(window);
			enableWifi->setState(baseWifiEnabled);
			c.menu->addWithLabel(labelOf(c, _("ENABLE WI-FI")), enableWifi, nullptr, "", c.focus);

			auto rebuild = c.requestRebuild;
			enableWifi->setOnChangedCallback([enableWifi, baseWifiEnabled, rebuild]
			{
				bool wifiEnabled = enableWifi->getState();
				if (wifiEnabled == baseWifiEnabled)
					return;

				SystemConf::getInstance()->setBool("wifi.enabled", wifiEnabled);

				if (wifiEnabled)
					connectWifi();
				else
					ApiSystem::getInstance()->disableWifi();

				if (rebuild != nullptr)
					rebuild();
			});

			c.addSaveFunc([enableWifi, baseWifiEnabled, baseCountry, window]
			{
				bool wifiEnabled = enableWifi->getState();
				SystemConf::getInstance()->setBool("wifi.enabled", wifiEnabled);

				if (wifiEnabled)
				{
					if (baseCountry != SystemConf::getInstance()->get("wifi.country") || !baseWifiEnabled)
					{
						if (connectWifi())
							window->pushGui(new GuiMsgBox(window, _("WI-FI ENABLED")));
						else
							window->pushGui(new GuiMsgBox(window, _("WI-FI CONFIGURATION ERROR")));
					}
				}
				else if (baseWifiEnabled)
					ApiSystem::getInstance()->disableWifi();
			});
		});

		// LOCAL PLAY MODE turns the Wi-Fi into an ad-hoc network for netplay, if the chip can.
		MenuBuiltins::registerRows("local-play", [](BuiltinRowContext& c)
		{
			if (!ApiSystem::getInstance()->isWifiAPModeSupported())
				return;

			auto enableAdhoc = std::make_shared<SwitchComponent>(c.window);
			enableAdhoc->setState(SystemConf::getInstance()->getBool("wifi.adhoc.enabled"));
			c.menu->addWithLabel(labelOf(c, _("LOCAL PLAY MODE")), enableAdhoc, nullptr, "", c.focus);

			auto rebuild = c.requestRebuild;
			enableAdhoc->setOnChangedCallback([enableAdhoc, rebuild]
			{
				auto conf = SystemConf::getInstance();

				std::string adhocId = conf->get("wifi.adhoc.id");
				conf->set("wifi.adhoc.id", adhocId.empty() ? "1" : adhocId);

				conf->set("global.netplay.host", "192.168.80.1");
				conf->set("global.netplay.port", "55435");
				conf->set("global.netplay.relay", "none");

				conf->setBool("wifi.adhoc.enabled", enableAdhoc->getState());
				conf->saveSystemConf();

				if (conf->getBool("wifi.enabled"))
				{
					ApiSystem::getInstance()->disableWifi();
					connectWifi();
				}

				if (rebuild != nullptr)
					rebuild();
			});
		});

		MenuBuiltins::registerOpener("wifi-networks", [](Window* window)
		{
			window->pushGui(new GuiWifi(window, _("WI-FI NETWORKS")));
		}, [] { return _("WI-FI NETWORKS"); });
	}
}
