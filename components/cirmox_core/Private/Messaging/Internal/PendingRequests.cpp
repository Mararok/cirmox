// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0
#include <cassert>

#include <Cirmox/Messaging/Internal/PendingRequests.h>

namespace Cirmox::Internal
{
    void FPendingRequestsBase::Initialize(TFixedVectorBase<FPendingRequest>& InRequests) noexcept
    {
        assert(Requests == nullptr);

        Requests = &InRequests;
    }

    FResult FPendingRequestsBase::Add(const FPendingRequest& Request)
    {
        if (!Request.IsValid()) { return Err(EErrorCode::InvalidArgument); }

        const std::lock_guard Lock(Mutex);

        if (FindInternal(Request.RequestId)) { return Err(EErrorCode::AlreadyExists); }

        if (!Requests->Add(Request)) { return Err(EErrorCode::CapacityExceeded); }

        return Ok();
    }

    TResult<FPendingRequest> FPendingRequestsBase::Resolve(const FMessageEnvelopeHeader& Header)
    {
        if (Header.Kind != EMessageKind::Response || Header.CorrelationId == MessageIds::Invalid) { return Err(EErrorCode::InvalidArgument); }

        const std::lock_guard Lock(Mutex);

        const auto* Request = FindInternal(Header.CorrelationId);

        if (!Request) { return Err(EErrorCode::NotFound); }

        if (Request->ExpectedSource != Header.Source || Request->ExpectedResponseTypeId != Header.TypeId) { return Err(EErrorCode::InvalidArgument); }

        const FPendingRequest Resolved = *Request;

        RemoveInternal(Request);

        return Ok(Resolved);
    }

    bool FPendingRequestsBase::Remove(MessageId RequestId)
    {
        const std::lock_guard Lock(Mutex);

        const auto* Request = FindInternal(RequestId);

        if (!Request) { return false; }

        RemoveInternal(Request);

        return true;
    }

    size_t FPendingRequestsBase::RemoveByBinding(MessageBindingId BindingId)
    {
        const std::lock_guard Lock(Mutex);

        return Requests->RemoveIf([BindingId](const FPendingRequest& Request) { return Request.ResponseBindingId == BindingId; });
    }

    bool FPendingRequestsBase::Contains(MessageId RequestId) const
    {
        const std::lock_guard Lock(Mutex);

        return FindInternal(RequestId) != nullptr;
    }

    size_t FPendingRequestsBase::GetCount() const
    {
        const std::lock_guard Lock(Mutex);

        return Requests->GetCount();
    }

    size_t FPendingRequestsBase::GetCapacity() const noexcept
    { return Requests->GetCapacity(); }

    void FPendingRequestsBase::Clear()
    {
        const std::lock_guard Lock(Mutex);

        Requests->Clear();
    }

    const FPendingRequest* FPendingRequestsBase::FindInternal(MessageId RequestId) const
    {
        return std::as_const(*Requests).FindIf([RequestId](const FPendingRequest& Request) { return Request.RequestId == RequestId; });
    }

    void FPendingRequestsBase::RemoveInternal(const FPendingRequest* Request)
    {
        const auto Index = static_cast<size_t>(Request - Requests->GetData());
        static_cast<void>(Requests->RemoveAtSwap(Index));
    }
}
