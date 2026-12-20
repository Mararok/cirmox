// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0
#include <array>
#include <atomic>
#include <cstdlib>
#include <memory>
#include <thread>
#include <type_traits>

#include <catch2/catch_test_macros.hpp>

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include <Cirmox/Platform/Concurrency/FreeRTOSExecutor.h>

using namespace Cirmox;

namespace
{
    constexpr TickType_t TestTimeout = pdMS_TO_TICKS(5000);

    class FTestSemaphore
    {
    public:
        FTestSemaphore() : Handle(xSemaphoreCreateBinary())
        {
            if (!Handle) { std::abort(); }
        }

        ~FTestSemaphore() { vSemaphoreDelete(Handle); }

        FTestSemaphore(const FTestSemaphore&) = delete;
        FTestSemaphore& operator=(const FTestSemaphore&) = delete;

        void Give() const { xSemaphoreGive(Handle); }

        [[nodiscard]] bool Take(TickType_t Timeout = TestTimeout) const { return xSemaphoreTake(Handle, Timeout) == pdTRUE; }

    private:
        SemaphoreHandle_t Handle;
    };
} // namespace

TEST_CASE("FreeRTOSExecutor type properties", "[platform][executor][freertos]")
{
    using FExecutor = TFreeRTOSExecutor<16>;

    STATIC_REQUIRE(std::is_base_of_v<IExecutor, FExecutor>);
    STATIC_REQUIRE(std::is_default_constructible_v<FExecutor>);

    STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<FExecutor>);
    STATIC_REQUIRE_FALSE(std::is_copy_assignable_v<FExecutor>);

    STATIC_REQUIRE_FALSE(std::is_move_constructible_v<FExecutor>);
    STATIC_REQUIRE_FALSE(std::is_move_assignable_v<FExecutor>);

    STATIC_REQUIRE(FExecutor::GetCapacity() == 16);
}

TEST_CASE("FreeRTOSExecutor lifecycle", "[platform][executor][freertos]")
{
    TFreeRTOSExecutor<8> Executor;

    SECTION("Initial state")
    {
        CHECK_FALSE(Executor.IsRunning());
        CHECK(Executor.GetPendingCount() == 0);
        CHECK(Executor.GetCapacity() == 8);
    }

    SECTION("Start and stop")
    {
        REQUIRE(Executor.Start().IsSuccess());

        CHECK(Executor.IsRunning());

        REQUIRE(Executor.Stop().IsSuccess());

        CHECK_FALSE(Executor.IsRunning());
        CHECK(Executor.GetPendingCount() == 0);
    }

    SECTION("Repeated start is rejected")
    {
        REQUIRE(Executor.Start().IsSuccess());

        CHECK_FALSE(Executor.Start().IsSuccess());
        CHECK(Executor.IsRunning());

        REQUIRE(Executor.Stop().IsSuccess());
    }

    SECTION("Stopping inactive executor succeeds")
    {
        CHECK(Executor.Stop().IsSuccess());
        CHECK(Executor.Stop().IsSuccess());
        CHECK_FALSE(Executor.IsRunning());
    }

    SECTION("Repeated stop succeeds")
    {
        REQUIRE(Executor.Start().IsSuccess());

        CHECK(Executor.Stop().IsSuccess());
        CHECK(Executor.Stop().IsSuccess());
        CHECK_FALSE(Executor.IsRunning());
    }

    SECTION("Invalid configuration leaves executor stopped")
    {
        FFreeRTOSExecutorConfig Config;
        Config.StackSize = 0;

        CHECK_FALSE(Executor.Start(Config).IsSuccess());
        CHECK_FALSE(Executor.IsRunning());
        CHECK(Executor.GetPendingCount() == 0);

        REQUIRE(Executor.Start().IsSuccess());
        REQUIRE(Executor.Stop().IsSuccess());
    }

    SECTION("Executor can be restarted")
    {
        constexpr size_t Iterations = 32;
        constexpr size_t TasksPerIteration = 8;

        std::atomic<size_t> Executed{0};

        // Declared after captured variables to ensure safe destruction order.
        TFreeRTOSExecutor<TasksPerIteration> RestartableExecutor;

        for (size_t Iteration = 0; Iteration < Iterations; ++Iteration)
        {
            REQUIRE(RestartableExecutor.Start().IsSuccess());

            CHECK(RestartableExecutor.IsRunning());
            CHECK(RestartableExecutor.GetPendingCount() == 0);

            for (size_t Index = 0; Index < TasksPerIteration; ++Index)
            {
                REQUIRE(RestartableExecutor.Submit([&]() { ++Executed; }).IsSuccess());
            }

            REQUIRE(RestartableExecutor.Stop().IsSuccess());

            CHECK_FALSE(RestartableExecutor.IsRunning());
            CHECK(RestartableExecutor.GetPendingCount() == 0);
            CHECK(Executed.load() == (Iteration + 1) * TasksPerIteration);
        }
    }
}

