#include "PCH.h"
#include "OStimModule.h"
#include "Win32Lite.h"

namespace TMS::OStimKeepHeels
{
    namespace
    {
        constexpr std::uint16_t kDosMagic = 0x5A4D;
        constexpr std::uint32_t kNtSignature = 0x00004550;
        constexpr std::uint16_t kPe32PlusMagic = 0x020B;

        template <class T>
        T Read(std::uintptr_t address)
        {
            return *reinterpret_cast<const T*>(address);
        }
    }

    OStimModule& OStimModule::GetSingleton()
    {
        static OStimModule singleton;
        return singleton;
    }

    bool OStimModule::Refresh()
    {
        base_ = 0;
        size_ = 0;

        const auto moduleHandle = Win32Lite::GetModuleHandleW(L"OStim.dll");
        if (!moduleHandle) {
            spdlog::warn("OStim.dll is not loaded; StripGuard will remain inactive");
            return false;
        }

        const auto base = reinterpret_cast<std::uintptr_t>(moduleHandle);
        if (Read<std::uint16_t>(base) != kDosMagic) {
            spdlog::error("OStim.dll has an invalid DOS header");
            return false;
        }

        const auto eLfanew = Read<std::int32_t>(base + 0x3C);
        if (eLfanew <= 0 || eLfanew > 0x100000) {
            spdlog::error("OStim.dll has an invalid PE header offset ({})", eLfanew);
            return false;
        }

        const auto nt = base + static_cast<std::uintptr_t>(eLfanew);
        if (Read<std::uint32_t>(nt) != kNtSignature) {
            spdlog::error("OStim.dll has an invalid NT signature");
            return false;
        }

        const auto optionalHeader = nt + 24;
        if (Read<std::uint16_t>(optionalHeader) != kPe32PlusMagic) {
            spdlog::error("OStim.dll is not PE32+");
            return false;
        }

        const auto sizeOfImage = Read<std::uint32_t>(optionalHeader + 0x38);
        if (sizeOfImage < 0x1000 || sizeOfImage > 0x40000000u) {
            spdlog::error("OStim.dll has a suspicious SizeOfImage=0x{:X}", sizeOfImage);
            return false;
        }

        base_ = base;
        size_ = static_cast<std::size_t>(sizeOfImage);

        spdlog::debug("OStim.dll image range base=0x{:X} size=0x{:X}", base_, size_);
        return true;
    }

    bool OStimModule::IsLoaded() const noexcept
    {
        return base_ != 0 && size_ != 0;
    }

    bool OStimModule::Contains(std::uintptr_t address) const noexcept
    {
        return IsLoaded() && address >= base_ && address - base_ < size_;
    }
}
