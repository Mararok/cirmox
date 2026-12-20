// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Serialization/SerializationService.h>

#include <algorithm>

using namespace Cirmox;

FSerializationService& FSerializationService::GetInstance() noexcept
{
    static FSerializationService Instance;
    return Instance;
}

FResult FSerializationService::Register(ISerializer& Serializer) noexcept
{
    const auto Format = Serializer.GetFormatId();

    if (Format == SerializationFormatIds::Invalid) { return Err(EErrorCode::InvalidArgument); }

    if (Get(Format) != nullptr) { return Err(EErrorCode::AlreadyExists); }

    if (SerializerCount >= Serializers.size()) { return Err(EErrorCode::CapacityExceeded); }

    Serializers[SerializerCount++] = {Format, &Serializer};

    return Ok();
}

FResult FSerializationService::Unregister(SerializationFormatId Format) noexcept
{
    for (size_t Index = 0; Index < SerializerCount; ++Index)
    {
        if (Serializers[Index].Format == Format)
        {
            Serializers[Index] = Serializers[--SerializerCount];
            Serializers[SerializerCount] = {};

            return Ok();
        }
    }

    return Err(EErrorCode::NotFound);
}

const ISerializer* FSerializationService::Get(SerializationFormatId Format) const noexcept
{
    const auto Entries = std::span{Serializers}.first(SerializerCount);
    const auto It = std::ranges::find(Entries, Format, &FSerializerEntry::Format);
    return It != Entries.end() ? It->Serializer : nullptr;
}

bool FSerializationService::Supports(SerializationFormatId Format, DataObjectTypeId TypeId) const noexcept
{
    const auto* Serializer = Get(Format);
    return Serializer != nullptr && Serializer->Supports(TypeId);
}

TResult<size_t> FSerializationService::Serialize(SerializationFormatId Format, DataObjectTypeId TypeId, const void* Message, uint8_t* Buffer, size_t Size) const
{
    const auto* Serializer = Get(Format);
    if (!Serializer) { return Err(EErrorCode::NotSupported); }

    return Serializer->Serialize(TypeId, Message, Buffer, Size);
}

TResult<FUniqueData> FSerializationService::Deserialize(SerializationFormatId Format, DataObjectTypeId TypeId, const uint8_t* Data, size_t Size) const
{
    const auto* Serializer = Get(Format);
    if (!Serializer) { return Err(EErrorCode::NotSupported); }

    return Serializer->Deserialize(TypeId, Data, Size);
}

TResult<bool> FSerializationService::Deserialize(SerializationFormatId Format, DataObjectTypeId TypeId, const uint8_t* Data, size_t Size,
                                                 const ISerializer::DeserializeHandler& Handler) const
{
    const auto* Serializer = Get(Format);
    if (!Serializer) { return Err(EErrorCode::NotSupported); }

    return Serializer->Deserialize(TypeId, Data, Size, Handler);
}
