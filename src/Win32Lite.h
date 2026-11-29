#pragma once

namespace TMS::OStimKeepHeels::Win32Lite
{
    using ModuleHandle = void*;

    extern "C" __declspec(dllimport) ModuleHandle __stdcall GetModuleHandleW(
        const wchar_t* moduleName) noexcept;
}
