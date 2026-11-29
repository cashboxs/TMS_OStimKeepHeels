#pragma once

namespace TMS::OStimKeepHeels
{
    struct HeelScanResult
    {
        bool found{ false };
        float height{ 0.0f };
        std::string nodeName;
    };

    class LiveHeelScanner
    {
    public:
        static HeelScanResult Scan(RE::Actor* actor);
    };
}
