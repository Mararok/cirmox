// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <utility>

#include <Cirmox/Messaging/Internal/PendingRequests.h>
#include <Cirmox/Messaging/LocalMessageEndpoint.h>
#include <Cirmox/Messaging/MessageBus.h>

namespace Cirmox
{
    FMessageBusBase::FMessageBusBase(FMessageEnvelopeFactory& Factory, MessageId InitialMessageId) noexcept : Factory(Factory), NextMessageId(InitialMessageId)
    {
    }

    void FMessageBusBase::Initialize(TFixedVectorBase<StorageType>& InEndpoints) noexcept
    { Endpoints = &InEndpoints; }

    FResult FMessageBusBase::Register(IMessageEndpoint& Endpoint)
    {
        const auto EndpointId = Endpoint.GetId();

        if (EndpointId == MessageEndpointIds::Invalid) { return Err(EErrorCode::InvalidArgument); }
        if (HasEndpoint(EndpointId)) { return Err(EErrorCode::AlreadyExists); }
        if (!Endpoints->Add(&Endpoint)) { return Err(EErrorCode::CapacityExceeded); }

        return Ok();
    }

    FResult FMessageBusBase::Unregister(MessageEndpointId EndpointId)
    {
        if (EndpointId == MessageEndpointIds::Invalid) { return Err(EErrorCode::InvalidArgument); }

        const auto Removed = Endpoints->RemoveIf([EndpointId](const IMessageEndpoint* Endpoint) { return Endpoint->GetId() == EndpointId; });

        if (Removed == 0) { return Err(EErrorCode::NotFound); }

        return Ok();
    }

    IMessageEndpoint* FMessageBusBase::FindEndpoint(MessageEndpointId EndpointId) const noexcept
    {
        const auto* Found = std::as_const(*Endpoints).FindIf([EndpointId](const IMessageEndpoint* Endpoint) { return Endpoint->GetId() == EndpointId; });

        return Found ? *Found : nullptr;
    }

    bool FMessageBusBase::HasEndpoint(MessageEndpointId EndpointId) const noexcept
    { return FindEndpoint(EndpointId) != nullptr; }

    size_t FMessageBusBase::GetEndpointCount() const noexcept
    { return Endpoints->GetCount(); }

    size_t FMessageBusBase::GetEndpointCapacity() const noexcept
    { return Endpoints->GetCapacity(); }

    FResult FMessageBusBase::Send(const FMessageEnvelope& Envelope)
    {
        if (!Envelope.IsValid()) { return Err(EErrorCode::InvalidArgument); }

        const auto& Header = Envelope.GetHeader();

        if (!Header.IsValid()) { return Err(EErrorCode::InvalidArgument); }

        switch (Header.Kind)
        {
        case EMessageKind::Command:
        case EMessageKind::Query:
        case EMessageKind::Response:
            return RouteDirect(Envelope);

        case EMessageKind::Event:
            return RouteEvent(Envelope);

        default:
            return Err(EErrorCode::InvalidArgument);
        }
    }

    FResult FMessageBusBase::RouteDirect(const FMessageEnvelope& Envelope)
    {
        auto* Endpoint = FindEndpoint(Envelope.GetHeader().Destination);

        if (!Endpoint) { return Err(EErrorCode::NotFound); }

        return Endpoint->Receive(Envelope);
    }

    FResult FMessageBusBase::RouteEvent(const FMessageEnvelope& Envelope)
    {
        const auto& Header = Envelope.GetHeader();

        FResult Result = Ok();

        for (auto* Endpoint : *Endpoints)
        {
            if (!Endpoint->Accepts(Header.TypeId)) { continue; }

            auto ReceiveResult = Endpoint->Receive(Envelope);

            if (!ReceiveResult && Result) { Result = std::move(ReceiveResult); }
        }

        return Result;
    }

    FMessageEnvelopeHeader FMessageBusBase::MakeHeader(MessageEndpointId Source, MessageEndpointId Destination, MessageId CorrelationId) noexcept
    { return FMessageEnvelopeHeader{.Id = GenerateMessageId(), .CorrelationId = CorrelationId, .Source = Source, .Destination = Destination}; }

    TResult<FMessageEnvelopeHeader> FMessageBusBase::MakeReplyHeader(const FMessageEnvelopeHeader& Request)
    {
        if (!Request.IsValid()) { return Err(EErrorCode::InvalidArgument); }

        if (Request.Kind != EMessageKind::Command && Request.Kind != EMessageKind::Query) { return Err(EErrorCode::InvalidArgument); }

        return Ok(MakeHeader(Request.Destination, Request.Source, Request.Id));
    }

    MessageId FMessageBusBase::GenerateMessageId() noexcept
    {
        MessageId Id;

        do
        {
            Id = NextMessageId.fetch_add(1, std::memory_order_relaxed);
        } while (Id == MessageIds::Invalid);

        return Id;
    }

    TResult<MessageId> FMessageBusBase::SendRequest(const FMessageEnvelope& Envelope, MessageTypeId ResponseTypeId, MessageBindingId ResponseBindingId)
    {
        if (!Envelope.IsValid()) { return Err(EErrorCode::InvalidArgument); }

        const auto& Header = Envelope.GetHeader();

        if (!Header.IsValid()) { return Err(EErrorCode::InvalidArgument); }

        if (Header.Kind != EMessageKind::Command && Header.Kind != EMessageKind::Query) { return Err(EErrorCode::InvalidArgument); }

        auto* Endpoint = FindEndpoint(Header.Source);

        if (!Endpoint) { return Err(EErrorCode::NotFound); }

        auto* LocalEndpoint = Endpoint->AsLocalEndpoint();

        if (!LocalEndpoint) { return Err(EErrorCode::NotSupported); }

        const Internal::FPendingRequest Request{
            .RequestId = Header.Id, .ExpectedSource = Header.Destination, .ExpectedResponseTypeId = ResponseTypeId, .ResponseBindingId = ResponseBindingId};

        auto RegisterResult = LocalEndpoint->RegisterPendingRequest(Request);

        if (!RegisterResult) { return Err(RegisterResult.GetError()); }

        auto SendResult = RouteDirect(Envelope);

        if (!SendResult)
        {
            static_cast<void>(LocalEndpoint->RemovePendingRequest(Header.Id));

            return Err(SendResult.GetError());
        }

        return Ok(Header.Id);
    }
}
