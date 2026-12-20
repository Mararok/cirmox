// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <algorithm>
#include <deque>
#include <mutex>
#include <vector>

#include "MessageTransport.h"

namespace Cirmox
{
    class FInMemoryMessageTransport final : public IMessageTransport
    {
    public:
        void Connect(FInMemoryMessageTransport& Transport) noexcept
        {
            Peer = &Transport;
            Transport.Peer = this;
        }

        [[nodiscard]] FResult Send(std::span<const uint8_t> Data) override
        {
            if (!Peer) { return Err(EErrorCode::InvalidState); }
            if (Data.empty()) { return Err(EErrorCode::InvalidArgument); }

            std::lock_guard Lock(Peer->Mutex);

            Peer->Packets.emplace_back(Data.begin(), Data.end());

            return Ok();
        }

        [[nodiscard]] TResult<size_t> Receive(std::span<uint8_t> Buffer) override
        {
            std::lock_guard Lock(Mutex);

            if (Packets.empty()) { return Ok(size_t{0}); }

            const auto& Packet = Packets.front();
            const auto Size = Packet.size();

            if (Size > Buffer.size()) { return Err(EErrorCode::CapacityExceeded); }

            std::ranges::copy(Packet, Buffer.begin());

            Packets.pop_front();

            return Ok(Size);
        }

        [[nodiscard]] size_t GetPendingCount() const
        {
            std::lock_guard Lock(Mutex);

            return Packets.size();
        }

    private:
        FInMemoryMessageTransport* Peer = nullptr;

        mutable std::mutex Mutex;
        std::deque<std::vector<uint8_t>> Packets;
    };
}
