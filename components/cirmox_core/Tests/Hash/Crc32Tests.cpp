// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <array>

#include <Cirmox/Hash/Crc32.h>
#include <Cirmox/Testing/Catch2.h>

using namespace Cirmox;

TEST_CASE (



"CRC32"
,
"[Core][Hash]"
)
{
    constexpr std::array<uint8_t, 9> Data{'1', '2', '3', '4', '5', '6', '7', '8', '9'};

    SECTION("When computing a standard test vector")
    { CHECK(Crc32::Compute(Data) == 0xCBF43926u); }

    SECTION("When computing an empty input")
    { CHECK(Crc32::Compute({}) == 0u); }

    SECTION("When computing incrementally")
    {
        auto State = Crc32::InitialValue;

        State = Crc32::Update(State, std::span(Data).first(4));
        State = Crc32::Update(State, std::span(Data).subspan(4));

        CHECK(Crc32::Finalize(State) == Crc32::Compute(Data));
    }

    SECTION("When computing byte by byte")
    {
        auto State = Crc32::InitialValue;

        for (const auto& Byte : Data)
        {
            State = Crc32::Update(State, std::span(&Byte, 1));
        }

        CHECK(Crc32::Finalize(State) == 0xCBF43926u);
    }

    SECTION("When updating with empty data")
    {
        const auto State = Crc32::Update(Crc32::InitialValue, Data);

        CHECK(Crc32::Update(State, {}) == State);
    }

    SECTION("When data is corrupted")
    {
        auto Corrupted = Data;

        Corrupted[4] ^= 0x01u;

        CHECK(Crc32::Compute(Corrupted) != Crc32::Compute(Data));
    }

    SECTION("When computing binary data")
    {
        constexpr std::array<uint8_t, 4> Input{0, 0, 0, 0};

        CHECK(Crc32::Compute(Input) == 0x2144DF1Cu);
    }
}
