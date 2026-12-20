// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#ifndef CIRMOX_CUSTOM_CRC32

#include <Cirmox/Hash/Crc32.h>
#include <array>

namespace Cirmox::Crc32
{
    namespace
    {
        constexpr uint32_t Polynomial = 0xEDB88320u;

        constexpr auto GenerateTable() noexcept
        {
            std::array<uint32_t, 256> Table{};

            for (uint32_t Index = 0; Index < Table.size(); ++Index)
            {
                uint32_t Value = Index;

                for (uint32_t Bit = 0; Bit < 8; ++Bit)
                {
                    Value = (Value >> 1) ^ ((Value & 1u) ? Polynomial : 0u);
                }

                Table[Index] = Value;
            }

            return Table;
        }

        constexpr auto Table = GenerateTable();
    } // namespace

    uint32_t Update(uint32_t State, std::span<const uint8_t> Data) noexcept
    {
        for (const auto Byte : Data)
        {
            State = (State >> 8) ^ Table[(State ^ Byte) & 0xFFu];
        }

        return State;
    }
}

#endif
