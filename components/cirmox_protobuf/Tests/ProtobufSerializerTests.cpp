// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include <Cirmox/Memory/FaultInjectionAllocator.h>
#include <Cirmox/Memory/HeapAllocator.h>
#include <Cirmox/Memory/TrackingAllocator.h>
#include <Cirmox/Serialization/ProtobufSerializer.h>

#include "Fixtures/TestData.pb.h"

#include <array>

using namespace Cirmox;

struct FUnknownTestData
{
};

struct FRegisteredTestData
{ uint32_t Value; };


CIRMOX_DECLARE_DATA_OBJECT(CirmoxTest_TestData, 1);

CIRMOX_DECLARE_DATA_OBJECT(CirmoxTest_LargeData, 2);

CIRMOX_DECLARE_DATA_OBJECT(FRegisteredTestData, 3);

CIRMOX_DECLARE_PROTOBUF_TRAITS(CirmoxTest_TestData, CirmoxTest_TestData_fields);

TEST_CASE ("ProtobufTraits","[Cirmox][Protobuf]")
{
    using namespace Cirmox;

    SECTION("Unknown data type")
    {
        STATIC_REQUIRE_FALSE(CDataObject<FUnknownTestData>);
        STATIC_REQUIRE_FALSE(CProtobufDataObject<FUnknownTestData>);
    }

    SECTION("Registered data without Protobuf support")
    {
        STATIC_REQUIRE(CDataObject<FRegisteredTestData>);
        STATIC_REQUIRE_FALSE(CProtobufDataObject<FRegisteredTestData>);
    }

    SECTION("Registered Protobuf data")
    {
        STATIC_REQUIRE(CDataObject<CirmoxTest_TestData>);
        STATIC_REQUIRE(CProtobufDataObject<CirmoxTest_TestData>);
    }

    SECTION("Protobuf descriptor")
    { REQUIRE(ProtobufTraits<CirmoxTest_TestData>::Descriptor == CirmoxTest_TestData_fields); }

    SECTION("Const and reference qualified data")
    {
        STATIC_REQUIRE(CProtobufDataObject<const CirmoxTest_TestData>);
        STATIC_REQUIRE(CProtobufDataObject<CirmoxTest_TestData&>);
        STATIC_REQUIRE(CProtobufDataObject<const CirmoxTest_TestData&>);
    }
}

