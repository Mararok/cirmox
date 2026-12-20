// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Platform/Memory/EspHeapAllocator.h>

#include <bit>

namespace Cirmox
{
    FEspHeapAllocator::FEspHeapAllocator(uint32_t Capabilities) noexcept : Capabilities(Capabilities) {}

    void* FEspHeapAllocator::Allocate(size_t Size, size_t Alignment) noexcept
    {
        if (Size == 0 || !std::has_single_bit(Alignment)) { return nullptr; }

        return heap_caps_aligned_alloc(Alignment, Size, Capabilities);
    }

    void FEspHeapAllocator::Deallocate(void* Pointer) noexcept
    { heap_caps_free(Pointer); }

    std::optional<IAllocator::FStats> FEspHeapAllocator::GetStats() const noexcept
    {
        multi_heap_info_t Info{};
        heap_caps_get_info(&Info, Capabilities);

        FStats Stats{};

        Stats.Capacity = Info.total_allocated_bytes + Info.total_free_bytes;
        Stats.UsedBytes = Info.total_allocated_bytes;
        Stats.FreeBytes = Info.total_free_bytes;
        Stats.LargestFreeBlock = Info.largest_free_block;
        Stats.AllocationCount = Info.allocated_blocks;

        return Stats;
    }
}
