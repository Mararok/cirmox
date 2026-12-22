// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Time/ClockService.h>

#include <memory>

namespace Cirmox
{
    void FClockServiceBase::Initialize(TFixedVectorBase<StorageType>& InClocks) noexcept
    { Clocks = std::addressof(InClocks); }

    FResult FClockServiceBase::Register(IClock& Clock)
    {
        const auto Id = Clock.GetId();

        if (Id == ClockIds::Invalid) { return Err(EErrorCode::InvalidArgument, "Invalid clock ID"); }

        if (Contains(Id)) { return Err(EErrorCode::AlreadyExists, "Clock already registered"); }

        if (!Clocks->Add(std::addressof(Clock))) { return Err(EErrorCode::CapacityExceeded, "Clock service capacity exceeded"); }

        return Ok();
    }

    bool FClockServiceBase::Unregister(ClockId Id)
    {
        const auto RemovedCount = Clocks->RemoveIf([Id](const IClock* Clock) { return Clock->GetId() == Id; });

        if (RemovedCount == 0) { return false; }

        if (PrimaryClockId == Id) { PrimaryClockId = ClockIds::Invalid; }

        return true;
    }

    IClock* FClockServiceBase::Find(ClockId Id) const noexcept
    {
        const auto* Entry = Clocks->FindIf([Id](const IClock* Clock) { return Clock->GetId() == Id; });

        return Entry ? *Entry : nullptr;
    }

    bool FClockServiceBase::Contains(ClockId Id) const noexcept
    { return Find(Id) != nullptr; }

    size_t FClockServiceBase::GetCount() const noexcept
    { return Clocks->GetCount(); }

    size_t FClockServiceBase::GetCapacity() const noexcept
    { return Clocks->GetCapacity(); }

    FResult FClockServiceBase::SetPrimaryClock(ClockId Id)
    {
        if (!Contains(Id)) { return Err(EErrorCode::NotFound, "Clock not registered"); }

        PrimaryClockId = Id;

        return Ok();
    }

    ClockId FClockServiceBase::GetPrimaryClockId() const noexcept
    { return PrimaryClockId; }

    IClock* FClockServiceBase::GetPrimaryClock() const noexcept
    { return Find(PrimaryClockId); }

    TResult<FDateTime> FClockServiceBase::Now() const
    {
        const auto* Clock = GetPrimaryClock();

        if (!Clock) { return Err(EErrorCode::InvalidState, "Primary clock is not available"); }

        return Clock->Now();
    }

    TResult<FDateTime> FClockServiceBase::Now(ClockId Id) const
    {
        const auto* Clock = Find(Id);

        if (!Clock) { return Err(EErrorCode::NotFound, "Clock not found"); }

        return Clock->Now();
    }

    FResult FClockServiceBase::SetTime(const FDateTime& Time)
    {
        auto* Clock = GetPrimaryClock();

        if (!Clock) { return Err(EErrorCode::InvalidState, "Primary clock is not available"); }

        return Clock->SetTime(Time);
    }

    FResult FClockServiceBase::SetTime(ClockId Id, const FDateTime& Time)
    {
        auto* Clock = Find(Id);

        if (!Clock) { return Err(EErrorCode::NotFound, "Clock not found"); }

        return Clock->SetTime(Time);
    }

    FResult FClockServiceBase::SetTimeAll(const FDateTime& Time)
    {
        FResult Result = Ok();

        for (auto* Clock : *Clocks)
        {
            const auto ClockResult = Clock->SetTime(Time);

            if (ClockResult.IsError() && Result.IsSuccess()) { Result = Err(ClockResult.GetError()); }
        }

        return Result;
    }

    FResult FClockServiceBase::Synchronize(ClockId Source, ClockId Destination)
    {
        auto* SourceClock = Find(Source);
        auto* DestinationClock = Find(Destination);

        if (!SourceClock || !DestinationClock) { return Err(EErrorCode::NotFound, "Clock not registered"); }

        if (SourceClock == DestinationClock) { return Ok(); }

        const auto Result = SourceClock->Now();

        if (Result.IsError()) { return Err(Result.GetError()); }

        return DestinationClock->SetTime((*Result));
    }

    void FClockServiceBase::Clear()
    {
        Clocks->Clear();

        PrimaryClockId = ClockIds::Invalid;
    }
}
