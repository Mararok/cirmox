// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <array>
#include <mutex>
#include <span>

#include <Cirmox/Messaging/Transport/MessageEnvelopeCodec.h>
#include <Cirmox/Messaging/Transport/MessageTransport.h>

namespace Cirmox
{
    class FMessageBusBase;

    class FMessageConnectionBase
    {
    public:
        FMessageConnectionBase(const FMessageConnectionBase&) = delete;
        FMessageConnectionBase& operator=(const FMessageConnectionBase&) = delete;

        [[nodiscard]] FResult Send(const FMessageEnvelope& Envelope);
        [[nodiscard]] TResult<bool> Receive();

        [[nodiscard]] size_t GetTxCapacity() const noexcept { return TxBuffer.size(); }
        [[nodiscard]] size_t GetRxCapacity() const noexcept { return RxBuffer.size(); }

    protected:
        FMessageConnectionBase(FMessageBusBase& Bus, IMessageEnvelopeCodec& Codec, IMessageTransport& Transport) noexcept;
        ~FMessageConnectionBase() = default;

        void Initialize(std::span<uint8_t> Tx, std::span<uint8_t> Rx) noexcept;

    private:
        FMessageBusBase& Bus;
        IMessageEnvelopeCodec& Codec;
        IMessageTransport& Transport;

        std::span<uint8_t> TxBuffer;
        std::span<uint8_t> RxBuffer;

        std::mutex TxMutex;
        std::mutex RxMutex;
    };

    template <size_t TxCapacity = 1024, size_t RxCapacity = TxCapacity>
    class TMessageConnection final : public FMessageConnectionBase
    {
        static_assert(TxCapacity > 0);
        static_assert(RxCapacity > 0);

    public:
        TMessageConnection(FMessageBusBase& Bus, IMessageEnvelopeCodec& Codec, IMessageTransport& Transport) : FMessageConnectionBase(Bus, Codec, Transport)
        { Initialize(TxStorage, RxStorage); }

    private:
        std::array<uint8_t, TxCapacity> TxStorage{};
        std::array<uint8_t, RxCapacity> RxStorage{};
    };

    using FMessageConnection = TMessageConnection<>;
}
