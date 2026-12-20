// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Memory/Allocator.h>

#include <atomic>

namespace Cirmox
{
    class FHeapAllocator final : public IAllocator
    {
    public:
        FHeapAllocator() noexcept = default;

        FHeapAllocator(const FHeapAllocator&) = delete;
        FHeapAllocator& operator=(const FHeapAllocator&) = delete;

        using IAllocator::Allocate;

        [[nodiscard]] void* Allocate(size_t Size, size_t Alignment) noexcept override;

        void Deallocate(void* Pointer) noexcept override;

        [[nodiscard]] std::optional<FStats> GetStats() const noexcept override;

    private:
        void UpdatePeakUsedBytes(size_t Value) noexcept;

        std::atomic<size_t> UsedBytes{0};
        std::atomic<size_t> PeakUsedBytes{0};

        std::atomic<size_t> AllocationCount{0};
        std::atomic<size_t> TotalAllocations{0};
        std::atomic<size_t> FailedAllocations{0};
    };
}
