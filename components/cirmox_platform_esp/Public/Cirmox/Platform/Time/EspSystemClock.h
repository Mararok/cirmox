// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Time/SystemClock.h>

namespace Cirmox
{
    class FEspSystemClock final : public ISystemClock
    {
    public:
        FEspSystemClock() = default;

        [[nodiscard]] FResult SetTime(const FDateTime& Time) override;
    };
}
