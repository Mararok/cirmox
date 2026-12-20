// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <Cirmox/Encoding/Cobs.h>
#include <Cirmox/Util/Result.h>

namespace Cirmox::Messaging::Transport::CobsCrc32Framing
{
    inline constexpr size_t ChecksumSize = sizeof(uint32_t);
    inline constexpr uint8_t Delimiter = 0x00;

    [[nodiscard]] constexpr size_t GetRequiredScratchSize(size_t PayloadSize) noexcept
    { return PayloadSize + ChecksumSize; }

    [[nodiscard]] constexpr size_t GetMaxFrameSize(size_t PayloadSize) noexcept
    { return Cobs::GetMaxEncodedSize(GetRequiredScratchSize(PayloadSize)) + 1; }

    [[nodiscard]] TResult<size_t> Encode(std::span<const uint8_t> Payload, std::span<uint8_t> Output, std::span<uint8_t> Scratch);

    [[nodiscard]] TResult<size_t> Decode(std::span<const uint8_t> Frame, std::span<uint8_t> Output);
}
