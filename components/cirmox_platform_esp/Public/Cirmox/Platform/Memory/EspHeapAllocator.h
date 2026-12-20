// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Memory/Allocator.h>

#include <esp_heap_caps.h>

namespace Cirmox
{
    class FEspHeapAllocator final : public IAllocator
    {
    public:
        explicit FEspHeapAllocator(uint32_t Capabilities = MALLOC_CAP_DEFAULT) noexcept;

        using IAllocator::Allocate;

        [[nodiscard]] void* Allocate(size_t Size, size_t Alignment) noexcept override;

        void Deallocate(void* Pointer) noexcept override;

        [[nodiscard]] std::optional<FStats> GetStats() const noexcept override;

        [[nodiscard]] uint32_t GetCapabilities() const noexcept { return Capabilities; }

    private:
        const uint32_t Capabilities;
    };
}
