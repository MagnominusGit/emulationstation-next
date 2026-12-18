#include "menus/MenuCommand.h"

#include "Log.h"

#include <array>
#include <cstdio>
#include <sstream>

#if !defined(WIN32)
#include <sys/wait.h>
#endif

namespace menus
{
	namespace
	{
		std::string trim(const std::string& s)
		{
			size_t start = s.find_first_not_of(" \t\r\n");
			if (start == std::string::npos)
				return "";

			size_t end = s.find_last_not_of(" \t\r\n");
			return s.substr(start, end - start + 1);
		}

		bool isNameChar(char c)
		{
			return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
		}
	}

	std::string shellQuote(const std::string& value)
	{
		std::string quoted = "'";
		for (char c : value)
		{
			if (c == '\'')
				quoted += "'\\''";
			else
				quoted += c;
		}

		quoted += "'";
		return quoted;
	}

	std::string substitute(const std::string& command, const std::function<bool(const std::string& name, std::string& value)>& lookup)
	{
		std::string result;
		result.reserve(command.size());

		size_t i = 0;
		while (i < command.size())
		{
			char c = command[i];
			if (c == '{' && (i == 0 || command[i - 1] != '$'))
			{
				size_t end = i + 1;
				while (end < command.size() && isNameChar(command[end]))
					end++;

				if (end < command.size() && command[end] == '}' && end > i + 1)
				{
					std::string name = command.substr(i + 1, end - i - 1);
					std::string value;
					if (lookup && lookup(name, value))
					{
						result += shellQuote(value);
						i = end + 1;
						continue;
					}
				}
			}

			result += c;
			i++;
		}

		return result;
	}

	CommandResult runCommand(const std::string& command)
	{
		CommandResult result;

#if defined(WIN32)
		FILE* pipe = _popen(command.c_str(), "r");
#else
		FILE* pipe = popen(command.c_str(), "r");
#endif
		if (pipe == nullptr)
		{
			LOG(LogError) << "Menus: could not run '" << command << "'";
			return result;
		}

		std::array<char, 512> buffer;
		size_t read;
		while ((read = fread(buffer.data(), 1, buffer.size(), pipe)) > 0)
			result.output.append(buffer.data(), read);

#if defined(WIN32)
		result.exitCode = _pclose(pipe);
#else
		int status = pclose(pipe);
		result.exitCode = (status != -1 && WIFEXITED(status)) ? WEXITSTATUS(status) : -1;
#endif

		LOG(LogInfo) << "Menus: ran '" << command << "' -> " << result.exitCode;
		return result;
	}

	std::string firstLine(const std::string& output)
	{
		size_t end = output.find('\n');
		return trim(end == std::string::npos ? output : output.substr(0, end));
	}

	std::vector<std::pair<std::string, std::string>> parseOptions(const std::string& output)
	{
		std::vector<std::pair<std::string, std::string>> options;

		std::istringstream stream(output);
		std::string line;
		while (std::getline(stream, line))
		{
			if (!line.empty() && line.back() == '\r')
				line.pop_back();

			if (trim(line).empty())
				continue;

			size_t split = line.find('\t');
			if (split == std::string::npos)
				split = line.find(' ');

			std::string value = trim(split == std::string::npos ? line : line.substr(0, split));
			std::string label = split == std::string::npos ? "" : trim(line.substr(split + 1));
			if (value.empty())
				continue;

			options.push_back(std::make_pair(value, label.empty() ? value : label));
		}

		return options;
	}
}
