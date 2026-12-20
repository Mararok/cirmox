// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Messaging/MessageEnvelope.h>
#include <Cirmox/Messaging/MessagingTypes.h>

namespace Cirmox
{
    class FLocalMessageEndpointBase;

    class IMessageEndpoint
    {
    public:
        virtual ~IMessageEndpoint() = default;

        [[nodiscard]] MessageEndpointId GetId() const noexcept { return Id; }

        [[nodiscard]] virtual bool Accepts(MessageTypeId TypeId) const noexcept = 0;

        [[nodiscard]] virtual FResult Receive(const FMessageEnvelope& Envelope) = 0;

        [[nodiscard]] virtual FLocalMessageEndpointBase* AsLocalEndpoint() noexcept { return nullptr; }

    protected:
        explicit IMessageEndpoint(const MessageEndpointId Id) noexcept : Id(Id) {}

    private:
        const MessageEndpointId Id;
    };
}