TEST_CASE("FreeRTOSExecutor task submission", "[platform][executor][freertos]")
{
    std::atomic<size_t> Executed{0};

    TFreeRTOSExecutor<8> Executor;

    SECTION("Task submitted before start is rejected")
    {
        CHECK_FALSE(Executor.Submit([&]() { ++Executed; }).IsSuccess());

        CHECK(Executor.GetPendingCount() == 0);
        CHECK(Executed.load() == 0);
    }

    SECTION("Empty task is rejected")
    {
        REQUIRE(Executor.Start().IsSuccess());

        CHECK_FALSE(Executor.Submit(FExecutorTask{}).IsSuccess());
        CHECK(Executor.GetPendingCount() == 0);

        REQUIRE(Executor.Stop().IsSuccess());
    }

    SECTION("Task submitted after stop is rejected")
    {
        REQUIRE(Executor.Start().IsSuccess());
        REQUIRE(Executor.Stop().IsSuccess());

        CHECK_FALSE(Executor.Submit([&]() { ++Executed; }).IsSuccess());

        CHECK(Executor.GetPendingCount() == 0);
        CHECK(Executed.load() == 0);
    }

    SECTION("Valid task is accepted")
    {
        REQUIRE(Executor.Start().IsSuccess());

        REQUIRE(Executor.Submit([&]() { ++Executed; }).IsSuccess());

        REQUIRE(Executor.Stop().IsSuccess());

        CHECK(Executed.load() == 1);
        CHECK(Executor.GetPendingCount() == 0);
    }
}

TEST_CASE("FreeRTOSExecutor task execution", "[platform][executor][freertos]")
{
    SECTION("Task executes on worker")
    {
        FTestSemaphore Completed;

        std::atomic<bool> Executed{false};
        std::atomic<TaskHandle_t> WorkerHandle{nullptr};

        const auto CallerHandle = xTaskGetCurrentTaskHandle();

        TFreeRTOSExecutor<8> Executor;

        REQUIRE(Executor.Start().IsSuccess());

        REQUIRE(Executor
                    .Submit(
                        [&]()
                        {
                            WorkerHandle = xTaskGetCurrentTaskHandle();
                            Executed = true;

                            Completed.Give();
                        })
                    .IsSuccess());

        const bool Signaled = Completed.Take();

        REQUIRE(Executor.Stop().IsSuccess());

        CHECK(Signaled);
        CHECK(Executed.load());
        CHECK(WorkerHandle.load() != nullptr);
        CHECK(WorkerHandle.load() != CallerHandle);
    }

    SECTION("Tasks preserve FIFO order")
    {
        constexpr size_t TaskCount = 16;

        std::array<size_t, TaskCount> Results{};
        size_t Executed = 0;

        TFreeRTOSExecutor<TaskCount> Executor;

        REQUIRE(Executor.Start().IsSuccess());

        for (size_t Index = 0; Index < TaskCount; ++Index)
        {
            REQUIRE(Executor.Submit([&, Index]() { Results[Executed++] = Index; }).IsSuccess());
        }

        REQUIRE(Executor.Stop().IsSuccess());
        REQUIRE(Executed == TaskCount);

        for (size_t Index = 0; Index < TaskCount; ++Index)
        {
            CHECK(Results[Index] == Index);
        }
    }

    SECTION("Nested submission is supported")
    {
        FTestSemaphore Completed;

        std::atomic<bool> NestedAccepted{false};
        std::atomic<bool> NestedExecuted{false};

        TFreeRTOSExecutor<8> Executor;

        REQUIRE(Executor.Start().IsSuccess());

        REQUIRE(Executor
                    .Submit(
                        [&]()
                        {
                            NestedAccepted = Executor
                                                 .Submit(
                                                     [&]()
                                                     {
                                                         NestedExecuted = true;

                                                         Completed.Give();
                                                     })
                                                 .IsSuccess();
                        })
                    .IsSuccess());

        const bool Signaled = Completed.Take();

        REQUIRE(Executor.Stop().IsSuccess());

        CHECK(Signaled);
        CHECK(NestedAccepted.load());
        CHECK(NestedExecuted.load());
    }

    SECTION("Worker wakes after becoming idle")
    {
        FTestSemaphore Completed;

        std::atomic<size_t> Executed{0};

        TFreeRTOSExecutor<1> Executor;

        REQUIRE(Executor.Start().IsSuccess());

        for (size_t Index = 0; Index < 32; ++Index)
        {
            REQUIRE(Executor
                        .Submit(
                            [&]()
                            {
                                ++Executed;

                                Completed.Give();
                            })
                        .IsSuccess());

            REQUIRE(Completed.Take());

            CHECK(Executed.load() == Index + 1);
        }

        REQUIRE(Executor.Stop().IsSuccess());

        CHECK(Executed.load() == 32);
    }
}

