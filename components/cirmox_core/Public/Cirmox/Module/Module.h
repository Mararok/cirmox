// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Util/Result.h>

namespace Cirmox
{
    class Module
    {
    public:
        virtual ~Module() = default;

        virtual FResult StartupModule() = 0;

        virtual void ShutdownModule() {}
    };
}
