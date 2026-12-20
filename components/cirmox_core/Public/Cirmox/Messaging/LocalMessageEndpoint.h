// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Concurrency/Executor.h>

#include <Cirmox/Messaging/MessageEndpoint.h>
#include <Cirmox/Messaging/MessageHandler.h>
#include <Cirmox/Messaging/MessagingConfig.h>
#include <Cirmox/Messaging/MessagingTypes.h>

#include <Cirmox/Messaging/Internal/MessageBindings.h>
#include <Cirmox/Messaging/Internal/PendingRequests.h>

namespace Cirmox
{
    class FMessageBusBase;

    class FLocalMessageEndpointBase : public IMessageEndpoint
    {
    public:
        FLocalMessageEndpointBase(const FLocalMessageEndpointBase&) = delete;
        FLocalMessageEndpointBase(FLocalMessageEndpointBase&&) = delete;

        FLocalMessageEndpointBase& operator=(const FLocalMessageEndpointBase&) = delete;
        FLocalMessageEndpointBase& operator=(FLocalMessageEndpointBase&&) = delete;

        ~FLocalMessageEndpointBase() override = default;

        // Endpoint

        [[nodiscard]] bool Accepts(MessageTypeId TypeId) const noexcept override;
        [[nodiscard]] FResult Receive(const FMessageEnvelope& Envelope) override;

        [[nodiscard]] FLocalMessageEndpointBase* AsLocalEndpoint() noexcept final { return this; }

        // Bindings

        [[nodiscard]] size_t GetBindingCount() const noexcept;
        [[nodiscard]] size_t GetBindingCount(MessageTypeId TypeId) const noexcept;
        [[nodiscard]] bool HasBinding(MessageTypeId TypeId) const noexcept;

        template <CValidMessage T>
        [[nodiscard]] bool HasBinding() const noexcept
        { return HasBinding(MessageTypeIdOf<T>); }

        template <CIncomingMessage T, CMessageHandler<T> THandler>
        [[nodiscard]] FResult Bind(THandler& Handler)
        { return AddBinding(Internal::MakeBinding<T>(Handler)); }

        template <CIncomingMessage T, auto Method, CMessageMethod<T, Method> TObject>
        [[nodiscard]] FResult Bind(TObject& Object)
        { return AddBinding(Internal::MakeBinding<T, Method>(Object)); }

        template <CIncomingMessage T, CMessageHandler<T> THandler>
        [[nodiscard]] FResult Unbind(THandler& Handler)
        { return RemoveBinding(Internal::MakeBinding<T>(Handler)); }

        template <CIncomingMessage T, auto Method, CMessageMethod<T, Method> TObject>
        [[nodiscard]] FResult Unbind(TObject& Object)
        { return RemoveBinding(Internal::MakeBinding<T, Method>(Object)); }

        size_t UnbindAll(MessageTypeId TypeId);

        template <CValidMessage T>
        size_t UnbindAll()
        { return UnbindAll(MessageTypeIdOf<T>); }

        void ClearBindings();

        // Response bindings

        template <CResponse T, CMessageHandler<T> THandler>
        [[nodiscard]] TResult<TResponseBinding<T>> BindResponse(THandler& Handler)
        { return AddResponseBinding<T>(Internal::MakeBinding<T>(Handler)); }

        template <CResponse T, auto Method, CMessageMethod<T, Method> TObject>
        [[nodiscard]] TResult<TResponseBinding<T>> BindResponse(TObject& Object)
        { return AddResponseBinding<T>(Internal::MakeBinding<T, Method>(Object)); }

        template <CResponse T>
        [[nodiscard]] FResult UnbindResponse(TResponseBinding<T> Binding)
        {
            if (!Binding.IsValid() || Binding.EndpointId != GetId()) { return Err(EErrorCode::InvalidArgument); }

            return RemoveResponseBinding(Binding.Id, MessageTypeIdOf<T>);
        }

        // Pending requests

        [[nodiscard]] FResult CancelRequest(MessageId RequestId);
        [[nodiscard]] size_t GetPendingRequestCount() const;
        [[nodiscard]] size_t GetPendingRequestCapacity() const noexcept;

    protected:
        explicit FLocalMessageEndpointBase(MessageEndpointId Id, IExecutor& Executor) noexcept;

        void Initialize(Internal::FMessageBindingsBase& InBindings, Internal::FPendingRequestsBase& InPendingRequests) noexcept;

    private:
        friend class FMessageBusBase;

        [[nodiscard]] FResult AddBinding(const Internal::FMessageBinding& Binding);
        [[nodiscard]] FResult RemoveBinding(const Internal::FMessageBinding& Binding);

        template <CResponse T>
        [[nodiscard]] TResult<TResponseBinding<T>> AddResponseBinding(const Internal::FMessageBinding& Binding)
        {
            auto Result = Bindings->Add(Binding);

            if (!Result) { return Err(Result.GetError()); }

            return Ok(TResponseBinding<T>{.EndpointId = GetId(), .Id = Result.GetValue()});
        }

        [[nodiscard]] FResult RemoveResponseBinding(MessageBindingId BindingId, MessageTypeId TypeId);

        [[nodiscard]] FResult RegisterPendingRequest(const Internal::FPendingRequest& Request);
        [[nodiscard]] bool RemovePendingRequest(MessageId RequestId);

        [[nodiscard]] TResult<size_t> Dispatch(const FMessageEnvelope& Envelope);
        [[nodiscard]] TResult<size_t> DispatchResponse(const FMessageEnvelope& Envelope);

        IExecutor& Executor;

        Internal::FMessageBindingsBase* Bindings = nullptr;
        Internal::FPendingRequestsBase* PendingRequests = nullptr;
    };

    template <size_t MaxBindings = Config::MessagingDefaultMaxBindings, size_t MaxPendingRequests = Config::MessagingDefaultMaxPendingRequests>
    class TLocalMessageEndpoint final : public FLocalMessageEndpointBase
    {
    public:
        TLocalMessageEndpoint(MessageEndpointId Id, IExecutor& Executor) : FLocalMessageEndpointBase(Id, Executor)
        { Initialize(BindingStorage, PendingRequestStorage); }

    private:
        Internal::TMessageBindings<MaxBindings> BindingStorage;
        Internal::TPendingRequests<MaxPendingRequests> PendingRequestStorage;
    };

    using FLocalMessageEndpoint = TLocalMessageEndpoint<>;
}
