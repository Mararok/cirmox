// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>

#include <Cirmox/Container/FixedStorage.h>
#include <Cirmox/Container/FixedVector.h>
#include <Cirmox/Time/Clock.h>
#include <Cirmox/Time/ClockConfig.h>
#include <Cirmox/Util/Result.h>

namespace Cirmox
{
    class FClockServiceBase
    {
    public:
        using StorageType = IClock*;

        FClockServiceBase(const FClockServiceBase&) = delete;
        FClockServiceBase(FClockServiceBase&&) = delete;

        FClockServiceBase& operator=(const FClockServiceBase&) = delete;
        FClockServiceBase& operator=(FClockServiceBase&&) = delete;

        // --- Clock Registry ---
        [[nodiscard]] FResult Register(IClock& Clock);

        [[nodiscard]] bool Unregister(ClockId Id);

        [[nodiscard]] IClock* Find(ClockId Id) const noexcept;

        [[nodiscard]] bool Contains(ClockId Id) const noexcept;

        [[nodiscard]] size_t GetCount() const noexcept;

        [[nodiscard]] size_t GetCapacity() const noexcept;

        [[nodiscard]] FResult SetPrimaryClock(ClockId Id);

        [[nodiscard]] ClockId GetPrimaryClockId() const noexcept;

        [[nodiscard]] IClock* GetPrimaryClock() const noexcept;

        [[nodiscard]] FResult Synchronize(ClockId Source, ClockId Destination);

        void Clear();

        // -- Time methods ---

        [[nodiscard]] TResult<FDateTime> Now() const;

        [[nodiscard]] TResult<FDateTime> Now(ClockId Id) const;

        [[nodiscard]] FResult SetTime(const FDateTime& Time);

        [[nodiscard]] FResult SetTime(ClockId Id, const FDateTime& Time);

        [[nodiscard]] FResult SetTimeAll(const FDateTime& Time);

    protected:
        FClockServiceBase() = default;
        ~FClockServiceBase() = default;

        void Initialize(TFixedVectorBase<StorageType>& InClocks) noexcept;

    private:
        TFixedVectorBase<StorageType>* Clocks = nullptr;

        ClockId PrimaryClockId = ClockIds::Invalid;
    };

    template <size_t Capacity = Config::ClockDefaultMaxClocks>
    using TClockService = TFixedStorage<FClockServiceBase, Capacity>;

    using FClockService = TClockService<>;
}
