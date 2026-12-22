// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Time/TimeTypes.h>

#include <cstdio>

namespace Cirmox
{
    FUnixTimestamp FDateTime::ToUnixTimestamp() const noexcept
    {
        using namespace std::chrono;

        const auto SinceEpoch = Time.time_since_epoch();

        auto Seconds = duration_cast<seconds>(SinceEpoch);
        auto Nanoseconds = duration_cast<nanoseconds>(SinceEpoch - Seconds);

        if (Nanoseconds.count() < 0)
        {
            Seconds -= seconds{1};
            Nanoseconds += seconds{1};
        }

        return FUnixTimestamp{.Seconds = Seconds.count(), .Nanoseconds = static_cast<int32_t>(Nanoseconds.count())};
    }

    TResult<FDateTime> FDateTime::FromUnixTimestamp(FUnixTimestamp Timestamp)
    {
        using namespace std::chrono;

        if (!Timestamp.IsNormalized()) { return Err(EErrorCode::InvalidArgument, "Invalid Unix timestamp"); }

        const auto Min = FDateTime{ClockTimePoint::min()}.ToUnixTimestamp();
        const auto Max = FDateTime{ClockTimePoint::max()}.ToUnixTimestamp();

        if (Timestamp < Min || Timestamp > Max) { return Err(EErrorCode::OutOfRange, "Unix timestamp out of range"); }

        const auto Fraction = duration_cast<ClockDuration>(nanoseconds{Timestamp.Nanoseconds});

        ClockDuration Duration{};

        if (Timestamp.Seconds < 0 && Timestamp.Nanoseconds != 0)
        {
            Duration = duration_cast<ClockDuration>(seconds{Timestamp.Seconds + 1}) + (Fraction - duration_cast<ClockDuration>(seconds{1}));
        }
        else
        {
            Duration = duration_cast<ClockDuration>(seconds{Timestamp.Seconds}) + Fraction;
        }

        return Ok(FDateTime{ClockTimePoint{Duration}});
    }


    TResult<std::tm> FDateTime::ToUtcTm() const
    {
        using namespace std::chrono;

        const auto Timestamp = ToUnixTimestamp();
        const sys_seconds Seconds{seconds{Timestamp.Seconds}};
        const auto Days = floor<days>(Seconds);

        if (Days < sys_days{year::min() / January / 1} || Days > sys_days{year::max() / December / 31})
        {
            return Err(EErrorCode::OutOfRange, "Calendar year out of range");
        }

        const year_month_day Date{Days};
        const hh_mm_ss TimeOfDay{Seconds - Days};

        std::tm Value{};

        Value.tm_year = static_cast<int>(Date.year()) - 1900;
        Value.tm_mon = static_cast<int>(static_cast<unsigned>(Date.month())) - 1;
        Value.tm_mday = static_cast<int>(static_cast<unsigned>(Date.day()));

        Value.tm_hour = static_cast<int>(TimeOfDay.hours().count());
        Value.tm_min = static_cast<int>(TimeOfDay.minutes().count());
        Value.tm_sec = static_cast<int>(TimeOfDay.seconds().count());

        Value.tm_wday = static_cast<int>(weekday{Days}.c_encoding());
        Value.tm_yday = static_cast<int>((Days - sys_days{Date.year() / January / 1}).count());
        Value.tm_isdst = 0;

        return Ok(Value);
    }

    TResult<FDateTime> FDateTime::FromUtcTm(const std::tm& Value)
    {
        using namespace std::chrono;

        if (Value.tm_year < static_cast<int>(year::min()) - 1900 || Value.tm_year > static_cast<int>(year::max()) - 1900 || Value.tm_mon < 0 ||
            Value.tm_mon > 11 || Value.tm_mday < 1 || Value.tm_mday > 31 || Value.tm_hour < 0 || Value.tm_hour > 23 || Value.tm_min < 0 || Value.tm_min > 59 ||
            Value.tm_sec < 0 || Value.tm_sec > 59)
        {
            return Err(EErrorCode::InvalidArgument, "Invalid calendar time");
        }

        const year_month_day Date{year{Value.tm_year + 1900}, month{static_cast<unsigned>(Value.tm_mon + 1)}, day{static_cast<unsigned>(Value.tm_mday)}};

        if (!Date.ok()) { return Err(EErrorCode::InvalidArgument, "Invalid calendar date"); }

        const auto Seconds = sys_days{Date} + hours{Value.tm_hour} + minutes{Value.tm_min} + seconds{Value.tm_sec};

        return FromUnixTimestamp({.Seconds = Seconds.time_since_epoch().count(), .Nanoseconds = 0});
    }


