// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <ds3231.h>
#include <mutex>

#include <Cirmox/Time/Clock.h>

#include "Cirmox/Data/Unit/Temperature.h"

namespace Cirmox
{
    class FEspDs3231Clock final : public IClock
    {
    public:
        explicit FEspDs3231Clock(ClockId InId) noexcept;
        ~FEspDs3231Clock() override;

        [[nodiscard]] FResult Initialize(i2c_port_t Port, gpio_num_t Sda, gpio_num_t Scl);

        [[nodiscard]] TResult<FDateTime> Now() const override;

        [[nodiscard]] FResult SetTime(const FDateTime& Time) override;

        [[nodiscard]] TResult<FTemperature> GetTemperature() const;

    private:
        mutable std::mutex Mutex;

        mutable i2c_dev_t Device{};
        bool Initialized = false;
    };
}
