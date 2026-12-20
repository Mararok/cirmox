// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>


namespace Cirmox
{
    class IAllocator;

    namespace Internal
    {
        class FBufferStorage final
        {
        public:
            [[nodiscard]] static FBufferStorage* Create(IAllocator& Allocator, size_t Capacity, size_t Alignment) noexcept;

            void Retain() noexcept;
            void Release() noexcept;

            [[nodiscard]] uint8_t* GetData() noexcept;
            [[nodiscard]] const uint8_t* GetData() const noexcept;

            [[nodiscard]] size_t GetSize() const noexcept { return Size; }
            [[nodiscard]] size_t GetCapacity() const noexcept { return Capacity; }
            [[nodiscard]] uint32_t GetRefCount() const noexcept { return RefCount.load(std::memory_order_relaxed); }

            [[nodiscard]] bool SetSize(size_t NewSize) noexcept;

        private:
            FBufferStorage(IAllocator& Allocator, size_t Capacity, size_t DataOffset) noexcept;
            ~FBufferStorage() = default;

            FBufferStorage(const FBufferStorage&) = delete;
            FBufferStorage& operator=(const FBufferStorage&) = delete;

            IAllocator& Allocator;

            size_t Size = 0;
            const size_t Capacity;

            const uint32_t DataOffset;
            std::atomic<uint32_t> RefCount{1};
        };
    } // namespace Internal
}
