// Copyright (c) 2026 Andrzej Wasiak. All rights reserved.

#pragma once

#include <Cirmox/Time/Clock.h>

#include "ClockTypes.h"

namespace Cirmox
{
    class ISystemClock : public IClock
    {
    public:
        [[nodiscard]] TResult<ClockTimePoint> Now() const override { return Ok(std::chrono::system_clock::now()); }
    };
}
