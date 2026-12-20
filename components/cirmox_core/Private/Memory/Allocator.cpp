// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Memory/Allocator.h>

#include <cstring>

namespace Cirmox
{
    float IAllocator::FStats::GetUsage() const noexcept
    { return Capacity > 0 ? static_cast<float>(UsedBytes) / static_cast<float>(Capacity) : 0.0f; }

    float IAllocator::FStats::GetFragmentation() const noexcept
    { return FreeBytes > 0 ? 1.0f - static_cast<float>(LargestFreeBlock) / static_cast<float>(FreeBytes) : 0.0f; }

    std::optional<IAllocator::FStats> IAllocator::GetStats() const noexcept
    { return std::nullopt; }

    void* IAllocator::AllocateZeroed(size_t Size, size_t Alignment) noexcept
    {
        void* Pointer = Allocate(Size, Alignment);

        if (Pointer) { std::memset(Pointer, 0, Size); }

        return Pointer;
    }
}
