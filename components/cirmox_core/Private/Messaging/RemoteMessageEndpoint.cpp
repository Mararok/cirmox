// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Messaging/RemoteMessageEndpoint.h>
#include <Cirmox/Messaging/Transport/MessageConnection.h>

namespace Cirmox
{
    FRemoteMessageEndpoint::FRemoteMessageEndpoint(MessageEndpointId Id, FMessageConnectionBase& Connection) noexcept :
        IMessageEndpoint(Id), Connection(Connection)
    {
    }

    bool FRemoteMessageEndpoint::Accepts(MessageTypeId) const noexcept
    { return false; }

    FResult FRemoteMessageEndpoint::Receive(const FMessageEnvelope& Envelope)
    { return Connection.Send(Envelope); }
}
