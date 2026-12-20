// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstddef>

#include <Cirmox/Container/FixedVector.h>
#include <Cirmox/Messaging/MessageEnvelope.h>
#include <Cirmox/Messaging/MessagingConfig.h>
#include <Cirmox/Messaging/MessagingTypes.h>
#include <Cirmox/Util/Result.h>

#include "Cirmox/Container/FixedStorage.h"
#include "Cirmox/Messaging/MessageHandler.h"

namespace Cirmox::Internal
{
    struct FMessageBinding
    {
        using FInvoke = void (*)(void* Context, const FMessageEnvelope& Envelope);

        MessageBindingId Id = MessageBindingIds::Invalid;
        MessageTypeId TypeId = MessageTypeIds::Invalid;
        EMessageKind Kind = EMessageKind::Invalid;

        void* Context = nullptr;
        FInvoke Invoke = nullptr;

        [[nodiscard]] bool IsValid() const noexcept { return TypeId != MessageTypeIds::Invalid && Kind != EMessageKind::Invalid && Invoke != nullptr; }

        [[nodiscard]] bool Matches(const FMessageBinding& Other) const noexcept
        { return TypeId == Other.TypeId && Context == Other.Context && Invoke == Other.Invoke; }
    };

    template <CValidMessage T, CMessageHandler<T> THandler>
    [[nodiscard]] FMessageBinding MakeBinding(THandler& Handler) noexcept
    {
        return FMessageBinding{.TypeId = MessageTypeIdOf<T>,
                               .Kind = MessageKindOf<T>,
                               .Context = std::addressof(Handler),
                               .Invoke = [](void* Context, const FMessageEnvelope& Envelope)
                               {
                                   auto& Handler = *static_cast<THandler*>(Context);
                                   std::invoke(Handler, *Envelope.GetPayload<T>(), Envelope.GetHeader());
                               }};
    }

    template <CValidMessage T, auto Method, CMessageMethod<T, Method> TObject>
    [[nodiscard]] FMessageBinding MakeBinding(TObject& Object) noexcept
    {
        return FMessageBinding{.TypeId = MessageTypeIdOf<T>,
                               .Kind = MessageKindOf<T>,
                               .Context = std::addressof(Object),
                               .Invoke = [](void* Context, const FMessageEnvelope& Envelope)
                               {
                                   auto& Object = *static_cast<TObject*>(Context);
                                   std::invoke(Method, Object, *Envelope.GetPayload<T>(), Envelope.GetHeader());
                               }};
    }

    class FMessageBindingsBase
    {
    public:
        using StorageType = FMessageBinding;

        FMessageBindingsBase(const FMessageBindingsBase&) = delete;
        FMessageBindingsBase(FMessageBindingsBase&&) = delete;

        FMessageBindingsBase& operator=(const FMessageBindingsBase&) = delete;
        FMessageBindingsBase& operator=(FMessageBindingsBase&&) = delete;

        [[nodiscard]] TResult<MessageBindingId> Add(FMessageBinding Binding);

        [[nodiscard]] bool Remove(MessageBindingId BindingId);

        [[nodiscard]] bool Remove(const FMessageBinding& Binding);

        [[nodiscard]] size_t RemoveAll(MessageTypeId TypeId);

        [[nodiscard]] const FMessageBinding* Find(MessageBindingId BindingId) const noexcept;

        [[nodiscard]] bool Contains(MessageTypeId TypeId) const noexcept;

        [[nodiscard]] bool Contains(const FMessageBinding& Binding) const noexcept;

        [[nodiscard]] size_t GetCount() const noexcept;

        [[nodiscard]] size_t GetCount(MessageTypeId TypeId) const noexcept;

        [[nodiscard]] size_t GetCapacity() const noexcept;

        void Clear();

        [[nodiscard]] const FMessageBinding* begin() const noexcept { return Bindings->cbegin(); }

        [[nodiscard]] const FMessageBinding* end() const noexcept { return Bindings->cend(); }

    protected:
        FMessageBindingsBase() = default;
        ~FMessageBindingsBase() = default;

        void Initialize(TFixedVectorBase<FMessageBinding>& InBindings) noexcept;

    private:
        [[nodiscard]] MessageBindingId GenerateBindingId() noexcept;

        TFixedVectorBase<StorageType>* Bindings = nullptr;

        MessageBindingId NextBindingId = 1;
    };

    template <size_t Capacity = Config::MessagingDefaultMaxBindings>
    using TMessageBindings = TFixedStorage<FMessageBindingsBase, Capacity>;
}
