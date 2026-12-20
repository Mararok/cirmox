// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstddef>

#include <Cirmox/Container/FixedStorage.h>
#include <Cirmox/Container/FixedVector.h>
#include <Cirmox/Time/Clock.h>
#include <Cirmox/Time/ClockConfig.h>
#include <Cirmox/Time/ClockTypes.h>
#include <Cirmox/Util/Result.h>

namespace Cirmox::Internal
{
    struct FClockEntry
    {
        ClockId Id = ClockIds::Invalid;
        IClock* Clock = nullptr;

        [[nodiscard]] bool IsValid() const noexcept { return Id != ClockIds::Invalid && Clock != nullptr; }
    };
}

namespace Cirmox
{
    class FClockServiceBase
    {
    public:
        using StorageType = Internal::FClockEntry;

        FClockServiceBase(const FClockServiceBase&) = delete;
        FClockServiceBase(FClockServiceBase&&) = delete;

        FClockServiceBase& operator=(const FClockServiceBase&) = delete;
        FClockServiceBase& operator=(FClockServiceBase&&) = delete;

        [[nodiscard]] FResult Register(ClockId Id, IClock& Clock);

        [[nodiscard]] bool Unregister(ClockId Id);

        [[nodiscard]] IClock* Find(ClockId Id) const noexcept;

        [[nodiscard]] bool Contains(ClockId Id) const noexcept;

        [[nodiscard]] size_t GetCount() const noexcept;

        [[nodiscard]] size_t GetCapacity() const noexcept;

        [[nodiscard]] FResult SetPrimaryClock(ClockId Id);

        [[nodiscard]] ClockId GetPrimaryClockId() const noexcept;

        [[nodiscard]] IClock* GetPrimaryClock() const noexcept;

        [[nodiscard]] TResult<ClockTimePoint> Now() const;

        [[nodiscard]] TResult<ClockTimePoint> Now(ClockId Id) const;

        [[nodiscard]] FResult SetTime(ClockTimePoint Time);

        [[nodiscard]] FResult SetTime(ClockId Id, ClockTimePoint Time);

        [[nodiscard]] FResult SetTimeAll(ClockTimePoint Time);

        [[nodiscard]] FResult Synchronize(ClockId Source, ClockId Destination);

        void Clear();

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
