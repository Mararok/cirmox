// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Messaging/MessageEnvelope.h>

using namespace Cirmox;

TResult<FMessageEnvelope> FMessageEnvelopeFactory::Create(FMessageEnvelopeHeader Header, FUniqueData&& Payload)
{
    using StorageType = FOwnedMessageEnvelopeStorage;

    if (!Header.IsValid()) { return Err(EErrorCode::InvalidArgument); }
    if (!Payload.Get()) { return Err(EErrorCode::InvalidArgument); }

    auto* Memory = Allocator.Allocate(sizeof(StorageType), alignof(StorageType));

    if (!Memory) { return Err(EErrorCode::OutOfMemory); }

    auto* Storage = std::construct_at(static_cast<StorageType*>(Memory), Allocator, Header, std::move(Payload));

    return Ok(FMessageEnvelope(Storage));
}