TEST_CASE("FreeRTOSExecutor queue capacity", "[platform][executor][freertos]")
{
    SECTION("Full queue rejects additional tasks")
    {
        constexpr size_t Capacity = 4;

        FTestSemaphore WorkerStarted;
        FTestSemaphore ReleaseWorker;

        std::atomic<size_t> Executed{0};
        std::atomic<size_t> RejectedExecuted{0};
        std::atomic<bool> WorkerReleased{false};

        TFreeRTOSExecutor<Capacity> Executor;

        REQUIRE(Executor.Start().IsSuccess());

        REQUIRE(Executor
                    .Submit(
                        [&]()
                        {
                            WorkerStarted.Give();

                            WorkerReleased = ReleaseWorker.Take();
                        })
                    .IsSuccess());

        const bool Started = WorkerStarted.Take();

        CHECK(Started);

        if (Started)
        {
            CHECK(Executor.GetPendingCount() == 0);

            for (size_t Index = 0; Index < Capacity; ++Index)
            {
                CHECK(Executor.Submit([&]() { ++Executed; }).IsSuccess());
            }

            CHECK(Executor.GetPendingCount() == Capacity);

            CHECK_FALSE(Executor.Submit([&]() { ++RejectedExecuted; }).IsSuccess());

            CHECK(Executor.GetPendingCount() == Capacity);
        }

        ReleaseWorker.Give();

        REQUIRE(Executor.Stop().IsSuccess());

        CHECK(WorkerReleased.load());
        CHECK(Executed.load() == Capacity);
        CHECK(RejectedExecuted.load() == 0);
        CHECK(Executor.GetPendingCount() == 0);
    }

    SECTION("Capacity of one is supported")
    {
        FTestSemaphore Completed;

        std::atomic<size_t> Executed{0};

        TFreeRTOSExecutor<1> Executor;

        REQUIRE(Executor.Start().IsSuccess());

        for (size_t Index = 0; Index < 16; ++Index)
        {
            REQUIRE(Executor
                        .Submit(
                            [&]()
                            {
                                ++Executed;

                                Completed.Give();
                            })
                        .IsSuccess());

            REQUIRE(Completed.Take());
        }

        REQUIRE(Executor.Stop().IsSuccess());

        CHECK(Executor.GetCapacity() == 1);
        CHECK(Executor.GetPendingCount() == 0);
        CHECK(Executed.load() == 16);
    }
}