TEST_CASE ("ProtobufSerializer memory management","[protobuf][memory]")
{
    FHeapAllocator HeapAllocator;
    FFaultInjectionAllocator FaultAllocator(HeapAllocator);
    FTrackingAllocator Allocator(FaultAllocator);

    FProtobufSerializer Serializer(Allocator);

    REQUIRE(Serializer.Register<CirmoxTest_TestData>(CirmoxTest_TestData_fields).IsSuccess());
    REQUIRE(Serializer.Register<CirmoxTest_LargeData>(CirmoxTest_LargeData_fields).IsSuccess());

    CirmoxTest_TestData Data = CirmoxTest_TestData_init_zero;

    Data.id = 42;
    Data.value = -123;
    Data.enabled = true;

    std::array<uint8_t, 2048> Buffer{};

    const auto EncodeResult = Serializer.Serialize(Data, Buffer.data(), Buffer.size());

    REQUIRE(EncodeResult.IsSuccess());

    const size_t EncodedSize = EncodeResult.GetValue();

    SECTION("Serialization does not allocate memory")
    {
        const auto Stats = Allocator.GetStats();

        REQUIRE(Stats.has_value());

        CHECK(Stats->TotalAllocations == 0);
        CHECK(Stats->FailedAllocations == 0);
        CHECK(Stats->PeakUsedBytes == 0);
    }

    SECTION("Owning deserialization allocates memory")
    {
        {
            auto Result = Serializer.Deserialize(DataObjectTypeIdOf<CirmoxTest_TestData>, Buffer.data(), EncodedSize);

            REQUIRE(Result.IsSuccess());

            const auto Stats = Allocator.GetStats();

            REQUIRE(Stats.has_value());

            CHECK(Stats->AllocationCount == 1);
            CHECK(Stats->TotalAllocations == 1);
            CHECK(Stats->UsedBytes >= sizeof(CirmoxTest_TestData));
            CHECK(Stats->PeakUsedBytes == Stats->UsedBytes);
            CHECK(Allocator.HasActiveAllocations());
        }

        CHECK(Allocator.GetTotalDeallocations() == 1);
        CHECK(Allocator.GetStats()->UsedBytes == 0);
        CHECK_FALSE(Allocator.HasActiveAllocations());
    }

    SECTION("Stack deserialization does not allocate memory")
    {
        size_t HandlerCalls = 0;

        const auto Result = Serializer.Deserialize<CirmoxTest_TestData>(Buffer.data(), EncodedSize,
                                                                        [&](const CirmoxTest_TestData& DecodedData)
                                                                        {
                                                                            ++HandlerCalls;

                                                                            CHECK(DecodedData.id == Data.id);
                                                                            CHECK(DecodedData.value == Data.value);
                                                                            CHECK(DecodedData.enabled == Data.enabled);

                                                                            CHECK_FALSE(Allocator.HasActiveAllocations());

                                                                            return Ok(true);
                                                                        });

        REQUIRE(Result.IsSuccess());

        CHECK(Result.GetValue());
        CHECK(HandlerCalls == 1);
        CHECK(Allocator.GetStats()->TotalAllocations == 0);
        CHECK(Allocator.GetStats()->FailedAllocations == 0);
        CHECK(Allocator.GetStats()->PeakUsedBytes == 0);
    }

    SECTION("Large message deserialization falls back to heap")
    {
        CirmoxTest_LargeData LargeData = CirmoxTest_LargeData_init_zero;

        LargeData.payload.size = 1024;
        LargeData.payload.bytes[0] = 42;
        LargeData.payload.bytes[1023] = 123;

        const auto LargeEncodeResult = Serializer.Serialize(LargeData, Buffer.data(), Buffer.size());

        REQUIRE(LargeEncodeResult.IsSuccess());

        size_t HandlerCalls = 0;

        const auto Result = Serializer.Deserialize<CirmoxTest_LargeData>(Buffer.data(), LargeEncodeResult.GetValue(),
                                                                         [&](const CirmoxTest_LargeData& Decoded)
                                                                         {
                                                                             ++HandlerCalls;

                                                                             CHECK(Decoded.payload.size == 1024);
                                                                             CHECK(Decoded.payload.bytes[0] == 42);
                                                                             CHECK(Decoded.payload.bytes[1023] == 123);

                                                                             CHECK(Allocator.HasActiveAllocations());
                                                                             CHECK(Allocator.GetStats()->AllocationCount == 1);
                                                                             CHECK(Allocator.GetStats()->UsedBytes >= sizeof(CirmoxTest_LargeData));

                                                                             return Ok(true);
                                                                         });

        REQUIRE(Result.IsSuccess());

        CHECK(Result.GetValue());
        CHECK(HandlerCalls == 1);
        CHECK(Allocator.GetStats()->TotalAllocations == 1);
        CHECK(Allocator.GetTotalDeallocations() == 1);
    }

    SECTION("Owning deserialization releases memory on decoding failure")
    {
        constexpr std::array<uint8_t, 2> InvalidBuffer{0x08, 0x80};

        const auto Result = Serializer.Deserialize(DataObjectTypeIdOf<CirmoxTest_TestData>, InvalidBuffer.data(), InvalidBuffer.size());

        REQUIRE(Result.IsError());

        CHECK(Result.GetError().Code == EErrorCode::SerializationFailed);
        CHECK(Allocator.GetStats()->TotalAllocations == 1);
        CHECK(Allocator.GetTotalDeallocations() == 1);
        CHECK(Allocator.GetStats()->FailedAllocations == 0);
    }

    SECTION("Stack deserialization does not allocate memory on decoding failure")
    {
        constexpr std::array<uint8_t, 2> InvalidBuffer{0x08, 0x80};

        size_t HandlerCalls = 0;

        const auto Result = Serializer.Deserialize<CirmoxTest_TestData>(InvalidBuffer.data(), InvalidBuffer.size(),
                                                                        [&](const CirmoxTest_TestData& Decoded)
                                                                        {
                                                                            ++HandlerCalls;
                                                                            return Ok(true);
                                                                        });

        REQUIRE(Result.IsError());

        CHECK(Result.GetError().Code == EErrorCode::SerializationFailed);
        CHECK(HandlerCalls == 0);
        CHECK(Allocator.GetStats()->TotalAllocations == 0);
        CHECK(Allocator.GetStats()->FailedAllocations == 0);
    }

    SECTION("Handle allocation failure")
    {
        FaultAllocator.SetFailAllocations(true);

        const auto Result = Serializer.Deserialize(DataObjectTypeIdOf<CirmoxTest_TestData>, Buffer.data(), EncodedSize);

        REQUIRE(Result.IsError());

        CHECK(Result.GetError().Code == EErrorCode::OutOfMemory);
        CHECK(Allocator.GetStats()->FailedAllocations == 1);
        CHECK(Allocator.GetStats()->TotalAllocations == 0);
        CHECK(Allocator.GetStats()->PeakUsedBytes == 0);
    }

    SECTION("Stack deserialization succeeds even when allocations fail")
    {
        FaultAllocator.SetFailAllocations(true);

        size_t HandlerCalls = 0;

        const auto Result = Serializer.Deserialize<CirmoxTest_TestData>(Buffer.data(), EncodedSize,
                                                                        [&](const CirmoxTest_TestData& Decoded)
                                                                        {
                                                                            ++HandlerCalls;
                                                                            return Ok(true);
                                                                        });

        REQUIRE(Result.IsSuccess());

        CHECK(Result.GetValue());
        CHECK(HandlerCalls == 1);
        CHECK(Allocator.GetStats()->FailedAllocations == 0);
        CHECK(Allocator.GetStats()->TotalAllocations == 0);
    }

    SECTION("Heap fallback handles allocation failure")
    {
        CirmoxTest_LargeData LargeData = CirmoxTest_LargeData_init_zero;

        LargeData.payload.size = 1024;

        const auto LargeEncodeResult = Serializer.Serialize(LargeData, Buffer.data(), Buffer.size());

        REQUIRE(LargeEncodeResult.IsSuccess());

        FaultAllocator.SetFailAllocations(true);

        size_t HandlerCalls = 0;

        const auto Result = Serializer.Deserialize<CirmoxTest_LargeData>(Buffer.data(), LargeEncodeResult.GetValue(),
                                                                         [&](const CirmoxTest_LargeData& Decoded)
                                                                         {
                                                                             ++HandlerCalls;
                                                                             return Ok(true);
                                                                         });

        REQUIRE(Result.IsError());

        CHECK(Result.GetError().Code == EErrorCode::OutOfMemory);
        CHECK(HandlerCalls == 0);
        CHECK(Allocator.GetStats()->FailedAllocations == 1);
        CHECK(Allocator.GetStats()->TotalAllocations == 0);
    }

    SECTION("Deserialization recovers after temporary allocation failure")
    {
        FaultAllocator.FailNextAllocation();

        const auto FailedResult = Serializer.Deserialize(DataObjectTypeIdOf<CirmoxTest_TestData>, Buffer.data(), EncodedSize);

        REQUIRE(FailedResult.IsError());

        CHECK(FailedResult.GetError().Code == EErrorCode::OutOfMemory);

        {
            auto Result = Serializer.Deserialize(DataObjectTypeIdOf<CirmoxTest_TestData>, Buffer.data(), EncodedSize);

            REQUIRE(Result.IsSuccess());

            CHECK(Allocator.GetStats()->AllocationCount == 1);
            CHECK(Allocator.GetStats()->TotalAllocations == 1);
            CHECK(Allocator.GetStats()->FailedAllocations == 1);
        }

        CHECK(Allocator.GetTotalDeallocations() == 1);
    }

    SECTION("Heap memory is released when handler returns false")
    {
        CirmoxTest_LargeData LargeData = CirmoxTest_LargeData_init_zero;

        LargeData.payload.size = 1024;

        const auto LargeEncodeResult = Serializer.Serialize(LargeData, Buffer.data(), Buffer.size());

        REQUIRE(LargeEncodeResult.IsSuccess());

        const auto Result = Serializer.Deserialize<CirmoxTest_LargeData>(Buffer.data(), LargeEncodeResult.GetValue(),
                                                                         [](const CirmoxTest_LargeData& Decoded) { return Ok(false); });

        REQUIRE(Result.IsSuccess());

        CHECK_FALSE(Result.GetValue());
        CHECK(Allocator.GetStats()->TotalAllocations == 1);
        CHECK(Allocator.GetTotalDeallocations() == 1);
    }

    const auto FinalStats = Allocator.GetStats();

    REQUIRE(FinalStats.has_value());

    CHECK_FALSE(Allocator.HasActiveAllocations());
    CHECK(FinalStats->UsedBytes == 0);
    CHECK(Allocator.GetTotalDeallocations() == FinalStats->TotalAllocations);
}
