// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Memory/SharedBuffer.h>

#include "BufferStorage.h"

#include <utility>

namespace Cirmox
{
    FSharedBuffer::FSharedBuffer(Internal::FBufferStorage* Storage) noexcept : Storage(Storage) {}

    FSharedBuffer::~FSharedBuffer()
    { Reset(); }

    FSharedBuffer::FSharedBuffer(const FSharedBuffer& Other) noexcept : Storage(Other.Storage)
    {
        if (Storage) { Storage->Retain(); }
    }

    FSharedBuffer& FSharedBuffer::operator=(const FSharedBuffer& Other) noexcept
    {
        if (Storage != Other.Storage)
        {
            auto* Next = Other.Storage;

            if (Next) { Next->Retain(); }

            Reset();
            Storage = Next;
        }

        return *this;
    }

    FSharedBuffer::FSharedBuffer(FSharedBuffer&& Other) noexcept : Storage(std::exchange(Other.Storage, nullptr)) {}

    FSharedBuffer& FSharedBuffer::operator=(FSharedBuffer&& Other) noexcept
    {
        if (this != &Other)
        {
            Reset();
            Storage = std::exchange(Other.Storage, nullptr);
        }

        return *this;
    }

    const uint8_t* FSharedBuffer::GetData() const noexcept
    { return Storage ? Storage->GetData() : nullptr; }

    size_t FSharedBuffer::GetSize() const noexcept
    { return Storage ? Storage->GetSize() : 0; }

    size_t FSharedBuffer::GetCapacity() const noexcept
    { return Storage ? Storage->GetCapacity() : 0; }

    uint32_t FSharedBuffer::GetRefCount() const noexcept
    { return Storage ? Storage->GetRefCount() : 0; }

    std::span<const uint8_t> FSharedBuffer::GetView() const noexcept
    { return {GetData(), GetSize()}; }

    void FSharedBuffer::Reset() noexcept
    {
        if (auto* Previous = std::exchange(Storage, nullptr)) { Previous->Release(); }
    }

    Internal::FBufferStorage* FSharedBuffer::Detach() noexcept
    { return std::exchange(Storage, nullptr); }

    FSharedBuffer FSharedBuffer::Adopt(Internal::FBufferStorage* Storage) noexcept
    { return FSharedBuffer(Storage); }
}
