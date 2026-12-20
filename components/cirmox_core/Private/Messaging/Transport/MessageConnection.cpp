// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Messaging/Transport/MessageConnection.h>

#include <Cirmox/Messaging/MessageBus.h>

namespace Cirmox
{
    FMessageConnectionBase::FMessageConnectionBase(FMessageBusBase& Bus, IMessageEnvelopeCodec& Codec, IMessageTransport& Transport) noexcept :
        Bus(Bus), Codec(Codec), Transport(Transport)
    {
    }

    void FMessageConnectionBase::Initialize(std::span<uint8_t> Tx, std::span<uint8_t> Rx) noexcept
    {
        TxBuffer = Tx;
        RxBuffer = Rx;
    }

    FResult FMessageConnectionBase::Send(const FMessageEnvelope& Envelope)
    {
        std::lock_guard Lock(TxMutex);

        const auto Result = Codec.Encode(Envelope, TxBuffer);

        if (!Result) { return Err(Result.GetError()); }

        const auto Size = Result.GetValue();

        if (Size == 0 || Size > TxBuffer.size()) { return Err(EErrorCode::InvalidState); }

        return Transport.Send(TxBuffer.first(Size));
    }

    TResult<bool> FMessageConnectionBase::Receive()
    {
        auto Decoded = [this]() -> TResult<FMessageEnvelope>
        {
            std::lock_guard Lock(RxMutex);

            const auto Result = Transport.Receive(RxBuffer);

            if (!Result) { return Err(Result.GetError()); }

            const auto Size = Result.GetValue();

            if (Size == 0) { return Ok(FMessageEnvelope{}); }
            if (Size > RxBuffer.size()) { return Err(EErrorCode::InvalidState); }

            return Codec.Decode(RxBuffer.first(Size));
        }();

        if (!Decoded) { return Err(Decoded.GetError()); }

        const auto& Envelope = Decoded.GetValue();

        if (!Envelope.IsValid()) { return Ok(false); }

        const auto Result = Bus.Send(Envelope);

        if (!Result) { return Err(Result.GetError()); }

        return Ok(true);
    }
}