TEST_CASE("FreeRTOSExecutor shutdown", "[platform][executor][freertos]")
{
    SECTION("Stop drains pending tasks")
    {
        constexpr size_t TaskCount = 32;

        std::atomic<size_t> Executed{0};

        TFreeRTOSExecutor<TaskCount> Executor;

        REQUIRE(Executor.Start().IsSuccess());

        for (size_t Index = 0; Index < TaskCount; ++Index)
        {
            REQUIRE(Executor.Submit([&]() { ++Executed; }).IsSuccess());
        }

        REQUIRE(Executor.Stop().IsSuccess());

        CHECK(Executed.load() == TaskCount);
        CHECK(Executor.GetPendingCount() == 0);
        CHECK_FALSE(Executor.IsRunning());
    }

    SECTION("Destructor drains pending tasks")
    {
        constexpr size_t TaskCount = 16;

        std::atomic<size_t> Executed{0};

        {
            TFreeRTOSExecutor<TaskCount> Executor;

            REQUIRE(Executor.Start().IsSuccess());

            for (size_t Index = 0; Index < TaskCount; ++Index)
            {
                REQUIRE(Executor.Submit([&]() { ++Executed; }).IsSuccess());
            }
        }

        CHECK(Executed.load() == TaskCount);
    }

    SECTION("Stop from worker is rejected")
    {
        FTestSemaphore Completed;

        std::atomic<bool> StopRejected{false};

        TFreeRTOSExecutor<8> Executor;

        REQUIRE(Executor.Start().IsSuccess());

        REQUIRE(Executor
                    .Submit(
                        [&]()
                        {
                            StopRejected = !Executor.Stop().IsSuccess();

                            Completed.Give();
                        })
                    .IsSuccess());

        const bool Signaled = Completed.Take();

        CHECK(Signaled);
        CHECK(StopRejected.load());
        CHECK(Executor.IsRunning());

        REQUIRE(Executor.Stop().IsSuccess());
    }

    SECTION("Submission and repeated stop are rejected while stopping")
    {
        FTestSemaphore WorkerStarted;
        FTestSemaphore ReleaseWorker;

        std::atomic<bool> WorkerReleased{false};
        std::atomic<bool> StopSucceeded{false};
        std::atomic<size_t> Executed{0};

        TFreeRTOSExecutor<8> Executor;

        REQUIRE(Executor.Start().IsSuccess());

        REQUIRE(Executor
                    .Submit(
                        [&]()
                        {
                            WorkerStarted.Give();

                            WorkerReleased = ReleaseWorker.Take();
                        })
                    .IsSuccess());

        REQUIRE(WorkerStarted.Take());

        REQUIRE(Executor.Submit([&]() { ++Executed; }).IsSuccess());

        std::thread Stopper([&]() { StopSucceeded = Executor.Stop().IsSuccess(); });

        const auto StartTick = xTaskGetTickCount();

        while (Executor.IsRunning() && (xTaskGetTickCount() - StartTick) < TestTimeout)
        {
            vTaskDelay(1);
        }

        CHECK_FALSE(Executor.IsRunning());

        if (!Executor.IsRunning())
        {
            CHECK_FALSE(Executor.Submit([&]() { ++Executed; }).IsSuccess());

            CHECK_FALSE(Executor.Start().IsSuccess());
            CHECK_FALSE(Executor.Stop().IsSuccess());
        }

        ReleaseWorker.Give();

        Stopper.join();

        CHECK(StopSucceeded.load());
        CHECK(WorkerReleased.load());
        CHECK(Executed.load() == 1);
        CHECK(Executor.GetPendingCount() == 0);
        CHECK_FALSE(Executor.IsRunning());
    }
}

TEST_CASE("FreeRTOSExecutor task ownership", "[platform][executor][freertos]")
{
    SECTION("Move-only tasks are supported")
    {
        std::atomic<int> Result{0};

        TFreeRTOSExecutor<8> Executor;

        REQUIRE(Executor.Start().IsSuccess());

        auto Value = std::make_unique<int>(42);

        REQUIRE(Executor.Submit([&Result, Value = std::move(Value)]() { Result = *Value; }).IsSuccess());

        CHECK(Value == nullptr);

        REQUIRE(Executor.Stop().IsSuccess());

        CHECK(Result.load() == 42);
    }

    SECTION("Executed task resources are released")
    {
        auto Value = std::make_shared<int>(42);
        std::weak_ptr<int> Observer = Value;

        TFreeRTOSExecutor<8> Executor;

        REQUIRE(Executor.Start().IsSuccess());

        REQUIRE(Executor.Submit([Value = std::move(Value)]() { static_cast<void>(Value); }).IsSuccess());

        REQUIRE(Executor.Stop().IsSuccess());

        CHECK(Observer.expired());
    }

    SECTION("Rejected task resources are released")
    {
        auto Value = std::make_shared<int>(42);
        std::weak_ptr<int> Observer = Value;

        TFreeRTOSExecutor<8> Executor;

        CHECK_FALSE(Executor.Submit([Value = std::move(Value)]() { static_cast<void>(Value); }).IsSuccess());

        CHECK(Observer.expired());
    }
}

