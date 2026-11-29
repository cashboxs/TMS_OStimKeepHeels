#include "PCH.h"
#include "Logger.h"

namespace TMS::OStimKeepHeels
{
    bool InitializeLogger()
    {
        auto logDir = SKSE::log::log_directory();
        if (!logDir) {
            return false;
        }

        auto path = *logDir;
        path /= "TMS_OStimKeepHeels.log";

        auto logger = spdlog::basic_logger_mt("TMS_OStimKeepHeels", path.string(), true);
        spdlog::set_default_logger(std::move(logger));
        spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
        spdlog::set_level(spdlog::level::info);
        spdlog::flush_on(spdlog::level::info);
        return true;
    }
}
