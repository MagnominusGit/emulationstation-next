#pragma once
#ifndef ES_APP_MENUS_MENU_COMMAND_H
#define ES_APP_MENUS_MENU_COMMAND_H

#include <functional>
#include <string>
#include <utility>
#include <vector>

// Running the shell commands of config-driven menus.

namespace menus
{
	struct CommandResult
	{
		int exitCode = -1;
		std::string output; // stdout only

		bool ok() const { return exitCode == 0; }
	};

	// Wraps a value in single quotes for /bin/sh.
	std::string shellQuote(const std::string& value);

	// Replaces each {name} with the shell-quoted value `lookup` returns for it.
	// Names `lookup` doesn't know, and ${VAR} shell expansions, are left untouched.
	std::string substitute(const std::string& command, const std::function<bool(const std::string& name, std::string& value)>& lookup);

	// Runs through /bin/sh -c, capturing stdout. Blocks until the command exits.
	CommandResult runCommand(const std::string& command);

	// First line of the output, trimmed.
	std::string firstLine(const std::string& output);

	// One option per line: "value<TAB>label", or "value label" (split at the first space), or "value".
	std::vector<std::pair<std::string, std::string>> parseOptions(const std::string& output);
}

#endif // ES_APP_MENUS_MENU_COMMAND_H
