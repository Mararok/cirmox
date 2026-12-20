// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>

#include <Cirmox/Memory/UniqueData.h>
#include <Cirmox/Util/Result.h>
#include "Cirmox/Util/DataObject.h"
#include "SerializationTypes.h"

namespace Cirmox
{
    template <typename THandler, typename T>
    concept CDeserializeHandler = requires(THandler& Handler, const T& Data)
    {
        { std::invoke(Handler, Data) } -> std::same_as<TResult<bool>>;
    };

    class ISerializer
    {
    public:
        using DeserializeHandler = std::function<TResult<bool>(const void*)>;

        virtual ~ISerializer() = default;

        // --- Serialize ---

        [[nodiscard]] virtual TResult<size_t> Serialize(DataObjectTypeId TypeId, const void* Data, uint8_t* Buffer, size_t Size) const = 0;

        template <CDataObject T>
        [[nodiscard]] TResult<size_t> Serialize(const T& Data, uint8_t* Buffer, size_t Size) const
        { return Serialize(DataObjectTypeIdOf<T>, &Data, Buffer, Size); }

        // --- Deserialize ---

        [[nodiscard]] virtual TResult<FUniqueData> Deserialize(DataObjectTypeId TypeId, const uint8_t* Buffer, size_t Size) const = 0;

        template <CDataObject T>
        [[nodiscard]] TResult<TUniqueData<T>> Deserialize(const uint8_t* Buffer, size_t Size) const
        {
            auto Result = Deserialize(DataObjectTypeIdOf<T>, Buffer, Size);

            if (!Result) { return Result.GetError(); }

            return TUniqueData<T>(std::move(Result.GetValue()));
        }

        [[nodiscard]] virtual TResult<bool> Deserialize(DataObjectTypeId TypeId, const uint8_t* Buffer, size_t Size,
                                                        const DeserializeHandler& Handler) const = 0;

        template <CDataObject T, CDeserializeHandler<T> THandler>
        [[nodiscard]] TResult<bool> Deserialize(const uint8_t* Buffer, size_t Size, THandler&& Handler) const
        {
            return Deserialize(DataObjectTypeIdOf<T>, Buffer, Size,
                               [&Handler](const void* Data) { return std::invoke(Handler, *static_cast<const T*>(Data)); });
        }

        virtual TResult<size_t> GetTypeSize(DataObjectTypeId TypeId) const = 0;
        [[nodiscard]] virtual SerializationFormatId GetFormatId() const noexcept = 0;
        [[nodiscard]] virtual bool Supports(DataObjectTypeId TypeId) const noexcept = 0;
    };
}
