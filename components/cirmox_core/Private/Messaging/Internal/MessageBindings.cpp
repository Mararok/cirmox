// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Messaging/Internal/MessageBindings.h>


namespace Cirmox::Internal
{
    TResult<MessageBindingId> FMessageBindingsBase::Add(FMessageBinding Binding)
    {
        if (!Binding.IsValid()) { return Err(EErrorCode::InvalidArgument); }

        switch (Binding.Kind)
        {
        case EMessageKind::Command:
        case EMessageKind::Query:
            {
                if (Contains(Binding.TypeId)) { return Err(EErrorCode::AlreadyExists); }

                break;
            }

        case EMessageKind::Event:
        case EMessageKind::Response:
            {
                const bool AlreadyBound = Bindings->ContainsIf(
                    [&Binding](const FMessageBinding& Existing)
                    { return Existing.TypeId == Binding.TypeId && Existing.Context == Binding.Context && Existing.Invoke == Binding.Invoke; });

                if (AlreadyBound) { return Err(EErrorCode::AlreadyExists); }

                break;
            }

        default:
            return Err(EErrorCode::InvalidArgument);
        }

        if (Bindings->IsFull()) { return Err(EErrorCode::CapacityExceeded); }

        Binding.Id = GenerateBindingId();

        if (!Bindings->Add(Binding)) { return Err(EErrorCode::CapacityExceeded); }

        return Ok(Binding.Id);
    }

    bool FMessageBindingsBase::Remove(MessageBindingId BindingId)
    {
        return Bindings->RemoveIf([BindingId](const FMessageBinding& Binding) { return Binding.Id == BindingId; }) != 0;
    }

    bool FMessageBindingsBase::Remove(const FMessageBinding& Binding)
    {
        return Bindings->RemoveIf([&Binding](const FMessageBinding& Existing) { return Existing.Matches(Binding); }) != 0;
    }

    size_t FMessageBindingsBase::RemoveAll(MessageTypeId TypeId)
    {
        return Bindings->RemoveIf([TypeId](const FMessageBinding& Binding) { return Binding.TypeId == TypeId; });
    }

    const FMessageBinding* FMessageBindingsBase::Find(MessageBindingId BindingId) const noexcept
    {
        return Bindings->FindIf([BindingId](const FMessageBinding& Binding) { return Binding.Id == BindingId; });
    }

    bool FMessageBindingsBase::Contains(MessageTypeId TypeId) const noexcept
    {
        return Bindings->ContainsIf([TypeId](const FMessageBinding& Binding) { return Binding.TypeId == TypeId; });
    }

    bool FMessageBindingsBase::Contains(const FMessageBinding& Binding) const noexcept
    {
        return Bindings->ContainsIf([Binding](const FMessageBinding& Existing) { return Existing.Matches(Binding); });
    }

    size_t FMessageBindingsBase::GetCount() const noexcept
    { return Bindings->GetCount(); }

    void FMessageBindingsBase::Clear()
    { Bindings->Clear(); }

    size_t FMessageBindingsBase::GetCount(MessageTypeId TypeId) const noexcept
    {
        return Bindings->CountIf([TypeId](const FMessageBinding& Binding) { return Binding.TypeId == TypeId; });
    }

    size_t FMessageBindingsBase::GetCapacity() const noexcept
    { return Bindings->GetCapacity(); }

    void FMessageBindingsBase::Initialize(TFixedVectorBase<FMessageBinding>& InBindings) noexcept
    { Bindings = &InBindings; }

    MessageBindingId FMessageBindingsBase::GenerateBindingId() noexcept
    {
        MessageBindingId BindingId;

        do
        {
            BindingId = NextBindingId++;
        } while (BindingId == MessageBindingIds::Invalid || Find(BindingId) != nullptr);

        return BindingId;
    }
}
