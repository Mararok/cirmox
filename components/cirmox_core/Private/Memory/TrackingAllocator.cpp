// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Memory/TrackingAllocator.h>

#include <algorithm>
#include <limits>
#include <new>

using namespace Cirmox;

namespace
{
    struct FAllocationHeader
    {
        void* BasePointer;
        size_t Size;
    };

    constexpr size_t HeaderSize = sizeof(FAllocationHeader);
    constexpr size_t HeaderAlignment = alignof(FAllocationHeader);
} // namespace

FTrackingAllocator::FTrackingAllocator(IAllocator& Allocator) noexcept : Allocator(Allocator) {}

void* FTrackingAllocator::Allocate(size_t Size, size_t Alignment) noexcept
{
    if (Size == 0 || !IsValidAlignment(Alignment))
    {
        FailedAllocations.fetch_add(1, std::memory_order_relaxed);
        return nullptr;
    }

    Alignment = std::max(Alignment, HeaderAlignment);

    constexpr size_t MaxSize = std::numeric_limits<size_t>::max();

    if (HeaderSize > MaxSize - (Alignment - 1))
    {
        FailedAllocations.fetch_add(1, std::memory_order_relaxed);
        return nullptr;
    }

    const size_t DataOffset = (HeaderSize + Alignment - 1) & ~(Alignment - 1);

    if (Size > MaxSize - DataOffset)
    {
        FailedAllocations.fetch_add(1, std::memory_order_relaxed);
        return nullptr;
    }

    const size_t AllocationSize = DataOffset + Size;

    void* BasePointer = Allocator.Allocate(AllocationSize, Alignment);

    if (!BasePointer)
    {
        FailedAllocations.fetch_add(1, std::memory_order_relaxed);
        return nullptr;
    }

    auto* Data = static_cast<uint8_t*>(BasePointer) + DataOffset;

    ::new (Data - HeaderSize) FAllocationHeader{BasePointer, Size};

    const size_t CurrentUsedBytes = UsedBytes.fetch_add(Size, std::memory_order_relaxed) + Size;

    size_t CurrentPeak = PeakUsedBytes.load(std::memory_order_relaxed);

    while (CurrentUsedBytes > CurrentPeak && !PeakUsedBytes.compare_exchange_weak(CurrentPeak, CurrentUsedBytes, std::memory_order_relaxed)) {}

    AllocationCount.fetch_add(1, std::memory_order_relaxed);
    TotalAllocations.fetch_add(1, std::memory_order_relaxed);

    return Data;
}

void FTrackingAllocator::Deallocate(void* Pointer) noexcept
{
    if (!Pointer) { return; }

    auto* Data = static_cast<uint8_t*>(Pointer);
    auto* Header = std::launder(reinterpret_cast<FAllocationHeader*>(Data - HeaderSize));

    void* BasePointer = Header->BasePointer;
    const size_t Size = Header->Size;

    Header->~FAllocationHeader();

    UsedBytes.fetch_sub(Size, std::memory_order_relaxed);
    AllocationCount.fetch_sub(1, std::memory_order_relaxed);

    Allocator.Deallocate(BasePointer);
}

std::optional<IAllocator::FStats> FTrackingAllocator::GetStats() const noexcept
{
    FStats Stats{};

    Stats.UsedBytes = UsedBytes.load(std::memory_order_relaxed);
    Stats.PeakUsedBytes = PeakUsedBytes.load(std::memory_order_relaxed);

    Stats.AllocationCount = AllocationCount.load(std::memory_order_relaxed);
    Stats.TotalAllocations = TotalAllocations.load(std::memory_order_relaxed);
    Stats.FailedAllocations = FailedAllocations.load(std::memory_order_relaxed);

    return Stats;
}

size_t FTrackingAllocator::GetTotalDeallocations() const noexcept
{
    const size_t Active = AllocationCount.load(std::memory_order_relaxed);
    const size_t Total = TotalAllocations.load(std::memory_order_relaxed);

    return Total >= Active ? Total - Active : 0;
}

bool FTrackingAllocator::HasActiveAllocations() const noexcept
{ return AllocationCount.load(std::memory_order_relaxed) != 0; }
