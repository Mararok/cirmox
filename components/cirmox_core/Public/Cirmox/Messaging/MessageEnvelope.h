// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <atomic>
#include <concepts>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

#include <Cirmox/Memory/UniqueData.h>
#include <Cirmox/Util/DataObject.h>
#include "Cirmox/Memory/Allocator.h"
#include "Cirmox/Util/Result.h"

#include "MessagingTypes.h"


namespace Cirmox
{
    struct FMessageEnvelopeHeader
    {
        MessageId Id = MessageIds::Invalid;
        MessageId CorrelationId = MessageIds::Invalid;

        MessageTypeId TypeId = MessageTypeIds::Invalid;

        MessageEndpointId Source = MessageEndpointIds::Invalid;
        MessageEndpointId Destination = MessageEndpointIds::Invalid;

        EMessageKind Kind = EMessageKind::Invalid;

        bool IsValid() const
        {
            if (Id == MessageIds::Invalid || TypeId == MessageTypeIds::Invalid) { return false; }

            switch (Kind)
            {
            case EMessageKind::Command:
            case EMessageKind::Query:
                return Destination != MessageEndpointIds::Invalid && CorrelationId == MessageIds::Invalid;

            case EMessageKind::Event:
                return Destination == MessageEndpointIds::Invalid && CorrelationId == MessageIds::Invalid;

            case EMessageKind::Response:
                return Destination != MessageEndpointIds::Invalid && CorrelationId != MessageIds::Invalid && Source != MessageEndpointIds::Invalid;

            default:
                return false;
            }
        }

        TResult<void> CheckDestinationMatches(MessageEndpointId EndpointId) const noexcept
        {
            if (Destination == EndpointId && Kind != EMessageKind::Event) { return Ok(); }

            if (Kind == EMessageKind::Event && Destination == MessageEndpointIds::Invalid) { return Ok(); }

            return Err(EErrorCode::InvalidArgument);
        }
    };

    struct FMessageEnvelopeStorage
    {
        std::atomic<uint32_t> RefCount{1};

        FMessageEnvelopeHeader Header;

        const void* Payload = nullptr;

        void (*Destroy)(FMessageEnvelopeStorage*) noexcept = nullptr;
    };

    struct FOwnedMessageEnvelopeStorage final : FMessageEnvelopeStorage
    {
        IAllocator& Allocator;
        FUniqueData Data;

        FOwnedMessageEnvelopeStorage(IAllocator& Allocator, const FMessageEnvelopeHeader& Header, FUniqueData&& Data) :
            Allocator(Allocator), Data(std::move(Data))
        {
            this->Header = Header;
            this->Payload = this->Data.Get();

            this->Destroy = [](FMessageEnvelopeStorage* Storage) noexcept
            {
                auto* Self = static_cast<FOwnedMessageEnvelopeStorage*>(Storage);
                auto& Allocator = Self->Allocator;

                std::destroy_at(Self);
                Allocator.Deallocate(Self);
            };
        }
    };

    template <CMessage T>
    struct TMessageEnvelopeStorage final : FMessageEnvelopeStorage
    {
        IAllocator& Allocator;
        T Data;

        template <typename... TArgs>
        TMessageEnvelopeStorage(IAllocator& Allocator, const FMessageEnvelopeHeader& Header, TArgs&&... Args) :
            Allocator(Allocator), Data(std::forward<TArgs>(Args)...)
        {
            this->Header = Header;
            this->Payload = std::addressof(Data);

            this->Destroy = [](FMessageEnvelopeStorage* Storage) noexcept
            {
                auto* Typed = static_cast<TMessageEnvelopeStorage*>(Storage);
                auto& Allocator = Typed->Allocator;

                std::destroy_at(Typed);

                Allocator.Deallocate(Typed);
            };
        }
    };

    class FMessageEnvelopeFactory;

    class FMessageEnvelope
    {
    public:
        FMessageEnvelope() noexcept = default;

        ~FMessageEnvelope() { Reset(); }

        FMessageEnvelope(const FMessageEnvelope& Other) noexcept : Storage(Other.Storage) { Retain(); }

        FMessageEnvelope(FMessageEnvelope&& Other) noexcept : Storage(std::exchange(Other.Storage, nullptr)) {}

        FMessageEnvelope& operator=(const FMessageEnvelope& Other) noexcept
        {
            if (this != &Other)
            {
                FMessageEnvelope Copy(Other);
                std::swap(Storage, Copy.Storage);
            }

            return *this;
        }

        FMessageEnvelope& operator=(FMessageEnvelope&& Other) noexcept
        {
            if (this != &Other)
            {
                Reset();
                Storage = std::exchange(Other.Storage, nullptr);
            }

            return *this;
        }

        [[nodiscard]] bool IsValid() const noexcept { return Storage != nullptr; }

        [[nodiscard]] explicit operator bool() const noexcept { return IsValid(); }

        [[nodiscard]] const FMessageEnvelopeHeader& GetHeader() const noexcept { return Storage->Header; }

        [[nodiscard]] const void* GetPayload() const noexcept { return Storage ? Storage->Payload : nullptr; }

        template <CMessage T>
        [[nodiscard]] bool Is() const noexcept
        { return Storage && Storage->Header.TypeId == MessageTypeIdOf<T>; }

        template <CMessage T>
        [[nodiscard]] const T* GetPayload() const noexcept
        { return Is<T>() ? static_cast<const T*>(Storage->Payload) : nullptr; }

        [[nodiscard]] uint32_t GetReferenceCount() const noexcept { return Storage ? Storage->RefCount.load(std::memory_order_relaxed) : 0; }

        void Reset() noexcept
        {
            auto* Previous = std::exchange(Storage, nullptr);

            if (Previous && Previous->RefCount.fetch_sub(1, std::memory_order_acq_rel) == 1) { Previous->Destroy(Previous); }
        }

    private:
        friend class FMessageEnvelopeFactory;

        explicit FMessageEnvelope(FMessageEnvelopeStorage* Storage) noexcept : Storage(Storage) {}

        void Retain() noexcept
        {
            if (Storage) { Storage->RefCount.fetch_add(1, std::memory_order_relaxed); }
        }

        FMessageEnvelopeStorage* Storage = nullptr;
    };


    class FMessageEnvelopeFactory
    {
    public:
        explicit FMessageEnvelopeFactory(IAllocator& Allocator) noexcept : Allocator(Allocator) {}

        template <typename T>
            requires CValidMessage<std::remove_cvref_t<T>> && std::is_nothrow_constructible_v<std::remove_cvref_t<T>, T&&>
        [[nodiscard]] TResult<FMessageEnvelope> Create(FMessageEnvelopeHeader Header, T&& Data)
        {
            using MessageType = std::remove_cvref_t<T>;
            using StorageType = TMessageEnvelopeStorage<MessageType>;

            Header.TypeId = MessageTypeIdOf<MessageType>;
            Header.Kind = MessageKindOf<MessageType>;

            auto* Memory = Allocator.Allocate(sizeof(StorageType), alignof(StorageType));
            if (!Memory) { return Err(EErrorCode::OutOfMemory); }

            auto* Storage = std::construct_at(static_cast<StorageType*>(Memory), Allocator, Header, std::forward<T>(Data));

            return Ok(FMessageEnvelope(Storage));
        }

        [[nodiscard]] TResult<FMessageEnvelope> Create(FMessageEnvelopeHeader Header, FUniqueData&& Payload);

    private:
        IAllocator& Allocator;
    };


}
