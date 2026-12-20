// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <algorithm>
#include <array>

#include "catch2/catch_test_macros.hpp"

#include <Cirmox/Framing/CobsFraming.h>
#include <Cirmox/Testing/Catch2.h>

using namespace Cirmox;
using namespace Cirmox::Messaging::Transport;

TEST_CASE("CobsCRC32Framing", "[Messaging][Framing]")
{
    constexpr size_t MaxPayloadSize = 256;

    std::array<uint8_t, CobsCrc32Framing::GetMaxFrameSize(MaxPayloadSize)> Frame{};
    std::array<uint8_t, CobsCrc32Framing::GetRequiredScratchSize(MaxPayloadSize)> Scratch{};
    std::array<uint8_t, CobsCrc32Framing::GetRequiredScratchSize(MaxPayloadSize)> Decoded{};

    const std::array<uint8_t, 5> Payload{0x11, 0x00, 0x22, 0x33, 0x00};

    SECTION("Encodes and decodes a payload")
    {
        const auto EncodeResult = CobsCrc32Framing::Encode(Payload, Frame, Scratch);

        REQUIRE(EncodeResult);

        const auto Encoded = std::span(Frame).first(EncodeResult.GetValue());
        const auto Body = Encoded.first(Encoded.size() - 1);

        CHECK(Encoded.back() == CobsCrc32Framing::Delimiter);
        CHECK(std::ranges::find(Body, CobsCrc32Framing::Delimiter) == Body.end());

        const auto DecodeResult = CobsCrc32Framing::Decode(Encoded, Decoded);

        REQUIRE(DecodeResult);
        REQUIRE(DecodeResult.GetValue() == Payload.size());

        CHECK(std::ranges::equal(std::span(Decoded).first(DecodeResult.GetValue()), Payload));
    }

    SECTION("Supports empty payloads")
    {
        const auto EncodeResult = CobsCrc32Framing::Encode({}, Frame, Scratch);

        REQUIRE(EncodeResult);

        const auto DecodeResult = CobsCrc32Framing::Decode(std::span(Frame).first(EncodeResult.GetValue()), Decoded);

        REQUIRE(DecodeResult);
        CHECK(DecodeResult.GetValue() == 0);
    }

    SECTION("Supports maximum payload size")
    {
        std::array<uint8_t, MaxPayloadSize> Input;
        Input.fill(0xAB);

        const auto EncodeResult = CobsCrc32Framing::Encode(Input, Frame, Scratch);

        REQUIRE(EncodeResult);

        const auto DecodeResult = CobsCrc32Framing::Decode(std::span(Frame).first(EncodeResult.GetValue()), Decoded);

        REQUIRE(DecodeResult);
        REQUIRE(DecodeResult.GetValue() == Input.size());

        CHECK(std::ranges::equal(std::span(Decoded).first(DecodeResult.GetValue()), Input));
    }

    SECTION("Rejects insufficient encoding buffers")
    {
        CIRMOX_CHECK_ERROR(CobsCrc32Framing::Encode(Payload, {}, Scratch), EErrorCode::CapacityExceeded);
        CIRMOX_CHECK_ERROR(CobsCrc32Framing::Encode(Payload, Frame, {}), EErrorCode::CapacityExceeded);
    }

    SECTION("Rejects invalid frames")
    {
        SECTION("Empty frame")
        { CIRMOX_CHECK_ERROR(CobsCrc32Framing::Decode({}, Decoded), EErrorCode::InvalidArgument); }

        SECTION("Missing delimiter")
        {
            const std::array<uint8_t, 2> Input{0x02, 0x11};

            CIRMOX_CHECK_ERROR(CobsCrc32Framing::Decode(Input, Decoded), EErrorCode::InvalidArgument);
        }

        SECTION("Missing checksum")
        {
            const std::array<uint8_t, 2> Input{0x01, 0x00};

            CIRMOX_CHECK_ERROR(CobsCrc32Framing::Decode(Input, Decoded), EErrorCode::InvalidArgument);
        }

        SECTION("Invalid checksum")
        {
            const std::array<uint8_t, 6> Input{0x01, 0x01, 0x01, 0x02, 0x01, 0x00};

            CIRMOX_CHECK_ERROR(CobsCrc32Framing::Decode(Input, Decoded), EErrorCode::ChecksumMismatch);
        }
    }

    SECTION("Rejects insufficient decoding buffer")
    {
        const auto EncodeResult = CobsCrc32Framing::Encode(Payload, Frame, Scratch);

        REQUIRE(EncodeResult);

        const auto Encoded = std::span(Frame).first(EncodeResult.GetValue());

        CIRMOX_CHECK_ERROR(CobsCrc32Framing::Decode(Encoded, {}), EErrorCode::CapacityExceeded);
    }
}
