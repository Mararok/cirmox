// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Memory/Allocator.h>

#include <atomic>

namespace Cirmox
{
    class FFaultInjectionAllocator final : public IAllocator
    {
    public:
        using IAllocator::Allocate;

        explicit FFaultInjectionAllocator(IAllocator& Allocator) noexcept : Allocator(Allocator) {}

        FFaultInjectionAllocator(const FFaultInjectionAllocator&) = delete;
        FFaultInjectionAllocator& operator=(const FFaultInjectionAllocator&) = delete;

        [[nodiscard]] void* Allocate(size_t Size, size_t Alignment) noexcept override
        {
            if (bFailAllocations.load(std::memory_order_relaxed)) { return nullptr; }

            if (bFailNextAllocation.exchange(false, std::memory_order_relaxed)) { return nullptr; }

            return Allocator.Allocate(Size, Alignment);
        }

        void Deallocate(void* Pointer) noexcept override { Allocator.Deallocate(Pointer); }

        [[nodiscard]] std::optional<FStats> GetStats() const noexcept override { return Allocator.GetStats(); }

        void SetFailAllocations(bool bEnabled) noexcept { bFailAllocations.store(bEnabled, std::memory_order_relaxed); }

        void FailNextAllocation() noexcept { bFailNextAllocation.store(true, std::memory_order_relaxed); }

        void Reset() noexcept
        {
            bFailAllocations.store(false, std::memory_order_relaxed);
            bFailNextAllocation.store(false, std::memory_order_relaxed);
        }

    private:
        IAllocator& Allocator;

        std::atomic<bool> bFailAllocations{false};
        std::atomic<bool> bFailNextAllocation{false};
    };
}
