// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Memory/UniqueBuffer.h>

#include <utility>

#include <Cirmox/Memory/Allocator.h>
#include <Cirmox/Memory/SharedBuffer.h>
#include "BufferStorage.h"

namespace Cirmox
{
    FUniqueBuffer::FUniqueBuffer(Internal::FBufferStorage* Storage) noexcept : Storage(Storage) {}

    FUniqueBuffer::~FUniqueBuffer()
    { Reset(); }

    FUniqueBuffer::FUniqueBuffer(FUniqueBuffer&& Other) noexcept : Storage(std::exchange(Other.Storage, nullptr)) {}

    FUniqueBuffer& FUniqueBuffer::operator=(FUniqueBuffer&& Other) noexcept
    {
        if (this != &Other)
        {
            Reset();
            Storage = std::exchange(Other.Storage, nullptr);
        }

        return *this;
    }

    TResult<FUniqueBuffer> FUniqueBuffer::Create(IAllocator& Allocator, size_t Capacity, size_t Alignment)
    {
        if (!IAllocator::IsValidAlignment(Alignment)) { return Err(EErrorCode::InvalidArgument); }

        auto* Storage = Internal::FBufferStorage::Create(Allocator, Capacity, Alignment);

        if (!Storage) { return Err(EErrorCode::OutOfMemory); }

        return Ok(FUniqueBuffer(Storage));
    }

    uint8_t* FUniqueBuffer::GetData() noexcept
    { return Storage ? Storage->GetData() : nullptr; }

    const uint8_t* FUniqueBuffer::GetData() const noexcept
    { return Storage ? Storage->GetData() : nullptr; }

    size_t FUniqueBuffer::GetSize() const noexcept
    { return Storage ? Storage->GetSize() : 0; }

    size_t FUniqueBuffer::GetCapacity() const noexcept
    { return Storage ? Storage->GetCapacity() : 0; }

    std::span<const uint8_t> FUniqueBuffer::GetView() const noexcept
    { return {GetData(), GetSize()}; }

    std::span<uint8_t> FUniqueBuffer::GetWritableView() noexcept
    { return {GetData(), GetCapacity()}; }

    FResult FUniqueBuffer::SetSize(size_t NewSize) noexcept
    {
        if (!Storage) { return Err(EErrorCode::InvalidState); }

        if (!Storage->SetSize(NewSize)) { return Err(EErrorCode::InvalidArgument); }

        return Ok();
    }

    FSharedBuffer FUniqueBuffer::Freeze() && noexcept
    { return FSharedBuffer::Adopt(std::exchange(Storage, nullptr)); }

    void FUniqueBuffer::Clear() noexcept
    {
        if (Storage) { (void)Storage->SetSize(0); }
    }

    void FUniqueBuffer::Reset() noexcept
    {
        if (auto* Previous = std::exchange(Storage, nullptr)) { Previous->Release(); }
    }
}
