// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Time/TimeTypes.h>
#include <Cirmox/Util/Result.h>

namespace Cirmox
{
    class IClock
    {
    public:
        virtual ~IClock() = default;

        IClock(const IClock&) = delete;
        IClock(IClock&&) = delete;

        IClock& operator=(const IClock&) = delete;
        IClock& operator=(IClock&&) = delete;

        [[nodiscard]] ClockId GetId() const noexcept { return Id; }

        [[nodiscard]] virtual TResult<FDateTime> Now() const = 0;

        [[nodiscard]] virtual FResult SetTime(const FDateTime& Time) = 0;

    protected:
        explicit IClock(ClockId InId) noexcept : Id(InId) {}

    private:
        const ClockId Id;
    };
}
