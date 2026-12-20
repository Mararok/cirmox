// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <Cirmox/Util/Result.h>

namespace Cirmox::Cobs
{
    [[nodiscard]] constexpr size_t GetMaxEncodedSize(size_t Size) noexcept
    { return Size + Size / 254 + 1; }

    [[nodiscard]] TResult<size_t> Encode(std::span<const uint8_t> Input, std::span<uint8_t> Output);
    [[nodiscard]] TResult<size_t> Decode(std::span<const uint8_t> Input, std::span<uint8_t> Output);
}
