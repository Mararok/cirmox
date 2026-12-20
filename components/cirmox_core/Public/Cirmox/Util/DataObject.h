// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <concepts>
#include <cstdint>
#include <type_traits>

namespace Cirmox
{
    using DataObjectTypeId = uint32_t;

    namespace DataObjectTypeIds
    {
        inline constexpr DataObjectTypeId Invalid = 0;
    }

    template <typename T>
    struct DataObjectTraits;

    template <DataObjectTypeId Id>
    struct DataObjectTypeTraits;

    template <typename T>
    concept CDataObject = requires
    {
        requires std::same_as<decltype(DataObjectTraits<std::remove_cvref_t<T>>::TypeId), const DataObjectTypeId>;

        typename std::integral_constant<DataObjectTypeId, DataObjectTraits<std::remove_cvref_t<T>>::TypeId>;

        requires DataObjectTraits<std::remove_cvref_t<T>>::TypeId != DataObjectTypeIds::Invalid;

        requires std::same_as<typename DataObjectTypeTraits<DataObjectTraits<std::remove_cvref_t<T>>::TypeId>::Type, std::remove_cvref_t<T>>;
    };

    template <CDataObject T>
    inline constexpr DataObjectTypeId DataObjectTypeIdOf = DataObjectTraits<std::remove_cvref_t<T>>::TypeId;
}

#define CIRMOX_DECLARE_DATA_OBJECT(ObjectType, Id)                                                                                                             \
    template <>                                                                                                                                                \
    struct Cirmox::DataObjectTraits<ObjectType>                                                                                                                \
    {                                                                                                                                                          \
        static constexpr Cirmox::DataObjectTypeId TypeId = Id;                                                                                                 \
    };                                                                                                                                                         \
                                                                                                                                                               \
    template <>                                                                                                                                                \
    struct Cirmox::DataObjectTypeTraits<Id>                                                                                                                    \
    {                                                                                                                                                          \
        using Type = ObjectType;                                                                                                                               \
    };
