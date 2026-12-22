// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <chrono>
#include <compare>
#include <cstdint>
#include <ctime>
#include <span>
#include <string_view>

#include <Cirmox/Util/Result.h>

namespace Cirmox
{
    using ClockId = uint32_t;
    using ClockTimePoint = std::chrono::system_clock::time_point;
    using ClockDuration = ClockTimePoint::duration;

    namespace ClockIds
    {
        inline constexpr ClockId Invalid = 0;
        inline constexpr ClockId System = 1;
    }

    struct FUnixTimestamp
    {
        int64_t Seconds = 0;
        int32_t Nanoseconds = 0;

        [[nodiscard]] constexpr bool IsNormalized() const noexcept { return Nanoseconds >= 0 && Nanoseconds < 1'000'000'000; }

        constexpr auto operator<=>(const FUnixTimestamp&) const noexcept = default;
    };

    class FDateTime
    {
    public:
        constexpr FDateTime() noexcept = default;

        constexpr explicit FDateTime(ClockTimePoint InTime) noexcept : Time(InTime) {}

        [[nodiscard]] constexpr ClockTimePoint GetTimePoint() const noexcept { return Time; }

        [[nodiscard]] constexpr ClockDuration GetTimeSinceEpoch() const noexcept { return Time.time_since_epoch(); }

        [[nodiscard]] FUnixTimestamp ToUnixTimestamp() const noexcept;

        [[nodiscard]] TResult<std::tm> ToUtcTm() const;

        [[nodiscard]] static TResult<FDateTime> FromUnixTimestamp(FUnixTimestamp Timestamp);

        [[nodiscard]] static FDateTime FromUnixSeconds(int64_t Seconds) noexcept
        {
            using namespace std::chrono;

            return FDateTime(system_clock::time_point{duration_cast<system_clock::duration>(seconds{Seconds})});
        }

        FDateTime FromUnixMilliseconds(int64_t Milliseconds) noexcept
        {
            using namespace std::chrono;

            return FDateTime(system_clock::time_point{duration_cast<system_clock::duration>(milliseconds{Milliseconds})});
        }

        [[nodiscard]] static TResult<FDateTime> FromUtcTm(const std::tm& Value);

        [[nodiscard]] TResult<std::string_view> FormatUtc(std::span<char> Buffer, const char* Format = "%Y-%m-%d %H:%M:%S") const;
        [[nodiscard]] TResult<std::string> FormatUtc(const char* Format = "%Y-%m-%d %H:%M:%S") const;

        [[nodiscard]] TResult<std::string_view> FormatIso8601(std::span<char> Buffer) const;

        [[nodiscard]] static TResult<FDateTime> FromCalendar(int32_t Year, uint8_t Month, uint8_t Day, uint8_t Hour = 0, uint8_t Minute = 0,
                                                             uint8_t Second = 0);

        constexpr auto operator<=>(const FDateTime&) const noexcept = default;

        [[nodiscard]] constexpr FDateTime operator+(ClockDuration Duration) const noexcept { return FDateTime{Time + Duration}; }

        [[nodiscard]] constexpr FDateTime operator-(ClockDuration Duration) const noexcept { return FDateTime{Time - Duration}; }

        [[nodiscard]] constexpr ClockDuration operator-(const FDateTime& Other) const noexcept { return Time - Other.Time; }

        constexpr FDateTime& operator+=(ClockDuration Duration) noexcept
        {
            Time += Duration;
            return *this;
        }

        constexpr FDateTime& operator-=(ClockDuration Duration) noexcept
        {
            Time -= Duration;
            return *this;
        }

    private:
        ClockTimePoint Time{};
    };
}
