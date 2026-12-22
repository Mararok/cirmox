// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Platform/Time/EspDs3231Clock.h>

#include <chrono>
#include <ctime>

namespace Cirmox
{
    FEspDs3231Clock::FEspDs3231Clock(ClockId InId) noexcept : IClock(InId) {}

    FEspDs3231Clock::~FEspDs3231Clock()
    {
        if (Initialized) { static_cast<void>(ds3231_free_desc(&Device)); }
    }

    FResult FEspDs3231Clock::Initialize(i2c_port_t Port, gpio_num_t Sda, gpio_num_t Scl)
    {
        std::scoped_lock Lock(Mutex);

        if (Initialized) { return Err(EErrorCode::AlreadyInitialized, "DS3231 already initialized"); }

        const auto Result = ds3231_init_desc(&Device, Port, Sda, Scl);

        if (Result != ESP_OK) { return Err(EErrorCode::PlatformError, "Failed to initialize DS3231", Result); }

        Initialized = true;

        return Ok();
    }

    TResult<FDateTime> FEspDs3231Clock::Now() const
    {
        using namespace std::chrono;

        std::scoped_lock Lock(Mutex);

        if (!Initialized) { return Err(EErrorCode::NotInitialized, "DS3231 not initialized"); }

        bool OscillatorStopped = false;

        auto Result = ds3231_get_oscillator_stop_flag(&Device, &OscillatorStopped);

        if (Result != ESP_OK) { return Err(EErrorCode::ReadFailed, "Failed to read DS3231 oscillator status", Result); }

        if (OscillatorStopped) { return Err(EErrorCode::InvalidData, "DS3231 oscillator has stopped"); }

        std::tm Value{};

        Result = ds3231_get_time(&Device, &Value);

        if (Result != ESP_OK) { return Err(EErrorCode::ReadFailed, "Failed to read DS3231 time", Result); }

        if (Value.tm_year < 100 || Value.tm_year > 199 || Value.tm_mon < 0 || Value.tm_mon > 11 || Value.tm_mday < 1 || Value.tm_mday > 31 ||
            Value.tm_hour < 0 || Value.tm_hour > 23 || Value.tm_min < 0 || Value.tm_min > 59 || Value.tm_sec < 0 || Value.tm_sec > 59)
        {
            return Err(EErrorCode::InvalidData, "Invalid DS3231 date or time");
        }

        const year_month_day Date{year{Value.tm_year + 1900}, month{static_cast<unsigned>(Value.tm_mon + 1)}, day{static_cast<unsigned>(Value.tm_mday)}};

        if (!Date.ok()) { return Err(EErrorCode::InvalidData, "Invalid DS3231 calendar date"); }

        const auto Time = sys_days{Date} + hours{Value.tm_hour} + minutes{Value.tm_min} + seconds{Value.tm_sec};

        return Ok(FDateTime(time_point_cast<ClockDuration>(Time)));
    }

    FResult FEspDs3231Clock::SetTime(const FDateTime& Time)
    {
        using namespace std::chrono;

        std::scoped_lock Lock(Mutex);

        if (!Initialized) { return Err(EErrorCode::NotInitialized, "DS3231 not initialized"); }

        const auto RoundedTime = floor<seconds>(Time.GetTimePoint());
        const auto Days = floor<days>(RoundedTime);

        if (Days < sys_days{year{2000} / January / 1} || Days >= sys_days{year{2100} / January / 1})
        {
            return Err(EErrorCode::OutOfRange, "DS3231 supports years 2000-2099");
        }

        const year_month_day Date{Days};
        const hh_mm_ss TimeOfDay{RoundedTime - Days};

        std::tm Value{};

        Value.tm_year = static_cast<int>(Date.year()) - 1900;
        Value.tm_mon = static_cast<int>(static_cast<unsigned>(Date.month())) - 1;
        Value.tm_mday = static_cast<int>(static_cast<unsigned>(Date.day()));

        Value.tm_hour = static_cast<int>(TimeOfDay.hours().count());
        Value.tm_min = static_cast<int>(TimeOfDay.minutes().count());
        Value.tm_sec = static_cast<int>(TimeOfDay.seconds().count());

        Value.tm_wday = static_cast<int>(weekday{Days}.c_encoding());
        Value.tm_isdst = 0;

        auto Result = ds3231_set_time(&Device, &Value);

        if (Result != ESP_OK) { return Err(EErrorCode::WriteFailed, "Failed to set DS3231 time", Result); }

        Result = ds3231_clear_oscillator_stop_flag(&Device);

        if (Result != ESP_OK) { return Err(EErrorCode::WriteFailed, "Failed to clear DS3231 oscillator stop flag", Result); }

        return Ok();
    }

    TResult<FTemperature> FEspDs3231Clock::GetTemperature() const
    {
        std::lock_guard Lock(Mutex);

        if (!Initialized)
        {
            return Err(EErrorCode::NotInitialized, "DS3231 clock is not initialized");
        }

        float Temperature = 0.0f;

        const auto Result = ds3231_get_temp_float(&Device, &Temperature);

        if (Result != ESP_OK)
        {
            return Err(EErrorCode::ReadFailed, "Failed to read DS3231 temperature", Result);
        }

        return Ok(FTemperature::FromCelsius(Temperature));
    }
}
