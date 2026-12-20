// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include <array>

#include <Cirmox/Messaging/MessageEnvelope.h>
#include <Cirmox/Messaging/ProtobufMessageEnvelopeCodec.h>
#include <Cirmox/Serialization/ProtobufSerializer.h>

#include "Cirmox/Memory/FaultInjectionAllocator.h"
#include "Cirmox/Memory/HeapAllocator.h"
#include "Cirmox/Memory/TrackingAllocator.h"
#include "Fixtures/TestData.pb.h"

using namespace Cirmox;

CIRMOX_DECLARE_EVENT(CirmoxTest_TestData, 0x1001);

TEST_CASE("ProtobufMessageEnvelopeCodec", "[Protobuf][Messaging]")
{
    FHeapAllocator HeapAllocator;
    FFaultInjectionAllocator FaultAllocator(HeapAllocator);
    FTrackingAllocator Allocator(FaultAllocator);

    FProtobufSerializer Serializer(Allocator);
    FMessageEnvelopeFactory Factory(Allocator);
    FProtobufMessageEnvelopeCodec Codec(Serializer, Factory);

    REQUIRE(Serializer.Register(MessageTypeIdOf<CirmoxTest_TestData>, CirmoxTest_TestData_fields, sizeof(CirmoxTest_TestData), alignof(CirmoxTest_TestData)));

    std::array<uint8_t, 256> Buffer{};

    const CirmoxTest_TestData Data{.id = 42, .value = 123, .enabled = true};

    const FMessageEnvelopeHeader Header{.Id = 100, .TypeId = MessageTypeIdOf<CirmoxTest_TestData>, .Source = 200, .Kind = EMessageKind::Event};

    SECTION("Given a valid envelope")
    {
        auto Envelope = Factory.Create(Header, Data);

        REQUIRE(Envelope);

        SECTION("When the envelope is encoded")
        {
            const auto Encoded = Codec.Encode(Envelope.GetValue(), Buffer);

            REQUIRE(Encoded);
            REQUIRE(Encoded.GetValue() > 0);
            REQUIRE(Encoded.GetValue() <= Buffer.size());

            SECTION("Then it can be decoded")
            {
                auto Decoded = Codec.Decode(std::span(Buffer).first(Encoded.GetValue()));

                REQUIRE(Decoded);

                const auto& DecodedEnvelope = Decoded.GetValue();
                const auto& DecodedHeader = DecodedEnvelope.GetHeader();

                CHECK(DecodedHeader.Id == Header.Id);
                CHECK(DecodedHeader.CorrelationId == Header.CorrelationId);
                CHECK(DecodedHeader.TypeId == Header.TypeId);
                CHECK(DecodedHeader.Source == Header.Source);
                CHECK(DecodedHeader.Destination == Header.Destination);
                CHECK(DecodedHeader.Kind == Header.Kind);

                const auto* Payload = DecodedEnvelope.GetPayload<CirmoxTest_TestData>();

                REQUIRE(Payload);

                CHECK(Payload->id == Data.id);
                CHECK(Payload->value == Data.value);
                CHECK(Payload->enabled == Data.enabled);
            }

            SECTION("When payload allocation fails")
            {
                FaultAllocator.SetFailAllocations(true);

                const auto Result = Codec.Decode(std::span(Buffer).first(Encoded.GetValue()));

                REQUIRE(Result.IsError());
                CHECK(Result.GetError().Code == EErrorCode::OutOfMemory);
            }

            SECTION("When encoded data is truncated")
            {
                const auto Result = Codec.Decode(std::span(Buffer).first(Encoded.GetValue() - 1));

                CHECK(Result.IsError());
            }
        }

        SECTION("When the output buffer is too small")
        {
            std::array<uint8_t, 1> SmallBuffer{};

            const auto Result = Codec.Encode(Envelope.GetValue(), SmallBuffer);

            CHECK(Result.IsError());
        }

        SECTION("When encoding with allocations disabled")
        {
            FaultAllocator.SetFailAllocations(true);

            CHECK(Codec.Encode(Envelope.GetValue(), Buffer));
        }
    }

    SECTION("When encoding an invalid envelope")
    {
        const auto Result = Codec.Encode(FMessageEnvelope{}, Buffer);
        REQUIRE(Result.IsError());
        CHECK(Result.GetError().Code == EErrorCode::InvalidArgument);
    }

    SECTION("When decoding an empty buffer")
    { CHECK(Codec.Decode({}).IsError()); }

    SECTION("When decoding malformed protobuf data")
    {
        const std::array<uint8_t, 1> InvalidData{0xFF};

        const auto Result = Codec.Decode(InvalidData);
        REQUIRE(Result.IsError());
        CHECK(Result.GetError().Code == EErrorCode::SerializationFailed);
    }

    CHECK_FALSE(Allocator.HasActiveAllocations());
}
