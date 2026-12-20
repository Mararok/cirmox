// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Messaging/MessagingTypes.h>
#include <mutex>

#include "Cirmox/Container/FixedStorage.h"
#include "Cirmox/Container/FixedVector.h"
#include "Cirmox/Messaging/MessageEnvelope.h"
#include "Cirmox/Messaging/MessagingConfig.h"
#include "Cirmox/Util/Result.h"

namespace Cirmox::Internal
{
    struct FPendingRequest
    {
        MessageId RequestId = MessageIds::Invalid;
        MessageEndpointId ExpectedSource = MessageEndpointIds::Invalid;
        MessageTypeId ExpectedResponseTypeId = MessageTypeIds::Invalid;
        MessageBindingId ResponseBindingId = MessageBindingIds::Invalid;

        [[nodiscard]] bool IsValid() const noexcept
        {
            return RequestId != MessageIds::Invalid && ExpectedSource != MessageEndpointIds::Invalid && ExpectedResponseTypeId != MessageTypeIds::Invalid &&
                ResponseBindingId != MessageBindingIds::Invalid;
        }
    };

    class FPendingRequestsBase
    {
    public:
        using StorageType = FPendingRequest;

        FPendingRequestsBase(const FPendingRequestsBase&) = delete;
        FPendingRequestsBase(FPendingRequestsBase&&) = delete;

        FPendingRequestsBase& operator=(const FPendingRequestsBase&) = delete;
        FPendingRequestsBase& operator=(FPendingRequestsBase&&) = delete;

        [[nodiscard]] FResult Add(const FPendingRequest& Request);

        [[nodiscard]] TResult<FPendingRequest> Resolve(const FMessageEnvelopeHeader& Header);

        [[nodiscard]] bool Remove(MessageId RequestId);

        [[nodiscard]] size_t RemoveByBinding(MessageBindingId BindingId);

        [[nodiscard]] bool Contains(MessageId RequestId) const;

        [[nodiscard]] size_t GetCount() const;

        [[nodiscard]] size_t GetCapacity() const noexcept;

        void Clear();

    protected:
        FPendingRequestsBase() = default;
        ~FPendingRequestsBase() = default;

        void Initialize(TFixedVectorBase<FPendingRequest>& InRequests) noexcept;

    private:
        [[nodiscard]] const FPendingRequest* FindInternal(MessageId RequestId) const;

        void RemoveInternal(const FPendingRequest* Request);

        mutable std::mutex Mutex;

        TFixedVectorBase<StorageType>* Requests = nullptr;
    };

    template <size_t Capacity = Config::MessagingDefaultMaxPendingRequests>
    using TPendingRequests = TFixedStorage<FPendingRequestsBase, Capacity>;
}
