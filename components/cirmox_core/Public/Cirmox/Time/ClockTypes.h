// Copyright (c) 2026-present Andrzej Wasiak. All rights reserved.

#pragma once

#include <chrono>
#include <cstdint>

namespace Cirmox
{
    using ClockId = uint32_t;
    using ClockTimePoint = std::chrono::system_clock::time_point;
    using ClockDuration = std::chrono::system_clock::duration;

    namespace ClockIds
    {
        inline constexpr ClockId Invalid = 0;
        inline constexpr ClockId System = 1;
    }
}
