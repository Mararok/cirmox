// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <Cirmox/Messaging/MessageEnvelope.h>
#include <Cirmox/Util/Result.h>

namespace Cirmox
{
    class IMessageEnvelopeCodec
    {
    public:
        virtual ~IMessageEnvelopeCodec() = default;

        [[nodiscard]] virtual TResult<size_t> Encode(const FMessageEnvelope& Envelope, std::span<uint8_t> Buffer) = 0;
        [[nodiscard]] virtual TResult<FMessageEnvelope> Decode(std::span<const uint8_t> Buffer) = 0;
    };
}
