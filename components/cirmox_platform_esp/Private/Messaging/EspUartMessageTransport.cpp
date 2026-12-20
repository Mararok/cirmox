// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Platform/Messaging/EspUartMessageTransport.h>

#include <algorithm>

namespace Cirmox
{
    using namespace Messaging::Transport;

    FEspUartMessageTransportBase::FEspUartMessageTransportBase(uart_port_t Port) noexcept : Port(Port) {}

    void FEspUartMessageTransportBase::Initialize(FStreamFrameReaderBase& InReader, std::span<uint8_t> InTxBuffer, std::span<uint8_t> InTxScratch,
                                                  std::span<uint8_t> InRxScratch, std::span<uint8_t> InRxBuffer, size_t InMaxPacketSize) noexcept
    {
        Reader = &InReader;

        TxBuffer = InTxBuffer;
        TxScratch = InTxScratch;
        RxScratch = InRxScratch;
        RxBuffer = InRxBuffer;

        MaxPacketSize = InMaxPacketSize;
    }

    FResult FEspUartMessageTransportBase::Send(std::span<const uint8_t> Packet)
    {
        if (Packet.empty()) { return Err(EErrorCode::InvalidArgument); }
        if (Packet.size() > MaxPacketSize) { return Err(EErrorCode::CapacityExceeded); }

        const std::lock_guard Lock(TxMutex);

        if (!uart_is_driver_installed(Port)) { return Err(EErrorCode::NotInitialized); }

        const auto Result = CobsCrc32Framing::Encode(Packet, TxBuffer, TxScratch);

        if (!Result) { return Err(Result.GetError()); }

        const auto Frame = TxBuffer.first(Result.GetValue());

        const int Written = uart_write_bytes(Port, Frame.data(), Frame.size());

        if (Written < 0 || static_cast<size_t>(Written) != Frame.size()) { return Err(EErrorCode::IOError); }

        return Ok();
    }

    TResult<size_t> FEspUartMessageTransportBase::Receive(std::span<uint8_t> Output)
    {
        if (Output.empty()) { return Err(EErrorCode::InvalidArgument); }

        const std::lock_guard Lock(RxMutex);

        if (!uart_is_driver_installed(Port)) { return Err(EErrorCode::NotInitialized); }

        while (true)
        {
            if (RxOffset == RxSize)
            {
                const int Read = uart_read_bytes(Port, RxBuffer.data(), RxBuffer.size(), 0);

                if (Read < 0) { return Err(EErrorCode::IOError); }
                if (Read == 0) { return Ok(size_t{0}); }

                RxOffset = 0;
                RxSize = static_cast<size_t>(Read);
            }

            const auto Byte = RxBuffer[RxOffset++];
            const auto ReadResult = Reader->Push(Byte);

            if (ReadResult == EStreamFrameReadResult::Overflow) { return Err(EErrorCode::CapacityExceeded); }

            if (ReadResult != EStreamFrameReadResult::Completed) { continue; }

            const auto Result = CobsCrc32Framing::Decode(Reader->GetFrame(), RxScratch);

            Reader->Reset();

            if (!Result) { return Err(Result.GetError()); }

            const auto PacketSize = Result.GetValue();

            if (PacketSize == 0) { return Err(EErrorCode::InvalidArgument); }
            if (PacketSize > MaxPacketSize || PacketSize > Output.size()) { return Err(EErrorCode::CapacityExceeded); }

            std::ranges::copy(RxScratch.first(PacketSize), Output.begin());

            return Ok(PacketSize);
        }
    }

    size_t FEspUartMessageTransportBase::GetMaxPacketSize() const noexcept
    { return MaxPacketSize; }

    uart_port_t FEspUartMessageTransportBase::GetPort() const noexcept
    { return Port; }
}