TEST_CASE("FreeRTOSExecutor concurrency", "[platform][executor][freertos][concurrency]")
{
    SECTION("Multiple concurrent producers")
    {
        constexpr size_t ProducerCount = 4;
        constexpr size_t TasksPerProducer = 128;
        constexpr size_t TotalTasks = ProducerCount * TasksPerProducer;

        std::array<std::atomic<size_t>, TotalTasks> ExecutionCounts{};
        std::array<std::atomic<bool>, TotalTasks> AcceptedTasks{};

        std::atomic<size_t> Accepted{0};
        std::atomic<size_t> Rejected{0};

        TFreeRTOSExecutor<32> Executor;

        REQUIRE(Executor.Start().IsSuccess());

        std::array<std::thread, ProducerCount> Producers;

        for (size_t Producer = 0; Producer < ProducerCount; ++Producer)
        {
            Producers[Producer] = std::thread(
                [&, Producer]()
                {
                    for (size_t Index = 0; Index < TasksPerProducer; ++Index)
                    {
                        const size_t TaskId = Producer * TasksPerProducer + Index;

                        const auto Result = Executor.Submit([&, TaskId]() { ++ExecutionCounts[TaskId]; });

                        if (Result)
                        {
                            AcceptedTasks[TaskId] = true;

                            ++Accepted;
                        }
                        else
                        {
                            ++Rejected;
                        }
                    }
                });
        }

        for (auto& Producer : Producers)
        {
            Producer.join();
        }

        REQUIRE(Executor.Stop().IsSuccess());

        size_t Executed = 0;

        for (size_t Index = 0; Index < TotalTasks; ++Index)
        {
            const size_t Count = ExecutionCounts[Index].load();
            const size_t Expected = AcceptedTasks[Index].load() ? 1 : 0;

            CHECK(Count == Expected);

            Executed += Count;
        }

        CHECK(Accepted.load() > 0);
        CHECK(Accepted.load() + Rejected.load() == TotalTasks);
        CHECK(Executed == Accepted.load());
        CHECK(Executor.GetPendingCount() == 0);
    }

    SECTION("Concurrent submission and stopping")
    {
        constexpr size_t Iterations = 16;
        constexpr size_t TaskCount = 128;

        for (size_t Iteration = 0; Iteration < Iterations; ++Iteration)
        {
            FTestSemaphore ProducerStarted;

            std::atomic<size_t> Accepted{0};
            std::atomic<size_t> Rejected{0};
            std::atomic<size_t> Executed{0};

            TFreeRTOSExecutor<32> Executor;

            REQUIRE(Executor.Start().IsSuccess());

            std::thread Producer(
                [&]()
                {
                    ProducerStarted.Give();

                    for (size_t Index = 0; Index < TaskCount; ++Index)
                    {
                        const auto Result = Executor.Submit([&]() { ++Executed; });

                        if (Result) { ++Accepted; }
                        else
                        {
                            ++Rejected;
                        }
                    }
                });

            const bool Started = ProducerStarted.Take();

            const auto StopResult = Executor.Stop();

            Producer.join();

            REQUIRE(Started);
            REQUIRE(StopResult.IsSuccess());

            CHECK(Accepted.load() + Rejected.load() == TaskCount);
            CHECK(Executed.load() == Accepted.load());
            CHECK(Executor.GetPendingCount() == 0);
            CHECK_FALSE(Executor.IsRunning());
        }
    }

    SECTION("Concurrent start allows only one successful operation")
    {
        constexpr size_t ThreadCount = 4;

        std::atomic<size_t> Succeeded{0};
        std::atomic<size_t> Failed{0};

        TFreeRTOSExecutor<8> Executor;

        std::array<std::thread, ThreadCount> Threads;

        for (auto& Thread : Threads)
        {
            Thread = std::thread(
                [&]()
                {
                    if (Executor.Start()) { ++Succeeded; }
                    else
                    {
                        ++Failed;
                    }
                });
        }

        for (auto& Thread : Threads)
        {
            Thread.join();
        }

        CHECK(Succeeded.load() == 1);
        CHECK(Failed.load() == ThreadCount - 1);
        CHECK(Executor.IsRunning());

        REQUIRE(Executor.Stop().IsSuccess());
    }
}

TEST_CASE("FreeRTOSExecutor core affinity", "[platform][executor][freertos]")
{
    SECTION("Executor respects explicit core affinity")
    {
        for (BaseType_t CoreId = 0; CoreId < configNUMBER_OF_CORES; ++CoreId)
        {
            std::atomic<BaseType_t> ExecutedCore{-1};

            TFreeRTOSExecutor<8> Executor;

            FFreeRTOSExecutorConfig Config;
            Config.CoreId = CoreId;

            REQUIRE(Executor.Start(Config).IsSuccess());

            REQUIRE(Executor.Submit([&]() { ExecutedCore = xPortGetCoreID(); }).IsSuccess());

            REQUIRE(Executor.Stop().IsSuccess());

            CHECK(ExecutedCore.load() == CoreId);
        }
    }

    SECTION("Executor supports no core affinity")
    {
        std::atomic<BaseType_t> ExecutedCore{-1};

        TFreeRTOSExecutor<8> Executor;

        FFreeRTOSExecutorConfig Config;
        Config.CoreId = tskNO_AFFINITY;

        REQUIRE(Executor.Start(Config).IsSuccess());

        REQUIRE(Executor.Submit([&]() { ExecutedCore = xPortGetCoreID(); }).IsSuccess());

        REQUIRE(Executor.Stop().IsSuccess());

        CHECK(ExecutedCore.load() >= 0);
        CHECK(ExecutedCore.load() < configNUMBER_OF_CORES);
    }
}
