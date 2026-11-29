#pragma once

#include "LiveHeelScanner.h"
#include "OStimModule.h"

#include <intrin.h>

extern "C"
{
    using MH_STATUS = int;
    MH_STATUS __stdcall MH_Initialize(void);
    MH_STATUS __stdcall MH_CreateHook(void* target, void* detour, void** original);
    MH_STATUS __stdcall MH_EnableHook(void* target);
    const char* __stdcall MH_StatusToString(MH_STATUS status);
}

namespace TMS::OStimKeepHeels
{
    class StripInterceptor
    {
    public:
        static StripInterceptor& GetSingleton()
        {
            static StripInterceptor singleton;
            return singleton;
        }

        bool Install()
        {
            if (installed_) {
                return true;
            }

            if (!OStimModule::GetSingleton().Refresh()) {
                return false;
            }

            REL::Relocation<UnequipItem_t> target{ RELOCATION_ID(53950, 54774) };
            if (!target.address()) {
                spdlog::error("StripGuard: Actor.UnequipItem relocation resolved to null");
                return false;
            }

            constexpr MH_STATUS kMhOk = 0;
            constexpr MH_STATUS kMhAlreadyInitialized = 1;

            const auto initStatus = MH_Initialize();
            if (initStatus != kMhOk && initStatus != kMhAlreadyInitialized) {
                spdlog::error("StripGuard: MH_Initialize failed status={} ({})", initStatus, MhStatusName(initStatus));
                return false;
            }

            const auto createStatus = MH_CreateHook(
                reinterpret_cast<void*>(target.address()),
                reinterpret_cast<void*>(&Thunk),
                reinterpret_cast<void**>(&original_));
            if (createStatus != kMhOk) {
                spdlog::error("StripGuard: MH_CreateHook failed target=0x{:X} status={} ({})",
                    target.address(), createStatus, MhStatusName(createStatus));
                return false;
            }

            const auto enableStatus = MH_EnableHook(reinterpret_cast<void*>(target.address()));
            if (enableStatus != kMhOk) {
                spdlog::error("StripGuard: MH_EnableHook failed target=0x{:X} status={} ({})",
                    target.address(), enableStatus, MhStatusName(enableStatus));
                return false;
            }

            installed_ = true;
            spdlog::info("StripGuard: Actor.UnequipItem hook installed");
            spdlog::debug("StripGuard: hook target=0x{:X}", target.address());
            return true;
        }

    private:
        using UnequipItem_t = void (*)(
            RE::BSScript::IVirtualMachine*,
            RE::VMStackID,
            RE::Actor*,
            RE::TESForm*,
            bool,
            bool);

        static const char* MhStatusName(MH_STATUS status)
        {
            const char* name = MH_StatusToString(status);
            return name ? name : "<unknown>";
        }

        static const char* ActorName(RE::Actor* actor)
        {
            if (!actor) {
                return "<null>";
            }

            const auto* name = actor->GetDisplayFullName();
            return (name && *name) ? name : "<unnamed>";
        }

        static const char* ActorKind(RE::Actor* actor)
        {
            return actor && actor == RE::PlayerCharacter::GetSingleton() ? "PLAYER" : "NPC";
        }

        static bool ShouldBlock(RE::Actor* actor, RE::TESForm* item, std::uintptr_t caller)
        {
            if (!OStimModule::GetSingleton().Contains(caller)) {
                return false;
            }

            if (spdlog::should_log(spdlog::level::trace)) {
                spdlog::trace("StripGuard: REQUEST actorForm={:08X} item={:08X} caller=0x{:X}",
                    actor ? actor->GetFormID() : 0u,
                    item ? item->GetFormID() : 0u,
                    caller);
            }

            if (!actor || !item) {
                spdlog::debug("StripGuard: PASS reason=null-actor-or-item");
                return false;
            }

            auto* armor = item->As<RE::TESObjectARMO>();
            if (!armor || !armor->HasPartOf(RE::BGSBipedObjectForm::BipedObjectSlot::kFeet)) {
                return false;
            }

            const bool debug = spdlog::should_log(spdlog::level::debug);
            auto* wornFeet = actor->GetWornArmor(RE::BGSBipedObjectForm::BipedObjectSlot::kFeet, false);
            if (wornFeet != armor) {
                if (debug) {
                    spdlog::debug("StripGuard: PASS kind={} actor='{}' actorForm={:08X} requestedArmor={:08X} wornFeet={:08X} reason=not-current-worn-feet caller=0x{:X}",
                        ActorKind(actor), ActorName(actor), actor->GetFormID(), armor->GetFormID(),
                        wornFeet ? wornFeet->GetFormID() : 0u, caller);
                }
                return false;
            }

            if (!actor->Is3DLoaded() || !actor->Get3D(false)) {
                if (debug) {
                    spdlog::debug("StripGuard: PASS kind={} actor='{}' actorForm={:08X} armor={:08X} reason=3d-not-loaded caller=0x{:X}",
                        ActorKind(actor), ActorName(actor), actor->GetFormID(), armor->GetFormID(), caller);
                }
                return false;
            }

            const auto heel = LiveHeelScanner::Scan(actor);
            if (!heel.found) {
                if (debug) {
                    spdlog::debug("StripGuard: PASS kind={} actor='{}' actorForm={:08X} armor={:08X} reason=no-live-HH_OFFSET caller=0x{:X}",
                        ActorKind(actor), ActorName(actor), actor->GetFormID(), armor->GetFormID(), caller);
                }
                return false;
            }

            if (spdlog::should_log(spdlog::level::info)) {
                spdlog::info(
                    "StripGuard: BLOCK kind={} actor='{}' actorForm={:08X} armor={:08X} HH_OFFSET={:.4f} node='{}'",
                    ActorKind(actor), ActorName(actor), actor->GetFormID(), armor->GetFormID(),
                    heel.height, heel.nodeName);
            }
            return true;
        }

        static void Thunk(
            RE::BSScript::IVirtualMachine* vm,
            RE::VMStackID stackID,
            RE::Actor* actor,
            RE::TESForm* item,
            bool preventEquip,
            bool silent)
        {
            const auto caller = reinterpret_cast<std::uintptr_t>(_ReturnAddress());
            if (ShouldBlock(actor, item, caller)) {
                return;
            }

            if (original_) {
                original_(vm, stackID, actor, item, preventEquip, silent);
            }
        }

        inline static UnequipItem_t original_{ nullptr };
        bool installed_{ false };
    };
}
