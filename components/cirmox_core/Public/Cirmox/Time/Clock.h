// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <chrono>
#include "Cirmox/Util/Result.h"
#include "ClockTypes.h"

namespace Cirmox
{
    class IClock
    {
    public:
        virtual ~IClock() = default;

        [[nodiscard]] virtual TResult<ClockTimePoint> Now() const = 0;
        virtual TResult<void> SetTime(ClockTimePoint Time) = 0;
    };
}
