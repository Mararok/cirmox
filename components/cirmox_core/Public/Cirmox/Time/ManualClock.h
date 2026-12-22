// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Time/Clock.h>

namespace Cirmox
{
    class FManualClock : public IClock
    {
    public:
        explicit FManualClock(ClockId InId, FDateTime InTime = {}) noexcept : IClock(InId), Time(InTime) {}

        [[nodiscard]] TResult<FDateTime> Now() const override { return Ok(Time); }

        [[nodiscard]] FResult SetTime(const FDateTime& InTime) override
        {
            Time = InTime;
            return Ok();
        }

        void Advance(ClockDuration Duration) noexcept { Time += Duration; }

    private:
        FDateTime Time;
    };
}
