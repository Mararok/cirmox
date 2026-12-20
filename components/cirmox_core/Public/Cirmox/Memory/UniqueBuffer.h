// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

#include <Cirmox/Util/Result.h>

namespace Cirmox
{
    class IAllocator;
    class FSharedBuffer;

    namespace Internal
    {
        class FBufferStorage;
    }

    class FUniqueBuffer final
    {
    public:
        static constexpr size_t DefaultAlignment = alignof(uint8_t);

        FUniqueBuffer() noexcept = default;
        ~FUniqueBuffer();

        FUniqueBuffer(const FUniqueBuffer&) = delete;
        FUniqueBuffer& operator=(const FUniqueBuffer&) = delete;

        FUniqueBuffer(FUniqueBuffer&& Other) noexcept;
        FUniqueBuffer& operator=(FUniqueBuffer&& Other) noexcept;

        [[nodiscard]] static TResult<FUniqueBuffer> Create(IAllocator& Allocator, size_t Capacity, size_t Alignment = DefaultAlignment);

        [[nodiscard]] uint8_t* GetData() noexcept;
        [[nodiscard]] const uint8_t* GetData() const noexcept;

        [[nodiscard]] size_t GetSize() const noexcept;
        [[nodiscard]] size_t GetCapacity() const noexcept;

        [[nodiscard]] bool IsValid() const noexcept { return Storage != nullptr; }
        [[nodiscard]] bool IsEmpty() const noexcept { return GetSize() == 0; }

        [[nodiscard]] std::span<const uint8_t> GetView() const noexcept;
        [[nodiscard]] std::span<uint8_t> GetWritableView() noexcept;

        [[nodiscard]] FResult SetSize(size_t NewSize) noexcept;

        [[nodiscard]] FSharedBuffer Freeze() && noexcept;

        void Clear() noexcept;
        void Reset() noexcept;

    private:
        explicit FUniqueBuffer(Internal::FBufferStorage* Storage) noexcept;

        Internal::FBufferStorage* Storage = nullptr;
    };
}
