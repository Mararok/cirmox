// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Memory/Allocator.h>

#include <atomic>

namespace Cirmox
{
    class FTrackingAllocator final : public IAllocator
    {
    public:
        using IAllocator::Allocate;

        explicit FTrackingAllocator(IAllocator& Allocator) noexcept;

        ~FTrackingAllocator() override = default;

        FTrackingAllocator(const FTrackingAllocator&) = delete;
        FTrackingAllocator& operator=(const FTrackingAllocator&) = delete;

        [[nodiscard]] void* Allocate(size_t Size, size_t Alignment) noexcept override;

        void Deallocate(void* Pointer) noexcept override;

        [[nodiscard]] std::optional<FStats> GetStats() const noexcept override;

        [[nodiscard]] IAllocator& GetAllocator() const noexcept { return Allocator; }

        [[nodiscard]] size_t GetTotalDeallocations() const noexcept;

        [[nodiscard]] bool HasActiveAllocations() const noexcept;

    private:
        IAllocator& Allocator;

        std::atomic<size_t> UsedBytes{0};
        std::atomic<size_t> PeakUsedBytes{0};

        std::atomic<size_t> AllocationCount{0};
        std::atomic<size_t> TotalAllocations{0};
        std::atomic<size_t> FailedAllocations{0};
    };
}
