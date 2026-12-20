// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include <Cirmox/Util/Result.h>
#include "Module.h"

namespace Cirmox
{
    class ModuleManager
    {
    public:
        ModuleManager();
        FResult RegisterModule(Module* Module);
        FResult StartupModules();
        void ShutdownModules();

    private:
        std::vector<Module*> Modules{};
        size_t StartedCount = 0;
    };
}
