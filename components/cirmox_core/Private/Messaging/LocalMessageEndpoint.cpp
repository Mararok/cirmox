// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Messaging/LocalMessageEndpoint.h>

namespace Cirmox
{
    FLocalMessageEndpointBase::FLocalMessageEndpointBase(const MessageEndpointId Id, IExecutor& Executor) noexcept : IMessageEndpoint(Id), Executor(Executor) {}

    void FLocalMessageEndpointBase::Initialize(Internal::FMessageBindingsBase& InBindings, Internal::FPendingRequestsBase& InPendingRequests) noexcept
    {
        Bindings = &InBindings;
        PendingRequests = &InPendingRequests;
    }

    bool FLocalMessageEndpointBase::Accepts(MessageTypeId TypeId) const noexcept
    { return HasBinding(TypeId); }

    FResult FLocalMessageEndpointBase::Receive(const FMessageEnvelope& Envelope)
    {
        if (!Envelope) { return Err(EErrorCode::InvalidArgument); }

        const auto& Header = Envelope.GetHeader();

        if (auto R = Header.CheckDestinationMatches(GetId()); !R) { return R; }

        if (!Accepts(Header.TypeId)) { return Err(EErrorCode::NotFound); }

        return Executor.Submit([this, Envelope]() { static_cast<void>(Dispatch(Envelope)); });
    }

    FResult FLocalMessageEndpointBase::AddBinding(const Internal::FMessageBinding& Binding)
    {
        const auto& R = Bindings->Add(Binding);

        if (!R) { return Err(R.GetError()); }
        return Ok();
    }

    FResult FLocalMessageEndpointBase::RemoveBinding(const Internal::FMessageBinding& Binding)
    {
        if (!Bindings->Remove(Binding)) { return Err(EErrorCode::NotFound); }
        return Ok();
    }

    bool FLocalMessageEndpointBase::HasBinding(MessageTypeId TypeId) const noexcept
    { return Bindings->Contains(TypeId); }

    size_t FLocalMessageEndpointBase::GetBindingCount() const noexcept
    { return Bindings->GetCount(); }

    size_t FLocalMessageEndpointBase::GetBindingCount(MessageTypeId TypeId) const noexcept
    { return Bindings->GetCount(TypeId); }

    size_t FLocalMessageEndpointBase::UnbindAll(MessageTypeId TypeId)
    {
        for (const auto& Binding : *Bindings)
        {
            if (Binding.TypeId == TypeId && Binding.Kind == EMessageKind::Response) { static_cast<void>(PendingRequests->RemoveByBinding(Binding.Id)); }
        }

        return Bindings->RemoveAll(TypeId);
    }

    void FLocalMessageEndpointBase::ClearBindings()
    {
        PendingRequests->Clear();
        Bindings->Clear();
    }

    TResult<size_t> FLocalMessageEndpointBase::Dispatch(const FMessageEnvelope& Envelope)
    {
        const auto& Header = Envelope.GetHeader();

        if (Header.Kind == EMessageKind::Response) { return DispatchResponse(Envelope); }

        size_t Count = 0;

        for (const auto& Binding : *Bindings)
        {
            if (Binding.TypeId != Header.TypeId || Binding.Kind != Header.Kind) { continue; }

            Binding.Invoke(Binding.Context, Envelope);

            ++Count;
        }

        if (Count == 0) { return Err(EErrorCode::NotFound); }

        return Ok(Count);
    }

    FResult FLocalMessageEndpointBase::RemoveResponseBinding(MessageBindingId BindingId, MessageTypeId TypeId)
    {
        const auto* Binding = Bindings->Find(BindingId);

        if (!Binding) { return Err(EErrorCode::NotFound); }

        if (Binding->Kind != EMessageKind::Response || Binding->TypeId != TypeId) { return Err(EErrorCode::InvalidArgument); }

        static_cast<void>(PendingRequests->RemoveByBinding(BindingId));
        static_cast<void>(Bindings->Remove(BindingId));

        return Ok();
    }

    FResult FLocalMessageEndpointBase::RegisterPendingRequest(const Internal::FPendingRequest& Request)
    {
        if (!Request.IsValid()) { return Err(EErrorCode::InvalidArgument); }

        const auto* Binding = Bindings->Find(Request.ResponseBindingId);

        if (!Binding) { return Err(EErrorCode::NotFound); }

        if (Binding->Kind != EMessageKind::Response || Binding->TypeId != Request.ExpectedResponseTypeId) { return Err(EErrorCode::InvalidArgument); }

        return PendingRequests->Add(Request);
    }

    bool FLocalMessageEndpointBase::RemovePendingRequest(MessageId RequestId)
    { return PendingRequests->Remove(RequestId); }

    FResult FLocalMessageEndpointBase::CancelRequest(MessageId RequestId)
    {
        if (RequestId == MessageIds::Invalid) { return Err(EErrorCode::InvalidArgument); }

        if (!RemovePendingRequest(RequestId)) { return Err(EErrorCode::NotFound); }

        return Ok();
    }

    size_t FLocalMessageEndpointBase::GetPendingRequestCount() const
    { return PendingRequests->GetCount(); }

    size_t FLocalMessageEndpointBase::GetPendingRequestCapacity() const noexcept
    { return PendingRequests->GetCapacity(); }

    TResult<size_t> FLocalMessageEndpointBase::DispatchResponse(const FMessageEnvelope& Envelope)
    {
        auto Result = PendingRequests->Resolve(Envelope.GetHeader());

        if (!Result) { return Err(Result.GetError()); }

        const auto& Request = Result.GetValue();

        const auto* Binding = Bindings->Find(Request.ResponseBindingId);

        if (!Binding) { return Err(EErrorCode::NotFound); }

        if (Binding->Kind != EMessageKind::Response || Binding->TypeId != Envelope.GetHeader().TypeId) { return Err(EErrorCode::InvalidState); }

        Binding->Invoke(Binding->Context, Envelope);

        return Ok(size_t{1});
    }

}
