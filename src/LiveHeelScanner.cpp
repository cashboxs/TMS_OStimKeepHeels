#include "PCH.h"
#include "LiveHeelScanner.h"

namespace TMS::OStimKeepHeels
{
    namespace
    {
        constexpr std::string_view kHeelOffsetName = "HH_OFFSET";
        constexpr float kMinValidOffset = 0.001f;
        constexpr float kMaxValidOffset = 20.0f;
    }

    HeelScanResult LiveHeelScanner::Scan(RE::Actor* actor)
    {
        HeelScanResult result;
        if (!actor || !actor->Is3DLoaded()) {
            return result;
        }

        auto* root = actor->Get3D(false);
        if (!root) {
            return result;
        }

        const RE::BSFixedString heelOffsetName(kHeelOffsetName);

        RE::BSVisit::TraverseScenegraphObjects(root, [&](RE::NiAVObject* object) {
            if (!object) {
                return RE::BSVisit::BSVisitControl::kContinue;
            }

            auto* extra = object->GetExtraData(heelOffsetName);
            if (!extra) {
                return RE::BSVisit::BSVisitControl::kContinue;
            }

            auto* heelOffset = netimmerse_cast<RE::NiFloatExtraData*>(extra);
            if (!heelOffset) {
                return RE::BSVisit::BSVisitControl::kContinue;
            }

            const float value = heelOffset->value;
            if (!std::isfinite(value) || value <= kMinValidOffset || value > kMaxValidOffset) {
                return RE::BSVisit::BSVisitControl::kContinue;
            }

            if (!result.found || value > result.height) {
                result.found = true;
                result.height = value;
                result.nodeName = object->name.c_str() ? object->name.c_str() : "<unnamed>";
            }

            return RE::BSVisit::BSVisitControl::kContinue;
        });

        return result;
    }
}
