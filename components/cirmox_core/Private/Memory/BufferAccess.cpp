// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Memory/Internal/BufferAccess.h>

#include "BufferStorage.h"

namespace Cirmox::Internal
{
    FBufferAccess::Handle FBufferAccess::Detach(FSharedBuffer& Buffer) noexcept
    { return Buffer.Detach(); }

    FBufferAccess::Handle FBufferAccess::Retain(const FSharedBuffer& Buffer) noexcept
    {
        auto* Storage = Buffer.Storage;

        if (Storage) { Storage->Retain(); }

        return Storage;
    }

    FSharedBuffer FBufferAccess::Adopt(Handle Storage) noexcept
    { return FSharedBuffer::Adopt(Storage); }

    void FBufferAccess::Release(Handle Storage) noexcept
    {
        if (Storage) { Storage->Release(); }
    }
}
