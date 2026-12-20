// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>
#include <catch2/trompeloeil.hpp>

#include <Cirmox/Serialization/SerializationService.h>
#include <Cirmox/Serialization/Serializer.h>

using namespace Cirmox;

class FMockSerializer final : public ISerializer
{
public:
    MAKE_CONST_MOCK0(GetFormatId, SerializationFormatId(), noexcept override);

    MAKE_CONST_MOCK1(Supports, bool(DataObjectTypeId), noexcept override);

    MAKE_CONST_MOCK1(GetTypeSize, TResult<size_t>(DataObjectTypeId), override);

    MAKE_CONST_MOCK4(Serialize, TResult<size_t>(DataObjectTypeId, const void*, uint8_t*, size_t), override);

    MAKE_CONST_MOCK3(Deserialize, TResult<FUniqueData>(DataObjectTypeId, const uint8_t*, size_t), override);

    MAKE_CONST_MOCK4(Deserialize, TResult<bool>(DataObjectTypeId, const uint8_t*, size_t, const DeserializeHandler&), override);
};


TEST_CASE("SerializationService delegates serialization", "[serialization][service]")
{
    FMockSerializer Serializer;
    FSerializationService Service;

    ALLOW_CALL(Serializer, GetFormatId()).RETURN(SerializationFormatIds::Protobuf);

    REQUIRE(Service.Register(Serializer).IsSuccess());

    const uint32_t Data = 42;
    std::array<uint8_t, 64> Buffer{};

    REQUIRE_CALL(Serializer, Serialize(100, &Data, Buffer.data(), Buffer.size())).TIMES(1).RETURN(Ok<size_t>(4));

    const auto Result = Service.Serialize(SerializationFormatIds::Protobuf, 100, &Data, Buffer.data(), Buffer.size());

    REQUIRE(Result.IsSuccess());
    REQUIRE(Result.GetValue() == 4);
}
