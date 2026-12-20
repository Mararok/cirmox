// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Memory/HeapAllocator.h>

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <memory>
#include <new>

namespace Cirmox
{
    namespace
    {
        struct FAllocationHeader
        {
            void* OriginalPointer;
            size_t Size;
        };
    } // namespace

    void* FHeapAllocator::Allocate(size_t Size, size_t Alignment) noexcept
    {
        if (Size == 0 || !IsValidAlignment(Alignment))
        {
            FailedAllocations.fetch_add(1, std::memory_order_relaxed);
            return nullptr;
        }

        Alignment = std::max(Alignment, alignof(FAllocationHeader));

        constexpr size_t HeaderSize = sizeof(FAllocationHeader);
        constexpr size_t MaxSize = std::numeric_limits<size_t>::max();

        if (Alignment - 1 > MaxSize - HeaderSize || Size > MaxSize - HeaderSize - (Alignment - 1))
        {
            FailedAllocations.fetch_add(1, std::memory_order_relaxed);
            return nullptr;
        }

        const size_t TotalSize = HeaderSize + Size + Alignment - 1;

        void* OriginalPointer = std::malloc(TotalSize);

        if (!OriginalPointer)
        {
            FailedAllocations.fetch_add(1, std::memory_order_relaxed);
            return nullptr;
        }

        void* Pointer = static_cast<std::byte*>(OriginalPointer) + HeaderSize;
        size_t Space = TotalSize - HeaderSize;

        if (!std::align(Alignment, Size, Pointer, Space))
        {
            std::free(OriginalPointer);
            FailedAllocations.fetch_add(1, std::memory_order_relaxed);
            return nullptr;
        }

        auto* Header = reinterpret_cast<FAllocationHeader*>(static_cast<std::byte*>(Pointer) - HeaderSize);

        new (Header) FAllocationHeader{.OriginalPointer = OriginalPointer, .Size = Size};

        const size_t CurrentUsed = UsedBytes.fetch_add(Size, std::memory_order_relaxed) + Size;

        AllocationCount.fetch_add(1, std::memory_order_relaxed);
        TotalAllocations.fetch_add(1, std::memory_order_relaxed);

        UpdatePeakUsedBytes(CurrentUsed);

        return Pointer;
    }

    void FHeapAllocator::Deallocate(void* Pointer) noexcept
    {
        if (!Pointer) { return; }

        const auto* Header = reinterpret_cast<const FAllocationHeader*>(static_cast<std::byte*>(Pointer) - sizeof(FAllocationHeader));

        void* OriginalPointer = Header->OriginalPointer;
        const size_t Size = Header->Size;

        UsedBytes.fetch_sub(Size, std::memory_order_relaxed);
        AllocationCount.fetch_sub(1, std::memory_order_relaxed);

        std::free(OriginalPointer);
    }

    void FHeapAllocator::UpdatePeakUsedBytes(size_t Value) noexcept
    {
        size_t Peak = PeakUsedBytes.load(std::memory_order_relaxed);

        while (Value > Peak && !PeakUsedBytes.compare_exchange_weak(Peak, Value, std::memory_order_relaxed)) {}
    }

    std::optional<IAllocator::FStats> FHeapAllocator::GetStats() const noexcept
    {
        FStats Stats;

        Stats.UsedBytes = UsedBytes.load(std::memory_order_relaxed);
        Stats.PeakUsedBytes = PeakUsedBytes.load(std::memory_order_relaxed);

        Stats.AllocationCount = AllocationCount.load(std::memory_order_relaxed);
        Stats.TotalAllocations = TotalAllocations.load(std::memory_order_relaxed);
        Stats.FailedAllocations = FailedAllocations.load(std::memory_order_relaxed);

        return Stats;
    }
}
