#include "PCH.h"
#include "Logger.h"
#include "Config.h"
#include "StripInterceptor.h"

namespace
{
    void OnSKSEMessage(SKSE::MessagingInterface::Message* message)
    {
        if (!message) {
            return;
        }

        if (message->type == SKSE::MessagingInterface::kDataLoaded) {
            if (!TMS::OStimKeepHeels::StripInterceptor::GetSingleton().Install()) {
                spdlog::warn("StripGuard is inactive");
            }
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    SKSE::Init(skse);

    if (!TMS::OStimKeepHeels::InitializeLogger()) {
        return false;
    }

    const auto config = TMS::OStimKeepHeels::Config::Load(
        "Data/SKSE/Plugins/TMS_OStimKeepHeels.ini");
    spdlog::set_level(config.logLevel);
    spdlog::flush_on(config.logLevel);

    spdlog::info("OStim Keep Heels v1.0.0");
    spdlog::info("Runtime: {}", REL::Module::get().version().string());

    spdlog::info("Config: Enabled={} LogLevel={}", config.enabled,
        spdlog::level::to_string_view(config.logLevel));

    if (!config.enabled) {
        spdlog::info("StripGuard is disabled by configuration");
        return true;
    }

    const auto* messaging = SKSE::GetMessagingInterface();
    if (!messaging || !messaging->RegisterListener(OnSKSEMessage)) {
        spdlog::critical("Failed to register SKSE messaging listener");
        return false;
    }

    return true;
}
