// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Module/ModuleManager.h>

#include <algorithm>

namespace Cirmox
{
    ModuleManager::ModuleManager()
    { Modules.reserve(8); }

    FResult ModuleManager::RegisterModule(Module* Module)
    {
        if (!Module) { return FResult::Failure(EErrorCode::InvalidArgument, "Module is null"); }

        if (StartedCount != 0) { return FResult::Failure(EErrorCode::InvalidState, "Modules already started"); }

        if (std::ranges::find(Modules, Module) != Modules.end()) { return FResult::Failure(EErrorCode::InvalidArgument, "Module already registered"); }

        Modules.push_back(Module);

        return FResult::Success();
    }

    FResult ModuleManager::StartupModules()
    {
        if (StartedCount != 0) { return FResult::Failure(EErrorCode::AlreadyInitialized, "Modules already started"); }

        while (StartedCount < Modules.size())
        {
            const FResult Status = Modules[StartedCount]->StartupModule();

            if (Status.IsError())
            {
                ShutdownModules();
                return Status;
            }

            ++StartedCount;
        }

        return FResult::Success();
    }

    void ModuleManager::ShutdownModules()
    {
        while (StartedCount > 0)
        {
            Modules[--StartedCount]->ShutdownModule();
        }
    }
}
