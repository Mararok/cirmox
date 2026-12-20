// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Util/Result.h>
#include <functional>

namespace Cirmox
{
    using FExecutorTask = std::move_only_function<void()>;

    class IExecutor
    {
    public:
        virtual ~IExecutor() = default;

        [[nodiscard]] virtual TResult<void> Submit(FExecutorTask Task) = 0;
    };
}
