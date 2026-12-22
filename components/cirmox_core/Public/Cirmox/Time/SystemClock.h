// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Time/Clock.h>

namespace Cirmox
{
    class ISystemClock : public IClock
    {
    public:
        [[nodiscard]] TResult<FDateTime> Now() const override { return Ok(FDateTime{std::chrono::system_clock::now()}); }

    protected:
        ISystemClock() noexcept : IClock(ClockIds::System) {}
    };
}
