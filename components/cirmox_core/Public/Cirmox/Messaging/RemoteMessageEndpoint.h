// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Messaging/MessageEndpoint.h>

namespace Cirmox
{
    class FMessageConnectionBase;

    class FRemoteMessageEndpoint final : public IMessageEndpoint
    {
    public:
        FRemoteMessageEndpoint(MessageEndpointId Id, FMessageConnectionBase& Connection) noexcept;

        [[nodiscard]] bool Accepts(MessageTypeId TypeId) const noexcept override;
        [[nodiscard]] FResult Receive(const FMessageEnvelope& Envelope) override;

    private:
        FMessageConnectionBase& Connection;
    };
}
