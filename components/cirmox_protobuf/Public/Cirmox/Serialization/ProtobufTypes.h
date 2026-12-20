// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <concepts>
#include <type_traits>

#include <pb.h>

#include <Cirmox/Util/DataObject.h>

namespace Cirmox
{
    template <typename T>
    struct ProtobufTraits
    {
        static constexpr const pb_msgdesc_t* Descriptor = nullptr;
    };

    template <typename T>
    concept CProtobufDataObject = CDataObject<T> && requires
    {
        requires std::same_as<decltype(ProtobufTraits<std::remove_cvref_t<T>>::Descriptor), const pb_msgdesc_t* const>;

        requires ProtobufTraits<std::remove_cvref_t<T>>::Descriptor != nullptr;
    };

    template <CProtobufDataObject T>
    inline constexpr const pb_msgdesc_t* ProtobufDescriptorOf = ProtobufTraits<std::remove_cvref_t<T>>::Descriptor;
}

#define CIRMOX_DECLARE_PROTOBUF_TRAITS(Type, PBDescriptor)                                                                                                     \
    template <>                                                                                                                                                \
    struct Cirmox::ProtobufTraits<Type>                                                                                                                        \
    {                                                                                                                                                          \
        static constexpr const pb_msgdesc_t* Descriptor = PBDescriptor;                                                                                        \
    };
