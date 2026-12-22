// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <compare>
#include <cstdint>

#include <Cirmox/Util/Result.h>

namespace Cirmox
{
    enum class ETemperatureUnit : uint8_t
    {
        Celsius,
        Kelvin,
        Fahrenheit
    };

    class FTemperature
    {
    public:
        constexpr FTemperature() noexcept = default;

        [[nodiscard]] static constexpr FTemperature FromCelsius(float Value) noexcept { return FTemperature{Value}; }

        [[nodiscard]] static constexpr FTemperature FromKelvin(float Value) noexcept { return FTemperature{Value - 273.15f}; }

        [[nodiscard]] static constexpr FTemperature FromFahrenheit(float Value) noexcept { return FTemperature{(Value - 32.0f) * (5.0f / 9.0f)}; }

        [[nodiscard]] static constexpr TResult<FTemperature> From(float Value, ETemperatureUnit Unit)
        {
            switch (Unit)
            {
            case ETemperatureUnit::Celsius:
                return Ok(FromCelsius(Value));

            case ETemperatureUnit::Kelvin:
                return Ok(FromKelvin(Value));

            case ETemperatureUnit::Fahrenheit:
                return Ok(FromFahrenheit(Value));

            default:
                return Err(EErrorCode::InvalidArgument, "Invalid temperature unit");
            }
        }

        [[nodiscard]] constexpr float ToCelsius() const noexcept { return Celsius; }

        [[nodiscard]] constexpr float ToKelvin() const noexcept { return Celsius + 273.15f; }

        [[nodiscard]] constexpr float ToFahrenheit() const noexcept { return Celsius * (9.0f / 5.0f) + 32.0f; }

        [[nodiscard]] constexpr TResult<float> To(ETemperatureUnit Unit) const
        {
            switch (Unit)
            {
            case ETemperatureUnit::Celsius:
                return Ok(ToCelsius());

            case ETemperatureUnit::Kelvin:
                return Ok(ToKelvin());

            case ETemperatureUnit::Fahrenheit:
                return Ok(ToFahrenheit());

            default:
                return Err(EErrorCode::InvalidArgument, "Invalid temperature unit");
            }
        }

        constexpr auto operator<=>(const FTemperature&) const noexcept = default;

    private:
        constexpr explicit FTemperature(float InCelsius) noexcept : Celsius(InCelsius) {}

        float Celsius = 0.0f;
    };
}
