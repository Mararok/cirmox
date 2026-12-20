// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once
#include <mutex>

#include "Executor.h"

#include <Cirmox/Util/Result.h>

namespace Cirmox
{
    class FInlineExecutor final : public Cirmox::IExecutor
    {
    public:
        [[nodiscard]] TResult<void> Submit(Cirmox::FExecutorTask Task) override
        {
            if (!Task) { return Err(EErrorCode::InvalidArgument); }

            Task();

            return Ok();
        }
    };

    template <size_t Capacity>
    class TManualExecutor final : public IExecutor
    {
        static_assert(Capacity > 0);

    public:
        [[nodiscard]] TResult<void> Submit(FExecutorTask Task) override
        {
            if (!Task) { return Err(EErrorCode::InvalidArgument); }

            std::lock_guard Lock(QueueMutex);

            if (Count == Capacity) { return Err(EErrorCode::CapacityExceeded); }

            Tasks[Tail] = std::move(Task);

            Tail = (Tail + 1) % Capacity;
            ++Count;

            return Ok();
        }

        [[nodiscard]] bool ExecuteOne()
        {
            FExecutorTask Task;

            {
                std::lock_guard Lock(QueueMutex);

                if (Count == 0) { return false; }

                Task = std::move(Tasks[Head]);

                Head = (Head + 1) % Capacity;
                --Count;
            }

            Task();

            return true;
        }

        size_t ExecutePending(size_t Limit = Capacity)
        {
            size_t Executed = 0;

            while (Executed < Limit && ExecuteOne())
            {
                ++Executed;
            }

            return Executed;
        }

        [[nodiscard]] size_t GetPendingCount() const
        {
            std::lock_guard Lock(QueueMutex);

            return Count;
        }

    private:
        mutable std::mutex QueueMutex;

        std::array<FExecutorTask, Capacity> Tasks;

        size_t Head = 0;
        size_t Tail = 0;
        size_t Count = 0;
    };
}
