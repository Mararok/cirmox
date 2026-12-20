// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>
#include <span>

namespace Cirmox::Crc32
{
    inline constexpr uint32_t InitialValue = 0xFFFFFFFFu;

    [[nodiscard]] uint32_t Update(uint32_t State, std::span<const uint8_t> Data) noexcept;

    [[nodiscard]] constexpr uint32_t Finalize(uint32_t State) noexcept
    { return State ^ 0xFFFFFFFFu; }

    [[nodiscard]] inline uint32_t Compute(std::span<const uint8_t> Data) noexcept
    { return Finalize(Update(InitialValue, Data)); }
}
