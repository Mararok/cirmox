// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Platform/Concurrency/FreeRTOSExecutor.h>

#include <cstdlib>

namespace Cirmox
{
    TResult<void> FFreeRTOSExecutorConfig::Validate() const
    {
        if (!Name || Name[0] == '\0') { return Err(EErrorCode::InvalidArgument, "Invalid task name"); }

        if (StackSize == 0) { return Err(EErrorCode::InvalidArgument, "Invalid stack size"); }

        if (Priority >= configMAX_PRIORITIES) { return Err(EErrorCode::InvalidArgument, "Invalid task priority"); }

        if (CoreId != tskNO_AFFINITY && (CoreId < 0 || CoreId >= configNUMBER_OF_CORES)) { return Err(EErrorCode::InvalidArgument, "Invalid core id"); }

        return Ok();
    }
}
namespace Cirmox::Internal
{


    FFreeRTOSExecutorBase::~FFreeRTOSExecutorBase()
    {
        if (!Stop()) { std::abort(); }
    }

    TResult<void> FFreeRTOSExecutorBase::Start(const FFreeRTOSExecutorConfig& Config)
    {
        std::lock_guard Lock(LifecycleMutex);

        if (LoadState() != EState::Stopped) { return Err(EErrorCode::InvalidState); }

        if (auto Result = Config.Validate(); !Result) { return Result; }

        CompletionSemaphore = xSemaphoreCreateBinary();

        if (!CompletionSemaphore) { return Err(EErrorCode::OutOfMemory); }

        StoreState(EState::Running);

        const auto Result = xTaskCreatePinnedToCore(&TaskEntry, Config.Name, Config.StackSize, this, Config.Priority, &TaskHandle, Config.CoreId);

        if (Result != pdPASS)
        {
            State = EState::Stopped;
            TaskHandle = nullptr;

            vSemaphoreDelete(CompletionSemaphore);
            CompletionSemaphore = nullptr;

            return Err(EErrorCode::OutOfMemory);
        }

        return Ok();
    }

    TResult<void> FFreeRTOSExecutorBase::Stop()
    {
        SemaphoreHandle_t Completion = nullptr;

        {
            std::lock_guard Lock(LifecycleMutex);

            if (State == EState::Stopped) { return Ok(); }

            if (State == EState::Stopping) { return Err(EErrorCode::InvalidState); }

            if (xTaskGetCurrentTaskHandle() == TaskHandle) { return Err(EErrorCode::InvalidState); }

            StoreState(EState::Stopping);

            Completion = CompletionSemaphore;

            xTaskNotifyGive(TaskHandle);
        }

        xSemaphoreTake(Completion, portMAX_DELAY);

        {
            std::lock_guard Lock(LifecycleMutex);

            vSemaphoreDelete(CompletionSemaphore);

            CompletionSemaphore = nullptr;
            TaskHandle = nullptr;

            StoreState(EState::Stopped);
        }

        return Ok();
    }

    TResult<void> FFreeRTOSExecutorBase::Submit(FExecutorTask Task)
    {
        if (!Task) { return Err(EErrorCode::InvalidArgument); }

        std::lock_guard Lock(LifecycleMutex);

        if (State != EState::Running) { return Err(EErrorCode::InvalidState); }

        auto Result = Enqueue(std::move(Task));

        if (!Result) { return Result; }

        xTaskNotifyGive(TaskHandle);

        return Ok();
    }

    bool FFreeRTOSExecutorBase::IsRunning() const noexcept
    { return LoadState() == EState::Running; }

    void FFreeRTOSExecutorBase::TaskEntry(void* Context)
    {
        auto* Executor = static_cast<FFreeRTOSExecutorBase*>(Context);

        Executor->Run();

        vTaskDelete(nullptr);
    }

    void FFreeRTOSExecutorBase::Run()
    {
        while (true)
        {
            ExecutePending();

            if (LoadState() == EState::Stopping)
            {
                ExecutePending();

                break;
            }

            ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        }

        // No access to executor members after signaling completion.
        xSemaphoreGive(CompletionSemaphore);
    }
}
