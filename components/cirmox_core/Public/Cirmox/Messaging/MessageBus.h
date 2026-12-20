// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <atomic>
#include <cstddef>

#include <Cirmox/Container/FixedStorage.h>

#include <Cirmox/Messaging/MessageEndpoint.h>
#include <Cirmox/Messaging/MessageEnvelope.h>
#include <Cirmox/Messaging/MessagingConfig.h>
#include <Cirmox/Messaging/MessagingTypes.h>

namespace Cirmox
{
    class FMessageBusBase
    {
    public:
        using StorageType = IMessageEndpoint*;

        FMessageBusBase(const FMessageBusBase&) = delete;
        FMessageBusBase(FMessageBusBase&&) = delete;

        FMessageBusBase& operator=(const FMessageBusBase&) = delete;
        FMessageBusBase& operator=(FMessageBusBase&&) = delete;

        // Endpoints

        [[nodiscard]] FResult Register(IMessageEndpoint& Endpoint);
        [[nodiscard]] FResult Unregister(MessageEndpointId EndpointId);

        [[nodiscard]] IMessageEndpoint* FindEndpoint(MessageEndpointId EndpointId) const noexcept;
        [[nodiscard]] bool HasEndpoint(MessageEndpointId EndpointId) const noexcept;

        [[nodiscard]] size_t GetEndpointCount() const noexcept;
        [[nodiscard]] size_t GetEndpointCapacity() const noexcept;

        // Messaging

        [[nodiscard]] FResult Send(const FMessageEnvelope& Envelope);

        template <COneWayCommand T>
        [[nodiscard]] FResult Send(MessageEndpointId Source, MessageEndpointId Destination, const T& Message)
        { return SendMessage(MakeHeader(Source, Destination), Message); }

        template <CEvent T>
        [[nodiscard]] FResult Send(MessageEndpointId Source, const T& Message)
        { return SendMessage(MakeHeader(Source, MessageEndpointIds::Invalid), Message); }

        template <CRequest T>
        [[nodiscard]] TResult<MessageId> Send(MessageEndpointId Source, MessageEndpointId Destination, const T& Message,
                                              TResponseBinding<MessageResponseTypeOf<T>> ResponseBinding)
        {
            if (!ResponseBinding.IsValid() || ResponseBinding.EndpointId != Source) { return Err(EErrorCode::InvalidArgument); }

            auto Envelope = Factory.Create(MakeHeader(Source, Destination), Message);

            if (!Envelope) { return Err(Envelope.GetError()); }

            return SendRequest(Envelope.GetValue(), MessageTypeIdOf<MessageResponseTypeOf<T>>, ResponseBinding.Id);
        }

        template <CResponse T>
        [[nodiscard]] FResult Reply(const FMessageEnvelopeHeader& Request, const T& Message)
        {
            auto Header = MakeReplyHeader(Request);

            if (!Header) { return Err(Header.GetError()); }

            return SendMessage(Header.GetValue(), Message);
        }

    protected:
        explicit FMessageBusBase(FMessageEnvelopeFactory& Factory, MessageId InitialMessageId = 1) noexcept;

        ~FMessageBusBase() = default;

        void Initialize(TFixedVectorBase<StorageType>& InEndpoints) noexcept;

    private:
        // Routing

        [[nodiscard]] FResult RouteDirect(const FMessageEnvelope& Envelope);
        [[nodiscard]] FResult RouteEvent(const FMessageEnvelope& Envelope);

        // Message headers

        [[nodiscard]] FMessageEnvelopeHeader MakeHeader(MessageEndpointId Source, MessageEndpointId Destination,
                                                        MessageId CorrelationId = MessageIds::Invalid) noexcept;

        [[nodiscard]] TResult<FMessageEnvelopeHeader> MakeReplyHeader(const FMessageEnvelopeHeader& Request);

        [[nodiscard]] MessageId GenerateMessageId() noexcept;

        // Sending

        template <CValidMessage T>
        [[nodiscard]] FResult SendMessage(const FMessageEnvelopeHeader& Header, const T& Message)
        {
            auto Envelope = Factory.Create(Header, Message);

            if (!Envelope) { return Err(Envelope.GetError()); }

            return Send(Envelope.GetValue());
        }

        [[nodiscard]] TResult<MessageId> SendRequest(const FMessageEnvelope& Envelope, MessageTypeId ResponseTypeId, MessageBindingId ResponseBindingId);

        // Properties

        FMessageEnvelopeFactory& Factory;

        TFixedVectorBase<StorageType>* Endpoints = nullptr;

        std::atomic<MessageId> NextMessageId;
    };

    template <size_t Capacity = Config::MessagingDefaultMaxEndpoints>
    using TMessageBus = TFixedStorage<FMessageBusBase, Capacity>;

    using FMessageBus = TMessageBus<>;
}
