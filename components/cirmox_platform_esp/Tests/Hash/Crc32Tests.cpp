// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Hash/Crc32.h>
#include "catch2/catch_test_macros.hpp"

TEST_CASE ("CRC32 standard test vector","[crc32]")
{
    constexpr std::array<uint8_t, 9> Data = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};

    CHECK(Cirmox::Crc32::Compute(Data) == 0xCBF43926u);
}
