// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <Cirmox/Util/Result.h>

namespace Cirmox
{
    class IMessageTransport
    {
    public:
        virtual ~IMessageTransport() = default;

        [[nodiscard]] virtual FResult Send(std::span<const uint8_t> Data) = 0;
        [[nodiscard]] virtual TResult<size_t> Receive(std::span<uint8_t> Buffer) = 0;
    };
}
