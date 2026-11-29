#pragma once

namespace TMS::OStimKeepHeels
{
    class OStimModule
    {
    public:
        static OStimModule& GetSingleton();

        bool Refresh();
        [[nodiscard]] bool IsLoaded() const noexcept;
        [[nodiscard]] bool Contains(std::uintptr_t address) const noexcept;

    private:
        std::uintptr_t base_{ 0 };
        std::size_t size_{ 0 };
    };
}
