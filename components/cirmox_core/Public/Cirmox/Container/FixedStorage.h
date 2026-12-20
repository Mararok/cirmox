// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>

#include <Cirmox/Container/FixedVector.h>

namespace Cirmox
{
    template <typename TBase, size_t Capacity>
    class TFixedStorage final : public TBase
    {
    public:
        template <typename... TArgs>
        explicit TFixedStorage(TArgs&&... Args) : TBase(std::forward<TArgs>(Args)...)
        { this->Initialize(Storage); }

        TFixedStorage(const TFixedStorage&) = delete;
        TFixedStorage(TFixedStorage&&) = delete;

        TFixedStorage& operator=(const TFixedStorage&) = delete;
        TFixedStorage& operator=(TFixedStorage&&) = delete;

    private:
        TFixedVector<typename TBase::StorageType, Capacity> Storage;
    };
}
