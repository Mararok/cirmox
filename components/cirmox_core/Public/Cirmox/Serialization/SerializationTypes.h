// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>

namespace Cirmox
{
    using SerializationFormatId = uint8_t;

    namespace SerializationFormatIds
    {
        inline constexpr SerializationFormatId Invalid = 0;
        inline constexpr SerializationFormatId Raw = 1;
        inline constexpr SerializationFormatId Protobuf = 2;
        inline constexpr SerializationFormatId Json = 3;

        inline constexpr SerializationFormatId CustomBegin = 128;
    } // namespace SerializationFormatIds

}
