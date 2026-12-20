// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Messaging/Transport/MessageEnvelopeCodec.h>

namespace Cirmox
{
    class FProtobufSerializer;
    class FMessageEnvelopeFactory;

    class FProtobufMessageEnvelopeCodec final : public IMessageEnvelopeCodec
    {
    public:
        FProtobufMessageEnvelopeCodec(FProtobufSerializer& Serializer, FMessageEnvelopeFactory& Factory) noexcept;

        [[nodiscard]] TResult<size_t> Encode(const FMessageEnvelope& Envelope, std::span<uint8_t> Buffer) override;
        [[nodiscard]] TResult<FMessageEnvelope> Decode(std::span<const uint8_t> Buffer) override;

    private:
        FProtobufSerializer& Serializer;
        FMessageEnvelopeFactory& Factory;
    };
}
