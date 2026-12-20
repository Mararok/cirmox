// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include "Memory/BufferStorage.h"

#include <algorithm>
#include <limits>
#include <new>

#include <Cirmox/Memory/Allocator.h>

namespace Cirmox::Internal
{
    FBufferStorage::FBufferStorage(IAllocator& Allocator, size_t Capacity, size_t DataOffset) noexcept :
        Allocator(Allocator), Capacity(Capacity), DataOffset(DataOffset)
    {
    }

    FBufferStorage* FBufferStorage::Create(IAllocator& Allocator, size_t Capacity, size_t Alignment) noexcept
    {
        if (!IAllocator::IsValidAlignment(Alignment)) { return nullptr; }

        constexpr size_t HeaderSize = sizeof(FBufferStorage);
        constexpr size_t MaxSize = std::numeric_limits<size_t>::max();

        if (Alignment - 1 > MaxSize - HeaderSize) { return nullptr; }

        const size_t DataOffset = (HeaderSize + Alignment - 1) & ~(Alignment - 1);

        if (Capacity > MaxSize - DataOffset) { return nullptr; }

        const size_t AllocationSize = DataOffset + Capacity;
        const size_t AllocationAlignment = std::max(Alignment, alignof(FBufferStorage));

        void* Memory = Allocator.Allocate(AllocationSize, AllocationAlignment);

        if (!Memory) { return nullptr; }

        return new (Memory) FBufferStorage(Allocator, Capacity, DataOffset);
    }

    void FBufferStorage::Retain() noexcept
    { RefCount.fetch_add(1, std::memory_order_relaxed); }

    void FBufferStorage::Release() noexcept
    {
        if (RefCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
        {
            IAllocator& Owner = Allocator;

            this->~FBufferStorage();

            Owner.Deallocate(this);
        }
    }

    uint8_t* FBufferStorage::GetData() noexcept
    { return reinterpret_cast<uint8_t*>(this) + DataOffset; }

    const uint8_t* FBufferStorage::GetData() const noexcept
    { return reinterpret_cast<const uint8_t*>(this) + DataOffset; }

    bool FBufferStorage::SetSize(size_t NewSize) noexcept
    {
        if (NewSize > Capacity) { return false; }

        Size = NewSize;

        return true;
    }
}
