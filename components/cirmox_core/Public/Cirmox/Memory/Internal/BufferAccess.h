// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Memory/SharedBuffer.h>

namespace Cirmox::Internal
{
    class FBufferAccess final
    {
    public:
        using Handle = FBufferStorage*;

        FBufferAccess() = delete;

        [[nodiscard]] static Handle Detach(FSharedBuffer& Buffer) noexcept;
        [[nodiscard]] static Handle Retain(const FSharedBuffer& Buffer) noexcept;
        [[nodiscard]] static FSharedBuffer Adopt(Handle Storage) noexcept;

        static void Release(Handle Storage) noexcept;
    };
}
