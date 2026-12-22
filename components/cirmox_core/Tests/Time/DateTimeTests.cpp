// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include <limits>

#include <Cirmox/Time/TimeTypes.h>

using namespace Cirmox;
using namespace std::chrono;
using namespace std::chrono_literals;


TEST_CASE("FDateTime default value", "[Time][DateTime]")
{
    const FDateTime Value;

    CHECK(Value.GetTimePoint() == ClockTimePoint{});
    CHECK(Value.GetTimeSinceEpoch() == ClockDuration::zero());

    const auto Timestamp = Value.ToUnixTimestamp();

    CHECK(Timestamp.Seconds == 0);
    CHECK(Timestamp.Nanoseconds == 0);
}


TEST_CASE("FUnixTimestamp normalization", "[Time][UnixTimestamp]")
{
    CHECK((FUnixTimestamp{0, 0}.IsNormalized()));
    CHECK((FUnixTimestamp{0, 999'999'999}.IsNormalized()));
    CHECK((FUnixTimestamp{-1, 500'000'000}.IsNormalized()));

    CHECK_FALSE((FUnixTimestamp{0, -1}.IsNormalized()));
    CHECK_FALSE((FUnixTimestamp{0, 1'000'000'000}.IsNormalized()));
}


TEST_CASE("FUnixTimestamp comparison", "[Time][UnixTimestamp]")
{
    const FUnixTimestamp First{100, 100};
    const FUnixTimestamp Second{100, 200};
    const FUnixTimestamp Third{101, 0};

    CHECK(First < Second);
    CHECK(Second < Third);
    CHECK(First != Second);
    CHECK(First == First);

    CHECK((FUnixTimestamp{-1, 999'999'999} < FUnixTimestamp{0, 0}));
}


TEST_CASE("FDateTime Unix timestamp conversion", "[Time][DateTime]")
{
    SECTION("Unix epoch")
    {
        const auto Result = FDateTime::FromUnixTimestamp({0, 0});

        REQUIRE(Result.IsSuccess());

        CHECK((*Result) == FDateTime{});
    }

    SECTION("Positive timestamp")
    {
        const FUnixTimestamp Timestamp{1'700'000'000, 250'000'000};

        const auto Result = FDateTime::FromUnixTimestamp(Timestamp);

        REQUIRE(Result.IsSuccess());

        CHECK(Result->ToUnixTimestamp() == Timestamp);
    }

    SECTION("Negative timestamp")
    {
        const FUnixTimestamp Timestamp{-1, 750'000'000};

        const auto Result = FDateTime::FromUnixTimestamp(Timestamp);

        REQUIRE(Result.IsSuccess());

        CHECK(Result->GetTimeSinceEpoch() == -250ms);
        CHECK(Result->ToUnixTimestamp() == Timestamp);
    }

    SECTION("Negative time normalization")
    {
        const FDateTime Value{ClockTimePoint{duration_cast<ClockDuration>(-250ms)}};

        const auto Timestamp = Value.ToUnixTimestamp();

        CHECK(Timestamp.Seconds == -1);
        CHECK(Timestamp.Nanoseconds == 750'000'000);
        CHECK(Timestamp.IsNormalized());
    }

    SECTION("Native clock precision")
    {
        const FUnixTimestamp Timestamp{100, 123'456'789};

        const auto Result = FDateTime::FromUnixTimestamp(Timestamp);

        REQUIRE(Result.IsSuccess());

        const auto Converted = Result->ToUnixTimestamp();

        const auto ExpectedNanoseconds = duration_cast<nanoseconds>(duration_cast<ClockDuration>(nanoseconds{Timestamp.Nanoseconds})).count();

        CHECK(Converted.Seconds == Timestamp.Seconds);
        CHECK(Converted.Nanoseconds == ExpectedNanoseconds);
    }

    SECTION("Invalid timestamp")
    {
        const auto Negative = FDateTime::FromUnixTimestamp({0, -1});
        const auto Overflow = FDateTime::FromUnixTimestamp({0, 1'000'000'000});

        REQUIRE(Negative.IsError());
        REQUIRE(Overflow.IsError());

        CHECK(Negative.GetError().Code == EErrorCode::InvalidArgument);
        CHECK(Overflow.GetError().Code == EErrorCode::InvalidArgument);
    }
}


TEST_CASE("FDateTime Unix timestamp range", "[Time][DateTime]")
{
    const FDateTime Min{ClockTimePoint::min()};
    const FDateTime Max{ClockTimePoint::max()};

    const auto MinTimestamp = Min.ToUnixTimestamp();
    const auto MaxTimestamp = Max.ToUnixTimestamp();

    SECTION("Minimum clock value")
    {
        const auto Result = FDateTime::FromUnixTimestamp(MinTimestamp);

        REQUIRE(Result.IsSuccess());

        CHECK((*Result) == Min);
    }

    SECTION("Maximum clock value")
    {
        const auto Result = FDateTime::FromUnixTimestamp(MaxTimestamp);

        REQUIRE(Result.IsSuccess());

        CHECK((*Result) == Max);
    }

    SECTION("Timestamp below minimum")
    {
        if (MinTimestamp.Seconds > std::numeric_limits<int64_t>::min())
        {
            const auto Result = FDateTime::FromUnixTimestamp({MinTimestamp.Seconds - 1, 0});

            REQUIRE(Result.IsError());

            CHECK(Result.GetError().Code == EErrorCode::OutOfRange);
        }
    }

    SECTION("Timestamp above maximum")
    {
        if (MaxTimestamp.Seconds < std::numeric_limits<int64_t>::max())
        {
            const auto Result = FDateTime::FromUnixTimestamp({MaxTimestamp.Seconds + 1, 0});

            REQUIRE(Result.IsError());

            CHECK(Result.GetError().Code == EErrorCode::OutOfRange);
        }
    }
}


TEST_CASE("FDateTime UTC calendar conversion", "[Time][DateTime]")
{
    SECTION("Unix epoch")
    {
        const auto Result = FDateTime{}.ToUtcTm();

        REQUIRE(Result.IsSuccess());

        const auto& Value = (*Result);

        CHECK(Value.tm_year == 70);
        CHECK(Value.tm_mon == 0);
        CHECK(Value.tm_mday == 1);

        CHECK(Value.tm_hour == 0);
        CHECK(Value.tm_min == 0);
        CHECK(Value.tm_sec == 0);

        CHECK(Value.tm_wday == 4);
        CHECK(Value.tm_yday == 0);
        CHECK(Value.tm_isdst == 0);
    }

    SECTION("Date before Unix epoch")
    {
        const auto DateTime = FDateTime::FromUnixTimestamp({-1, 0});

        REQUIRE(DateTime.IsSuccess());

        const auto Result = DateTime->ToUtcTm();

        REQUIRE(Result.IsSuccess());

        const auto& Value = (*Result);

        CHECK(Value.tm_year == 69);
        CHECK(Value.tm_mon == 11);
        CHECK(Value.tm_mday == 31);

        CHECK(Value.tm_hour == 23);
        CHECK(Value.tm_min == 59);
        CHECK(Value.tm_sec == 59);

        CHECK(Value.tm_wday == 3);
        CHECK(Value.tm_yday == 364);
    }

    SECTION("Leap year")
    {
        std::tm Value{};

        Value.tm_year = 2024 - 1900;
        Value.tm_mon = 1;
        Value.tm_mday = 29;
        Value.tm_hour = 12;
        Value.tm_min = 34;
        Value.tm_sec = 56;

        const auto DateTime = FDateTime::FromUtcTm(Value);

        REQUIRE(DateTime.IsSuccess());

        const auto Result = DateTime->ToUtcTm();

        REQUIRE(Result.IsSuccess());

        const auto& Converted = (*Result);

        CHECK(Converted.tm_year == Value.tm_year);
        CHECK(Converted.tm_mon == Value.tm_mon);
        CHECK(Converted.tm_mday == Value.tm_mday);

        CHECK(Converted.tm_hour == Value.tm_hour);
        CHECK(Converted.tm_min == Value.tm_min);
        CHECK(Converted.tm_sec == Value.tm_sec);

        CHECK(Converted.tm_wday == 4);
        CHECK(Converted.tm_yday == 59);
    }
}


TEST_CASE("FDateTime invalid UTC calendar time", "[Time][DateTime]")
{
    std::tm Value{};

    Value.tm_year = 2024 - 1900;
    Value.tm_mon = 0;
    Value.tm_mday = 1;

    SECTION("Invalid month")
    { Value.tm_mon = 12; }

    SECTION("Invalid day")
    { Value.tm_mday = 0; }

    SECTION("Invalid calendar date")
    {
        Value.tm_mon = 3;
        Value.tm_mday = 31;
    }

    SECTION("February in non-leap year")
    {
        Value.tm_year = 2023 - 1900;
        Value.tm_mon = 1;
        Value.tm_mday = 29;
    }

    SECTION("Invalid hour")
    { Value.tm_hour = 24; }

    SECTION("Invalid minute")
    { Value.tm_min = 60; }

    SECTION("Invalid second")
    { Value.tm_sec = 61; }

    SECTION("Unsupported leap second")
    { Value.tm_sec = 60; }

    SECTION("Invalid year")
    { Value.tm_year = std::numeric_limits<int>::max(); }

    const auto Result = FDateTime::FromUtcTm(Value);

    REQUIRE(Result.IsError());

    CHECK(Result.GetError().Code == EErrorCode::InvalidArgument);
}


TEST_CASE("FDateTime UTC formatting", "[Time][DateTime]")
{
    const FDateTime Value;
    char Buffer[64]{};

    SECTION("Default format")
    {
        const auto Result = Value.FormatUtc(Buffer);

        REQUIRE(Result.IsSuccess());

        CHECK((*Result) == "1970-01-01 00:00:00");
        CHECK(Result->data() == Buffer);
        CHECK(Buffer[Result->size()] == '\0');
    }

    SECTION("Custom format")
    {
        const auto Result = Value.FormatUtc(Buffer, "%H:%M:%S");

        REQUIRE(Result.IsSuccess());

        CHECK((*Result) == "00:00:00");
    }

    SECTION("Date only")
    {
        const auto Result = Value.FormatUtc(Buffer, "%Y-%m-%d");

        REQUIRE(Result.IsSuccess());

        CHECK((*Result) == "1970-01-01");
    }

    SECTION("Empty buffer")
    {
        const auto Result = Value.FormatUtc(std::span<char>{});

        REQUIRE(Result.IsError());

        CHECK(Result.GetError().Code == EErrorCode::BufferTooSmall);
    }

    SECTION("Insufficient buffer")
    {
        char SmallBuffer[4]{};

        const auto Result = Value.FormatUtc(SmallBuffer);

        REQUIRE(Result.IsError());

        CHECK(SmallBuffer[0] == '\0');
    }

    SECTION("Null format")
    {
        const auto Result = Value.FormatUtc(Buffer, nullptr);

        REQUIRE(Result.IsError());

        CHECK(Result.GetError().Code == EErrorCode::InvalidArgument);
    }

    SECTION("Empty format")
    {
        const auto Result = Value.FormatUtc(Buffer, "");

        REQUIRE(Result.IsError());

        CHECK(Result.GetError().Code == EErrorCode::InvalidArgument);
    }
}


TEST_CASE("FDateTime ISO 8601 formatting", "[Time][DateTime]")
{
    char Buffer[32]{};

    SECTION("Unix epoch")
    {
        const auto Result = FDateTime{}.FormatIso8601(Buffer);

        REQUIRE(Result.IsSuccess());

        CHECK((*Result) == "1970-01-01T00:00:00Z");
        CHECK(Result->size() == 20);
    }

    SECTION("Fractional seconds")
    {
        const auto DateTime = FDateTime::FromUnixTimestamp({0, 250'000'000});

        REQUIRE(DateTime.IsSuccess());

        const auto Result = DateTime->FormatIso8601(Buffer);

        REQUIRE(Result.IsSuccess());

        CHECK((*Result) == "1970-01-01T00:00:00.250000000Z");
        CHECK(Result->size() == 30);
    }

    SECTION("Negative timestamp")
    {
        const auto DateTime = FDateTime::FromUnixTimestamp({-1, 750'000'000});

        REQUIRE(DateTime.IsSuccess());

        const auto Result = DateTime->FormatIso8601(Buffer);

        REQUIRE(Result.IsSuccess());

        CHECK((*Result) == "1969-12-31T23:59:59.750000000Z");
    }

    SECTION("Exact buffer capacity")
    {
        char ExactBuffer[21]{};

        const auto Result = FDateTime{}.FormatIso8601(ExactBuffer);

        REQUIRE(Result.IsSuccess());

        CHECK(Result->size() == 20);
        CHECK(ExactBuffer[20] == '\0');
    }

    SECTION("Insufficient buffer")
    {
        char SmallBuffer[20]{};

        const auto Result = FDateTime{}.FormatIso8601(SmallBuffer);

        REQUIRE(Result.IsError());

        CHECK(Result.GetError().Code == EErrorCode::BufferTooSmall);
        CHECK(SmallBuffer[0] == '\0');
    }

    SECTION("Empty buffer")
    {
        const auto Result = FDateTime{}.FormatIso8601(std::span<char>{});

        REQUIRE(Result.IsError());

        CHECK(Result.GetError().Code == EErrorCode::BufferTooSmall);
    }
}


TEST_CASE("FDateTime comparison", "[Time][DateTime]")
{
    const FDateTime First;
    const auto Second = First + 1s;
    const auto Third = First + 2s;

    CHECK(First == FDateTime{});
    CHECK(First != Second);

    CHECK(First < Second);
    CHECK(Second < Third);
    CHECK(Third > First);

    CHECK(First <= Second);
    CHECK(Third >= Second);
}


TEST_CASE("FDateTime arithmetic", "[Time][DateTime]")
{
    const FDateTime Epoch;

    SECTION("Duration addition")
    {
        const auto Value = Epoch + 5s;

        CHECK(Value.GetTimeSinceEpoch() == 5s);
    }

    SECTION("Duration subtraction")
    {
        const auto Value = Epoch - 5s;

        CHECK(Value.GetTimeSinceEpoch() == -5s);
    }

    SECTION("Difference between dates")
    {
        const auto First = Epoch + 10s;
        const auto Second = Epoch + 25s;

        CHECK(Second - First == 15s);
        CHECK(First - Second == -15s);
    }

    SECTION("Compound addition")
    {
        FDateTime Value;

        Value += 10s;

        CHECK(Value.GetTimeSinceEpoch() == 10s);
    }

    SECTION("Compound subtraction")
    {
        FDateTime Value;

        Value -= 10s;

        CHECK(Value.GetTimeSinceEpoch() == -10s);
    }

    SECTION("Crossing Unix epoch")
    {
        const auto Value = Epoch - 500ms + 1s;

        CHECK(Value.GetTimeSinceEpoch() == 500ms);
    }
}


TEST_CASE("FDateTime constexpr operations", "[Time][DateTime]")
{
    constexpr FDateTime Epoch;
    constexpr auto Later = Epoch + 10s;
    constexpr auto Earlier = Epoch - 10s;

    STATIC_REQUIRE(Epoch.GetTimeSinceEpoch() == ClockDuration::zero());
    STATIC_REQUIRE(Later.GetTimeSinceEpoch() == 10s);
    STATIC_REQUIRE(Earlier.GetTimeSinceEpoch() == -10s);

    STATIC_REQUIRE(Later > Earlier);
    STATIC_REQUIRE(Later - Earlier == 20s);
}
