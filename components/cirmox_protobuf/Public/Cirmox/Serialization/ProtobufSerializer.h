// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <pb.h>

#include <Cirmox/Serialization/SerializationTypes.h>
#include <Cirmox/Serialization/Serializer.h>

#include "ProtobufConfig.h"
#include "ProtobufTypes.h"

namespace Cirmox
{
    class IAllocator;

    class FProtobufSerializer : public ISerializer
    {
    public:
        using ISerializer::Deserialize;
        using ISerializer::Serialize;

        explicit FProtobufSerializer(IAllocator& Allocator);

        // --- Type Registry Operations ---
        FResult Register(DataObjectTypeId TypeId, const pb_msgdesc_t* Descriptor, size_t TypeSize, size_t TypeAlignment);

        template <typename T>
        FResult Register(DataObjectTypeId TypeId, const pb_msgdesc_t* Descriptor)
        { return Register(TypeId, Descriptor, sizeof(T), alignof(T)); }

        template <CDataObject T>
        FResult Register(const pb_msgdesc_t* Descriptor)
        { return Register<T>(DataObjectTraits<T>::TypeId, Descriptor); }

        template <CProtobufDataObject T>
        [[nodiscard]] FResult Register()
        {
            using DataType = std::remove_cvref_t<T>;
            return Register(DataObjectTraits<DataType>::TypeId, ProtobufTraits<DataType>::Descriptor, sizeof(DataType), alignof(DataType));
        }

        FResult Unregister(DataObjectTypeId TypeId);

        [[nodiscard]] size_t GetTypeCount() const noexcept { return TypeCount; }
        [[nodiscard]] size_t GetTypeCapacity() const noexcept { return Types.size(); }

        // --- Serialize/Deserialize ---

        [[nodiscard]] TResult<size_t> Serialize(DataObjectTypeId TypeId, const void* Data, uint8_t* Buffer, size_t Size) const override;

        [[nodiscard]] TResult<FUniqueData> Deserialize(DataObjectTypeId TypeId, const uint8_t* Buffer, size_t Size) const override;

        [[nodiscard]] TResult<bool> Deserialize(DataObjectTypeId TypeId, const uint8_t* Buffer, size_t Size, const DeserializeHandler& Handler) const override;

        // --- Operations ---

        [[nodiscard]] TResult<size_t> GetTypeSize(DataObjectTypeId TypeId) const override;
        [[nodiscard]] SerializationFormatId GetFormatId() const noexcept override { return SerializationFormatIds::Protobuf; }
        [[nodiscard]] bool Supports(DataObjectTypeId TypeId) const noexcept override;

        static void ReleaseData(void* Data, const void* Context) noexcept;

    private:
        struct FDescriptorEntry
        {
            DataObjectTypeId TypeId = 0;
            const pb_msgdesc_t* PBDescriptor = nullptr;
            size_t Size = 0;
            size_t Alignment = 0;
        };

        FResult DecodeInto(const FDescriptorEntry& Entry, const uint8_t* Data, size_t Size, void* Destination) const;

        [[nodiscard]] const FDescriptorEntry* FindDescriptor(DataObjectTypeId TypeId) const noexcept;

    private:
        IAllocator& Allocator;

        std::array<FDescriptorEntry, Protobuf::Config::ProtobufSerializationMaxTypes> Types{};
        size_t TypeCount = 0;
    };
}
