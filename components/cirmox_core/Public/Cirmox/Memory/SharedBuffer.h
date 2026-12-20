// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace Cirmox
{
    class FUniqueBuffer;

    namespace Internal
    {
        class FBufferStorage;
        class FBufferAccess;
    } // namespace Internal

    class FSharedBuffer final
    {
    public:
        FSharedBuffer() noexcept = default;
        ~FSharedBuffer();

        FSharedBuffer(const FSharedBuffer& Other) noexcept;
        FSharedBuffer& operator=(const FSharedBuffer& Other) noexcept;

        FSharedBuffer(FSharedBuffer&& Other) noexcept;
        FSharedBuffer& operator=(FSharedBuffer&& Other) noexcept;

        [[nodiscard]] const uint8_t* GetData() const noexcept;
        [[nodiscard]] size_t GetSize() const noexcept;
        [[nodiscard]] size_t GetCapacity() const noexcept;

        [[nodiscard]] uint32_t GetRefCount() const noexcept;

        [[nodiscard]] bool IsValid() const noexcept { return Storage != nullptr; }
        [[nodiscard]] bool IsEmpty() const noexcept { return GetSize() == 0; }

        [[nodiscard]] std::span<const uint8_t> GetView() const noexcept;

        void Reset() noexcept;

    private:
        friend class FUniqueBuffer;
        friend class Internal::FBufferAccess;

        explicit FSharedBuffer(Internal::FBufferStorage* Storage) noexcept;

        [[nodiscard]] Internal::FBufferStorage* Detach() noexcept;
        [[nodiscard]] static FSharedBuffer Adopt(Internal::FBufferStorage* Storage) noexcept;

        Internal::FBufferStorage* Storage = nullptr;
    };
}
