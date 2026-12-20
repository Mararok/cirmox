// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Serialization/ProtobufSerializer.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>

#include <pb_decode.h>
#include <pb_encode.h>

using namespace Cirmox;

FProtobufSerializer::FProtobufSerializer(IAllocator& Allocator) : Allocator(Allocator) {}

TResult<void> FProtobufSerializer::Register(DataObjectTypeId TypeId, const pb_msgdesc_t* Descriptor, size_t TypeSize, size_t TypeAlignment)
{
    if (TypeId == 0 || !Descriptor || TypeSize == 0 || !std::has_single_bit(TypeAlignment)) { return Err(EErrorCode::InvalidArgument); }

    if (FindDescriptor(TypeId)) { return Err(EErrorCode::AlreadyInitialized); }
    if (TypeCount == Types.size()) { return Err(EErrorCode::CapacityExceeded); }

    Types[TypeCount++] = FDescriptorEntry{.TypeId = TypeId, .PBDescriptor = Descriptor, .Size = TypeSize, .Alignment = TypeAlignment};

    return Ok();
}

TResult<void> FProtobufSerializer::Unregister(DataObjectTypeId TypeId)
{
    if (TypeId == 0) { return Err(EErrorCode::InvalidArgument); }

    const auto End = Types.begin() + TypeCount;
    const auto It = std::find_if(Types.begin(), End, [TypeId](const auto& Entry) { return Entry.TypeId == TypeId; });

    if (It == End) { return Err(EErrorCode::NotFound); }

    *It = Types[--TypeCount];
    Types[TypeCount] = {};

    return Ok();
}

TResult<size_t> FProtobufSerializer::Serialize(DataObjectTypeId Type, const void* Data, uint8_t* Buffer, size_t Capacity) const
{
    if (!Data || !Buffer || Capacity == 0) { return Err(EErrorCode::InvalidArgument); }

    const FDescriptorEntry* Entry = FindDescriptor(Type);
    if (!Entry) { return Err(EErrorCode::NotFound); }

    auto Stream = pb_ostream_from_buffer(Buffer, Capacity);
    if (!pb_encode(&Stream, Entry->PBDescriptor, Data)) { return Err(EErrorCode::SerializationFailed, PB_GET_ERROR(&Stream)); }

    return TResult<size_t>::Success(Stream.bytes_written);
}

TResult<bool> FProtobufSerializer::Deserialize(DataObjectTypeId TypeId, const uint8_t* Data, size_t Size, const DeserializeHandler& Handler) const
{
    if (!Handler || (!Data && Size > 0)) { return Err(EErrorCode::InvalidArgument); }

    const auto* Entry = FindDescriptor(TypeId);
    if (!Entry) { return Err(EErrorCode::NotFound); }

    alignas(std::max_align_t) uint8_t Buffer[Protobuf::Config::ProtobufStackBufferSize];

    if (Entry->Size > sizeof(Buffer) || Entry->Alignment > alignof(std::max_align_t))
    {
        auto Result = Deserialize(TypeId, Data, Size);
        if (!Result) { return Err(Result.GetError()); }

        return Handler(Result.GetValue().Get());
    }

    auto Result = DecodeInto(*Entry, Data, Size, Buffer);
    if (!Result) { return Err(Result.GetError()); }

    const auto* Descriptor = Entry->PBDescriptor;

    const auto Accepted = Handler(Buffer);

    ReleaseData(Buffer, Descriptor);

    return Accepted;
}

TResult<FUniqueData> FProtobufSerializer::Deserialize(DataObjectTypeId TypeId, const uint8_t* Data, size_t Size) const
{
    if (!Data && Size > 0) { return Err(EErrorCode::InvalidArgument); }

    const auto* Entry = FindDescriptor(TypeId);
    if (!Entry) { return Err(EErrorCode::NotFound); }

    auto Allocation = FUniqueBuffer::Create(Allocator, Entry->Size, Entry->Alignment);
    if (!Allocation) { return Err(Allocation.GetError()); }

    auto Buffer = std::move(Allocation.GetValue());

    auto Result = DecodeInto(*Entry, Data, Size, Buffer.GetData());
    if (!Result) { return Err(Result.GetError()); }

    return Ok(FUniqueData(std::move(Buffer), &ReleaseData, Entry->PBDescriptor));
}

FResult FProtobufSerializer::DecodeInto(const FDescriptorEntry& Entry, const uint8_t* Data, size_t Size, void* Destination) const
{
    std::memset(Destination, 0, Entry.Size);

    const uint8_t Empty = 0;
    auto Stream = pb_istream_from_buffer(Size ? Data : &Empty, Size);

    if (!pb_decode(&Stream, Entry.PBDescriptor, Destination)) { return Err(EErrorCode::SerializationFailed); }

    return Ok();
}

TResult<size_t> FProtobufSerializer::GetTypeSize(DataObjectTypeId Type) const
{
    const auto Entry = FindDescriptor(Type);
    if (!Entry) { return Err(EErrorCode::NotFound); }

    return Ok(Entry->Size);
}

const FProtobufSerializer::FDescriptorEntry* FProtobufSerializer::FindDescriptor(DataObjectTypeId TypeId) const noexcept
{
    const auto ActiveTypes = std::span(Types).first(TypeCount);
    const auto It = std::ranges::find(ActiveTypes, TypeId, &FDescriptorEntry::TypeId);

    return It != ActiveTypes.end() ? &*It : nullptr;
}

bool FProtobufSerializer::Supports(DataObjectTypeId TypeId) const noexcept
{ return FindDescriptor(TypeId) != nullptr; }

void FProtobufSerializer::ReleaseData(void* Data, const void* Context) noexcept
{
#ifdef PB_ENABLE_MALLOC
    pb_release(static_cast<const pb_msgdesc_t*>(Context), Data);
#endif
}