    TResult<std::string_view> FDateTime::FormatUtc(std::span<char> Buffer, const char* Format) const
    {
        if (Buffer.empty()) { return Err(EErrorCode::BufferTooSmall, "Empty time format buffer"); }

        if (!Format || *Format == '\0') { return Err(EErrorCode::InvalidArgument, "Invalid time format"); }

        const auto Result = ToUtcTm();

        if (Result.IsError()) { return Err(Result.GetError()); }

        const auto Size = std::strftime(Buffer.data(), Buffer.size(), Format, &(*Result));

        if (Size == 0)
        {
            Buffer.front() = '\0';

            return Err(EErrorCode::SerializationFailed, "Failed to format UTC time");
        }

        return Ok(std::string_view{Buffer.data(), Size});
    }

    TResult<std::string> FDateTime::FormatUtc(const char* Format) const
    {
        char Buffer[64]{};

        const auto Result = FormatUtc(Buffer, Format);

        if (Result.IsError()) { return std::unexpected(Result.GetError()); }

        return Ok(std::string(*Result));
    }

    TResult<std::string_view> FDateTime::FormatIso8601(std::span<char> Buffer) const
    {
        if (Buffer.empty()) { return Err(EErrorCode::BufferTooSmall, "Empty time format buffer"); }

        const auto Result = ToUtcTm();

        if (Result.IsError()) { return Err(Result.GetError()); }

        const auto& Value = (*Result);
        const auto Timestamp = ToUnixTimestamp();
        const int Year = Value.tm_year + 1900;

        if (Year < 1 || Year > 9999) { return Err(EErrorCode::OutOfRange, "ISO 8601 year out of range"); }

        int Size = 0;

        if (Timestamp.Nanoseconds == 0)
        {
            Size = std::snprintf(Buffer.data(),
                                 Buffer.size(),
                                 "%04d-%02d-%02dT%02d:%02d:%02dZ",
                                 Year,
                                 Value.tm_mon + 1,
                                 Value.tm_mday,
                                 Value.tm_hour,
                                 Value.tm_min,
                                 Value.tm_sec);
        }
        else
        {
            Size = std::snprintf(Buffer.data(),
                                 Buffer.size(),
                                 "%04d-%02d-%02dT%02d:%02d:%02d.%09dZ",
                                 Year,
                                 Value.tm_mon + 1,
                                 Value.tm_mday,
                                 Value.tm_hour,
                                 Value.tm_min,
                                 Value.tm_sec,
                                 static_cast<int>(Timestamp.Nanoseconds));
        }

        if (Size < 0)
        {
            Buffer.front() = '\0';

            return Err(EErrorCode::SerializationFailed, "Failed to format ISO 8601 time");
        }

        if (static_cast<size_t>(Size) >= Buffer.size())
        {
            Buffer.front() = '\0';

            return Err(EErrorCode::BufferTooSmall, "ISO 8601 buffer too small");
        }

        return Ok(std::string_view{Buffer.data(), static_cast<size_t>(Size)});
    }
    TResult<FDateTime> FDateTime::FromCalendar(int32_t Year, uint8_t Month, uint8_t Day, uint8_t Hour, uint8_t Minute, uint8_t Second)
    {

        using namespace std::chrono;

        if (Year < -32767 || Year > 32767 || Hour > 23 || Minute > 59 || Second > 59) { return std::unexpected(FError{EErrorCode::InvalidArgument}); }

        const year_month_day Date{year{Year}, month{Month}, day{Day}};

        if (!Date.ok()) { return std::unexpected(FError{EErrorCode::InvalidArgument}); }

        const auto Time = sys_days{Date} + hours{Hour} + minutes{Minute} + seconds{Second};

        return Ok(FromUnixSeconds(duration_cast<seconds>(Time.time_since_epoch()).count()));
    }
}
