// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <atomic>
#include <cassert>
#include <mutex>
#include <utility>

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include <Cirmox/Concurrency/Executor.h>
#include <Cirmox/Concurrency/Executors.h>

namespace Cirmox
{
    struct FFreeRTOSExecutorConfig
    {
        const char* Name = "CirmoxExecutor";

        uint32_t StackSize = 4096;

        UBaseType_t Priority = 5;


        BaseType_t CoreId = tskNO_AFFINITY;

        [[nodiscard]] TResult<void> Validate() const;
    };

    namespace Internal
    {
        class FFreeRTOSExecutorBase : public IExecutor
        {
        public:
            [[nodiscard]] TResult<void> Start(const FFreeRTOSExecutorConfig& Config = {});

            [[nodiscard]] TResult<void> Stop();

            [[nodiscard]] TResult<void> Submit(FExecutorTask Task) final;

            [[nodiscard]] bool IsRunning() const noexcept;

        protected:
            FFreeRTOSExecutorBase() = default;

            ~FFreeRTOSExecutorBase() override;

            virtual TResult<void> Enqueue(FExecutorTask Task) = 0;

            virtual void ExecutePending() = 0;

        private:
            enum class EState : uint8_t
            {
                Stopped,
                Running,
                Stopping
            };

            static void TaskEntry(void* Context);

            void Run();

            void StoreState(const EState NewState) { State.store(NewState, std::memory_order_release); }

            [[nodiscard]] EState LoadState() const noexcept { return State.load(std::memory_order_acquire); }

            std::mutex LifecycleMutex;

            std::atomic<EState> State{EState::Stopped};

            TaskHandle_t TaskHandle = nullptr;

            SemaphoreHandle_t CompletionSemaphore = nullptr;
        };
    } // namespace Internal

    template <size_t Capacity>
    class TFreeRTOSExecutor final : public Internal::FFreeRTOSExecutorBase
    {
        static_assert(Capacity > 0);

    public:
        TFreeRTOSExecutor() = default;

        ~TFreeRTOSExecutor() override
        {
            const auto Result = Stop();
            assert(Result.IsSuccess());
        }

        TFreeRTOSExecutor(const TFreeRTOSExecutor&) = delete;
        TFreeRTOSExecutor& operator=(const TFreeRTOSExecutor&) = delete;

        TFreeRTOSExecutor(TFreeRTOSExecutor&&) = delete;
        TFreeRTOSExecutor& operator=(TFreeRTOSExecutor&&) = delete;

        [[nodiscard]] size_t GetPendingCount() const { return Queue.GetPendingCount(); }

        [[nodiscard]] static constexpr size_t GetCapacity() noexcept { return Capacity; }

    protected:
        TResult<void> Enqueue(FExecutorTask Task) override { return Queue.Submit(std::move(Task)); }

        void ExecutePending() override { Queue.ExecutePending(); }

        TManualExecutor<Capacity> Queue;
    };
}
