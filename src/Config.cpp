#include "Config.h"

#include <fstream>
#include <spdlog/spdlog.h>
#include <string>
#include <string_view>
#include <system_error>

namespace TMS::OStimKeepHeels
{
    namespace
    {
        std::string_view Trim(std::string_view value)
        {
            constexpr std::string_view whitespace = " \t\r\n";
            const auto first = value.find_first_not_of(whitespace);
            if (first == std::string_view::npos) {
                return {};
            }
            return value.substr(first, value.find_last_not_of(whitespace) - first + 1);
        }

        std::string Normalize(std::string_view value)
        {
            std::string result(Trim(value));
            for (auto& c : result) {
                if (c >= 'A' && c <= 'Z') {
                    c = static_cast<char>(c + ('a' - 'A'));
                }
            }
            return result;
        }
    }

    Config Config::Load(const std::filesystem::path& path)
    {
        Config config;
        std::ifstream file(path);
        if (!file) {
            std::error_code error;
            const bool exists = std::filesystem::exists(path, error);
            if (exists || error) {
                spdlog::warn("Unable to read INI; using defaults");
            }
            return config;
        }

        std::string section;
        std::string line;
        bool firstLine = true;
        while (std::getline(file, line)) {
            if (firstLine) {
                firstLine = false;
                if (line.starts_with("\xEF\xBB\xBF")) {
                    line.erase(0, 3);
                }
            }

            auto entry = Trim(std::string_view(line).substr(0, line.find_first_of(";#")));
            if (entry.empty()) {
                continue;
            }
            if (entry.front() == '[' && entry.back() == ']') {
                section = Normalize(entry.substr(1, entry.size() - 2));
                continue;
            }
            const auto separator = entry.find('=');
            if (separator == std::string_view::npos) {
                continue;
            }
            const auto key = Normalize(entry.substr(0, separator));
            const auto value = Normalize(entry.substr(separator + 1));

            if (section == "general" && key == "enabled") {
                if (value == "true" || value == "1") {
                    config.enabled = true;
                } else if (value == "false" || value == "0") {
                    config.enabled = false;
                } else {
                    config.enabled = true;
                    spdlog::warn("Invalid General.Enabled '{}'; using true", value);
                }
            } else if (section == "logging" && key == "level") {
                if (value == "trace") {
                    config.logLevel = spdlog::level::trace;
                } else if (value == "debug") {
                    config.logLevel = spdlog::level::debug;
                } else if (value == "info") {
                    config.logLevel = spdlog::level::info;
                } else if (value == "warn" || value == "warning") {
                    config.logLevel = spdlog::level::warn;
                } else if (value == "error") {
                    config.logLevel = spdlog::level::err;
                } else if (value == "critical") {
                    config.logLevel = spdlog::level::critical;
                } else if (value == "off") {
                    config.logLevel = spdlog::level::off;
                } else {
                    config.logLevel = spdlog::level::info;
                    spdlog::warn("Invalid Logging.Level '{}'; using info", value);
                }
            }
        }

        if (file.bad() || (!file.eof() && file.fail())) {
            spdlog::warn("Error reading INI; using defaults");
            return {};
        }
        return config;
    }
}
