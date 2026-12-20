// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <array>
#include <mutex>
#include <span>

#include <driver/uart.h>

#include <Cirmox/Framing/CobsFraming.h>
#include <Cirmox/Framing/StreamFrameReader.h>
#include <Cirmox/Messaging/Transport/MessageTransport.h>

namespace Cirmox
{
    using namespace Messaging::Transport;

    class FEspUartMessageTransportBase : public IMessageTransport
    {
    public:
        FEspUartMessageTransportBase(const FEspUartMessageTransportBase&) = delete;
        FEspUartMessageTransportBase& operator=(const FEspUartMessageTransportBase&) = delete;

        [[nodiscard]] FResult Send(std::span<const uint8_t> Packet) override;
        [[nodiscard]] TResult<size_t> Receive(std::span<uint8_t> Output) override;

        [[nodiscard]] size_t GetMaxPacketSize() const noexcept;
        [[nodiscard]] uart_port_t GetPort() const noexcept;

    protected:
        explicit FEspUartMessageTransportBase(uart_port_t Port) noexcept;
        ~FEspUartMessageTransportBase() override = default;

        void Initialize(FStreamFrameReaderBase& InReader, std::span<uint8_t> InTxBuffer, std::span<uint8_t> InTxScratch, std::span<uint8_t> InRxScratch,
                        std::span<uint8_t> InRxBuffer, size_t InMaxPacketSize) noexcept;

    private:
        const uart_port_t Port;

        FStreamFrameReaderBase* Reader = nullptr;

        std::span<uint8_t> TxBuffer;
        std::span<uint8_t> TxScratch;
        std::span<uint8_t> RxScratch;
        std::span<uint8_t> RxBuffer;

        size_t MaxPacketSize = 0;
        size_t RxOffset = 0;
        size_t RxSize = 0;

        std::mutex TxMutex;
        std::mutex RxMutex;
    };

    template <size_t TMaxPacketSize = 1024, size_t ReadBufferSize = 128>
    class TEspUartMessageTransport final : public FEspUartMessageTransportBase
    {
        static_assert(TMaxPacketSize > 0);
        static_assert(ReadBufferSize > 0);

        static constexpr size_t FrameSize = CobsCrc32Framing::GetMaxFrameSize(TMaxPacketSize);
        static constexpr size_t ScratchSize = CobsCrc32Framing::GetRequiredScratchSize(TMaxPacketSize);

    public:
        explicit TEspUartMessageTransport(uart_port_t Port) noexcept : FEspUartMessageTransportBase(Port)
        { Initialize(ReaderStorage, TxStorage, TxScratchStorage, RxScratchStorage, RxStorage, TMaxPacketSize); }

    private:
        TStreamFrameReader<FrameSize> ReaderStorage{CobsCrc32Framing::Delimiter};

        std::array<uint8_t, FrameSize> TxStorage;
        std::array<uint8_t, ScratchSize> TxScratchStorage;
        std::array<uint8_t, ScratchSize> RxScratchStorage;
        std::array<uint8_t, ReadBufferSize> RxStorage;
    };

    using FEspUartMessageTransport = TEspUartMessageTransport<>;
}
