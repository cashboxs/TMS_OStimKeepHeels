#pragma once

#include <filesystem>
#include <spdlog/common.h>

namespace TMS::OStimKeepHeels
{
    struct Config
    {
        bool enabled{ true };
        spdlog::level::level_enum logLevel{ spdlog::level::info };

        static Config Load(const std::filesystem::path& path);
    };
}
