// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#ifdef CIRMOX_CUSTOM_CRC32

#include <Cirmox/Hash/Crc32.h>
#include <esp_rom_crc.h>

namespace Cirmox::Crc32
{
    uint32_t Update(uint32_t State, std::span<const uint8_t> Data) noexcept
    {
        if (Data.empty()) { return State; }

        return ~esp_rom_crc32_le(~State, Data.data(), static_cast<uint32_t>(Data.size()));
    }
}

#endif
