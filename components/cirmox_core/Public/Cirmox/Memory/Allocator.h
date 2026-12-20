// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>
#include <optional>

namespace Cirmox
{
    class IAllocator
    {
    public:
        struct FStats
        {
            size_t Capacity = 0;
            size_t UsedBytes = 0;
            size_t FreeBytes = 0;
            size_t PeakUsedBytes = 0;
            size_t LargestFreeBlock = 0;

            size_t AllocationCount = 0;
            size_t TotalAllocations = 0;
            size_t FailedAllocations = 0;

            [[nodiscard]] float GetUsage() const noexcept;
            [[nodiscard]] float GetFragmentation() const noexcept;
        };

        static constexpr size_t DefaultAlignment = alignof(std::max_align_t);

        virtual ~IAllocator() = default;

        [[nodiscard]] void* Allocate(size_t Size) noexcept { return Allocate(Size, DefaultAlignment); }

        [[nodiscard]] virtual void* Allocate(size_t Size, size_t Alignment) noexcept = 0;

        virtual void Deallocate(void* Pointer) noexcept = 0;

        [[nodiscard]] virtual std::optional<FStats> GetStats() const noexcept;

        [[nodiscard]] void* AllocateZeroed(size_t Size, size_t Alignment = DefaultAlignment) noexcept;

        [[nodiscard]] static constexpr bool IsValidAlignment(size_t Alignment) noexcept { return Alignment != 0 && (Alignment & (Alignment - 1)) == 0; }
    };
}
