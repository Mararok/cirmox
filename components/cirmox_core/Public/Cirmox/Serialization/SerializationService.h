// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include "Serializer.h"

#include <cstdint>
#include <span>

#include <Cirmox/Util/Result.h>
#include "SerializationConfig.h"

namespace Cirmox
{
    class FSerializationService
    {
    public:
        FSerializationService() = default;
        ~FSerializationService() = default;

        FSerializationService(const FSerializationService&) = delete;
        FSerializationService& operator=(const FSerializationService&) = delete;

        FSerializationService(FSerializationService&&) = delete;
        FSerializationService& operator=(FSerializationService&&) = delete;

        static FSerializationService& GetInstance() noexcept;

        // --- Registry Operations ---
        [[nodiscard]] FResult Register(ISerializer& Serializer) noexcept;
        [[nodiscard]] FResult Unregister(SerializationFormatId Format) noexcept;
        [[nodiscard]] const ISerializer* Get(SerializationFormatId Format) const noexcept;
        [[nodiscard]] bool IsRegistered(SerializationFormatId Format) const noexcept { return Get(Format) != nullptr; }

        [[nodiscard]] size_t GetCount() const noexcept { return SerializerCount; }
        [[nodiscard]] static constexpr size_t GetCapacity() noexcept { return Config::SerializationMaxFormats; }
        [[nodiscard]] bool IsFull() const noexcept { return SerializerCount >= Serializers.size(); }

        [[nodiscard]] bool Supports(SerializationFormatId Format, DataObjectTypeId TypeId) const noexcept;

        // --- Serialize ---
        template <CDataObject T>
        [[nodiscard]] TResult<size_t> Serialize(SerializationFormatId Format, const T& Data, uint8_t* Buffer, size_t Size) const
        { return Serialize(Format, DataObjectTypeIdOf<T>, &Data, Buffer, Size); }

        template <CDataObject T>
        [[nodiscard]] TResult<size_t> Serialize(SerializationFormatId Format, const T& Data, std::span<uint8_t> Buffer) const
        { return Serialize(Format, Data, Buffer.data(), Buffer.size()); }

        [[nodiscard]] TResult<size_t> Serialize(SerializationFormatId Format, DataObjectTypeId TypeId, const void* Message, uint8_t* Buffer, size_t Size) const;

        // --- Deserialize ---
        template <CDataObject T>
        [[nodiscard]] TResult<TUniqueData<T>> Deserialize(SerializationFormatId Format, const uint8_t* Buffer, size_t Size) const
        {
            auto Result = Deserialize(Format, DataObjectTypeIdOf<T>, Buffer, Size);
            if (Result.IsError()) { return Err(Result.GetError()); }

            return Ok(TUniqueData<T>(std::move(Result).GetValue()));
        }

        template <CDataObject T>
        [[nodiscard]] TResult<TUniqueData<T>> Deserialize(SerializationFormatId Format, std::span<const uint8_t> Buffer, size_t Size) const
        { return Deserialize<T>(Format, Buffer.data(), Size); }

        [[nodiscard]] TResult<FUniqueData> Deserialize(SerializationFormatId Format, DataObjectTypeId TypeId, const uint8_t* Data, size_t Size) const;

        template <CDataObject T, CDeserializeHandler<T> THandler>
        [[nodiscard]] TResult<bool> Deserialize(SerializationFormatId Format, const uint8_t* Buffer, size_t Size, THandler&& Handler) const
        {
            return Deserialize(Format, DataObjectTypeIdOf<T>, Buffer, Size,
                               [&Handler](const void* Data) { return std::invoke(Handler, *static_cast<const T*>(Data)); });
        }

        [[nodiscard]] TResult<bool> Deserialize(SerializationFormatId Format, DataObjectTypeId TypeId, const uint8_t* Data, size_t Size,
                                                const ISerializer::DeserializeHandler& Handler) const;

    protected:
        struct FSerializerEntry
        {
            SerializationFormatId Format = SerializationFormatIds::Invalid;
            ISerializer* Serializer = nullptr;
        };

        std::array<FSerializerEntry, Config::SerializationMaxFormats> Serializers{};
        size_t SerializerCount = 0;
    };
}
