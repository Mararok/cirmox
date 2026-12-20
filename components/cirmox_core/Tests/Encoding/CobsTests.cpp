// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <algorithm>
#include <array>

#include <Cirmox/Encoding/Cobs.h>
#include <Cirmox/Testing/Catch2.h>

#include "catch2/catch_test_macros.hpp"

using namespace Cirmox;

TEST_CASE("COBS", "[Core][Encoding]")
{
    std::array<uint8_t, 512> Encoded{};
    std::array<uint8_t, 512> Decoded{};

    SECTION("When encoding data containing zero bytes")
    {
        const std::array<uint8_t, 5> Input{0x11, 0x22, 0x00, 0x33, 0x00};
        const std::array<uint8_t, 6> Expected{0x03, 0x11, 0x22, 0x02, 0x33, 0x01};

        const auto Result = Cobs::Encode(Input, Encoded);

        REQUIRE(Result);
        REQUIRE(Result.GetValue() == Expected.size());

        CHECK(std::ranges::equal(std::span(Encoded).first(Result.GetValue()), Expected));
    }

    SECTION("When encoding and decoding an empty input")
    {
        const auto Result = Cobs::Encode({}, Encoded);

        REQUIRE(Result);
        CHECK(Result.GetValue() == 1);
        CHECK(Encoded[0] == 1);

        const auto DecodedResult = Cobs::Decode(std::span(Encoded).first(1), {});

        REQUIRE(DecodedResult);
        CHECK(DecodedResult.GetValue() == 0);
    }

    SECTION("When encoding and decoding arbitrary data")
    {
        std::array<uint8_t, 256> Input{};

        for (size_t Index = 0; Index < Input.size(); ++Index)
        {
            Input[Index] = static_cast<uint8_t>(Index);
        }

        const auto EncodeResult = Cobs::Encode(Input, Encoded);

        REQUIRE(EncodeResult);

        const auto EncodedData = std::span(Encoded).first(EncodeResult.GetValue());

        CHECK(std::ranges::find(EncodedData, 0) == EncodedData.end());

        const auto DecodeResult = Cobs::Decode(EncodedData, Decoded);

        REQUIRE(DecodeResult);
        REQUIRE(DecodeResult.GetValue() == Input.size());

        CHECK(std::ranges::equal(std::span(Decoded).first(DecodeResult.GetValue()), Input));
    }

    SECTION("When encoding a full COBS block")
    {
        std::array<uint8_t, 254> Input;
        Input.fill(0xAB);

        const auto EncodeResult = Cobs::Encode(Input, Encoded);

        REQUIRE(EncodeResult);
        CHECK(EncodeResult.GetValue() == Cobs::GetMaxEncodedSize(Input.size()));
        CHECK(Encoded[0] == 0xFF);

        const auto DecodeResult = Cobs::Decode(std::span(Encoded).first(EncodeResult.GetValue()), Decoded);

        REQUIRE(DecodeResult);
        REQUIRE(DecodeResult.GetValue() == Input.size());

        CHECK(std::ranges::equal(std::span(Decoded).first(DecodeResult.GetValue()), Input));
    }

    SECTION("When encoding into an insufficient buffer")
    {
        const std::array<uint8_t, 3> Input{1, 2, 3};

        CIRMOX_CHECK_ERROR(Cobs::Encode(Input, {}), EErrorCode::CapacityExceeded);
        CIRMOX_CHECK_ERROR(Cobs::Encode(Input, std::span(Encoded).first(3)), EErrorCode::CapacityExceeded);
    }

    SECTION("When decoding into an insufficient buffer")
    {
        const std::array<uint8_t, 4> Input{4, 1, 2, 3};

        CIRMOX_CHECK_ERROR(Cobs::Decode(Input, {}), EErrorCode::CapacityExceeded);
        CIRMOX_CHECK_ERROR(Cobs::Decode(Input, std::span(Decoded).first(2)), EErrorCode::CapacityExceeded);
    }

    SECTION("When decoding invalid data")
    {
        SECTION("Empty input")
        { CIRMOX_CHECK_ERROR(Cobs::Decode({}, Decoded), EErrorCode::InvalidArgument); }

        SECTION("Truncated block")
        {
            const std::array<uint8_t, 2> Input{0x05, 0x11};

            CIRMOX_CHECK_ERROR(Cobs::Decode(Input, Decoded), EErrorCode::InvalidArgument);
        }

        SECTION("Zero block code")
        {
            const std::array<uint8_t, 1> Input{0x00};

            CIRMOX_CHECK_ERROR(Cobs::Decode(Input, Decoded), EErrorCode::InvalidArgument);
        }

        SECTION("Zero byte inside a block")
        {
            const std::array<uint8_t, 2> Input{0x02, 0x00};

            CIRMOX_CHECK_ERROR(Cobs::Decode(Input, Decoded), EErrorCode::InvalidArgument);
        }
    }
}
