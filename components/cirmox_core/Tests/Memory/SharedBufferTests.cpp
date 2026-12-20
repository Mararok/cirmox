// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0


#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <Cirmox/Memory/HeapAllocator.h>
#include <Cirmox/Memory/SharedBuffer.h>
#include <Cirmox/Memory/UniqueBuffer.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

using namespace Cirmox;

static_assert(std::is_nothrow_copy_constructible_v<FSharedBuffer>);
static_assert(std::is_nothrow_copy_assignable_v<FSharedBuffer>);
static_assert(std::is_nothrow_move_constructible_v<FSharedBuffer>);
static_assert(std::is_nothrow_move_assignable_v<FSharedBuffer>);

static_assert(std::is_same_v<decltype(std::declval<FSharedBuffer&>().GetData()), const uint8_t*>);

TEST_CASE (



"SharedBuffer creation"
,
"[memory][buffer][shared]"
)
{
    FHeapAllocator Allocator;

    SECTION("Default constructed buffer is invalid")
    {
        FSharedBuffer Buffer;

        REQUIRE_FALSE(Buffer.IsValid());
        REQUIRE(Buffer.IsEmpty());
        REQUIRE(Buffer.GetData() == nullptr);
        REQUIRE(Buffer.GetSize() == 0);
        REQUIRE(Buffer.GetCapacity() == 0);
        REQUIRE(Buffer.GetRefCount() == 0);
        REQUIRE(Buffer.GetView().empty());
    }

    SECTION("Freeze transfers ownership without allocation")
    {
        auto Result = FUniqueBuffer::Create(Allocator, 128);

        REQUIRE(Result.IsSuccess());

        auto Unique = std::move(Result.GetValue());

        Unique.GetData()[0] = 42;

        REQUIRE(Unique.SetSize(1).IsSuccess());

        const auto* Data = Unique.GetData();

        auto Shared = std::move(Unique).Freeze();

        REQUIRE_FALSE(Unique.IsValid());

        REQUIRE(Shared.IsValid());
        REQUIRE_FALSE(Shared.IsEmpty());
        REQUIRE(Shared.GetData() == Data);
        REQUIRE(Shared.GetData()[0] == 42);
        REQUIRE(Shared.GetSize() == 1);
        REQUIRE(Shared.GetCapacity() == 128);
        REQUIRE(Shared.GetRefCount() == 1);

        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 1);
    }

    SECTION("Freeze preserves alignment")
    {
        const size_t Alignment = GENERATE(1, 4, 8, 16, 32, 64, 128, 256);

        auto Result = FUniqueBuffer::Create(Allocator, 128, Alignment);

        REQUIRE(Result.IsSuccess());

        auto Unique = std::move(Result.GetValue());

        const auto* Data = Unique.GetData();

        auto Shared = std::move(Unique).Freeze();

        REQUIRE(Shared.GetData() == Data);
        REQUIRE(reinterpret_cast<uintptr_t>(Shared.GetData()) % Alignment == 0);
    }

    SECTION("Freeze preserves empty valid buffer")
    {
        auto Result = FUniqueBuffer::Create(Allocator, 128);

        REQUIRE(Result.IsSuccess());

        auto Unique = std::move(Result.GetValue());
        auto Shared = std::move(Unique).Freeze();

        REQUIRE(Shared.IsValid());
        REQUIRE(Shared.IsEmpty());
        REQUIRE(Shared.GetSize() == 0);
        REQUIRE(Shared.GetCapacity() == 128);
        REQUIRE(Shared.GetRefCount() == 1);
    }

    SECTION("Freezing invalid buffer produces invalid shared buffer")
    {
        FUniqueBuffer Unique;

        auto Shared = std::move(Unique).Freeze();

        REQUIRE_FALSE(Shared.IsValid());
        REQUIRE(Shared.GetRefCount() == 0);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 0);
    }
}

TEST_CASE (



"SharedBuffer copy semantics"
,
"[memory][buffer][shared][ownership]"
)
{
    FHeapAllocator Allocator;

    auto Result = FUniqueBuffer::Create(Allocator, 128);

    REQUIRE(Result.IsSuccess());

    auto Unique = std::move(Result.GetValue());

    Unique.GetData()[0] = 42;

    REQUIRE(Unique.SetSize(1).IsSuccess());

    auto Shared = std::move(Unique).Freeze();

    SECTION("Copy construction retains storage")
    {
        FSharedBuffer Copy(Shared);

        REQUIRE(Shared.GetRefCount() == 2);
        REQUIRE(Copy.GetRefCount() == 2);
        REQUIRE(Copy.GetData() == Shared.GetData());
        REQUIRE(Copy.GetData()[0] == 42);

        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 1);
    }

    SECTION("Copy assignment retains storage")
    {
        FSharedBuffer Copy;

        Copy = Shared;

        REQUIRE(Shared.GetRefCount() == 2);
        REQUIRE(Copy.GetRefCount() == 2);
        REQUIRE(Copy.GetData() == Shared.GetData());
    }

    SECTION("Copy assignment releases previous storage")
    {
        auto OtherResult = FUniqueBuffer::Create(Allocator, 256);

        REQUIRE(OtherResult.IsSuccess());

        auto OtherUnique = std::move(OtherResult.GetValue());
        auto Other = std::move(OtherUnique).Freeze();

        REQUIRE(Allocator.GetStats()->AllocationCount == 2);

        Other = Shared;

        REQUIRE(Other.GetData() == Shared.GetData());
        REQUIRE(Shared.GetRefCount() == 2);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
    }

    SECTION("Copy assignment between owners of same storage")
    {
        auto Copy = Shared;

        REQUIRE(Shared.GetRefCount() == 2);

        Copy = Shared;

        REQUIRE(Shared.GetRefCount() == 2);
        REQUIRE(Copy.GetRefCount() == 2);
    }

    SECTION("Self copy assignment preserves reference count")
    {
        const auto& Alias = Shared;

        Shared = Alias;

        REQUIRE(Shared.IsValid());
        REQUIRE(Shared.GetRefCount() == 1);
    }

    SECTION("Copying invalid buffer is safe")
    {
        FSharedBuffer Empty;
        FSharedBuffer Copy(Empty);

        REQUIRE_FALSE(Copy.IsValid());
        REQUIRE(Copy.GetRefCount() == 0);
    }

    SECTION("Assigning invalid buffer releases storage")
    {
        FSharedBuffer Empty;

        Shared = Empty;

        REQUIRE_FALSE(Shared.IsValid());
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
    }

    SECTION("Multiple copies share single allocation")
    {
        constexpr size_t CopyCount = 128;

        std::vector<FSharedBuffer> Copies;
        Copies.reserve(CopyCount);

        for (size_t Index = 0; Index < CopyCount; ++Index)
        {
            Copies.emplace_back(Shared);
        }

        REQUIRE(Shared.GetRefCount() == CopyCount + 1);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 1);

        Copies.clear();

        REQUIRE(Shared.GetRefCount() == 1);
    }
}

TEST_CASE (



"SharedBuffer move semantics"
,
"[memory][buffer][shared][ownership]"
)
{
    FHeapAllocator Allocator;

    auto Result = FUniqueBuffer::Create(Allocator, 128);

    REQUIRE(Result.IsSuccess());

    auto Unique = std::move(Result.GetValue());
    auto Shared = std::move(Unique).Freeze();

    SECTION("Move construction transfers reference")
    {
        auto* Data = Shared.GetData();

        FSharedBuffer Target(std::move(Shared));

        REQUIRE_FALSE(Shared.IsValid());
        REQUIRE(Shared.GetRefCount() == 0);

        REQUIRE(Target.GetData() == Data);
        REQUIRE(Target.GetRefCount() == 1);
    }

    SECTION("Move assignment transfers reference")
    {
        FSharedBuffer Target;

        Target = std::move(Shared);

        REQUIRE_FALSE(Shared.IsValid());
        REQUIRE(Target.IsValid());
        REQUIRE(Target.GetRefCount() == 1);
    }

    SECTION("Move assignment releases previous storage")
    {
        auto OtherResult = FUniqueBuffer::Create(Allocator, 256);

        REQUIRE(OtherResult.IsSuccess());

        auto OtherUnique = std::move(OtherResult.GetValue());
        auto Other = std::move(OtherUnique).Freeze();

        Other = std::move(Shared);

        REQUIRE_FALSE(Shared.IsValid());
        REQUIRE(Other.GetCapacity() == 128);
        REQUIRE(Other.GetRefCount() == 1);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
    }

    SECTION("Move assignment between owners of same storage")
    {
        auto Copy = Shared;

        REQUIRE(Shared.GetRefCount() == 2);

        Shared = std::move(Copy);

        REQUIRE_FALSE(Copy.IsValid());
        REQUIRE(Shared.IsValid());
        REQUIRE(Shared.GetRefCount() == 1);
    }

    SECTION("Self move assignment preserves reference")
    {
        auto& Alias = Shared;

        Shared = std::move(Alias);

        REQUIRE(Shared.IsValid());
        REQUIRE(Shared.GetRefCount() == 1);
    }
}

TEST_CASE (



"SharedBuffer storage lifetime"
,
"[memory][buffer][shared][lifetime]"
)
{
    FHeapAllocator Allocator;

    SECTION("Storage survives destruction of original owner")
    {
        FSharedBuffer Survivor;

        {
            auto Result = FUniqueBuffer::Create(Allocator, 128);

            REQUIRE(Result.IsSuccess());

            auto Unique = std::move(Result.GetValue());

            Unique.GetData()[0] = 42;

            REQUIRE(Unique.SetSize(1).IsSuccess());

            auto Shared = std::move(Unique).Freeze();

            Survivor = Shared;

            REQUIRE(Shared.GetRefCount() == 2);
        }

        REQUIRE(Survivor.IsValid());
        REQUIRE(Survivor.GetRefCount() == 1);
        REQUIRE(Survivor.GetData()[0] == 42);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
    }

    SECTION("Storage is released only after last reference")
    {
        auto Result = FUniqueBuffer::Create(Allocator, 128);

        REQUIRE(Result.IsSuccess());

        auto Unique = std::move(Result.GetValue());

        auto A = std::move(Unique).Freeze();
        auto B = A;
        auto C = B;

        REQUIRE(A.GetRefCount() == 3);

        A.Reset();

        REQUIRE(B.GetRefCount() == 2);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);

        B.Reset();

        REQUIRE(C.GetRefCount() == 1);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);

        C.Reset();

        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }

    SECTION("Repeated reset is safe")
    {
        auto Result = FUniqueBuffer::Create(Allocator, 128);

        REQUIRE(Result.IsSuccess());

        auto Unique = std::move(Result.GetValue());
        auto Shared = std::move(Unique).Freeze();

        Shared.Reset();
        Shared.Reset();

        REQUIRE_FALSE(Shared.IsValid());
        REQUIRE(Shared.GetRefCount() == 0);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }
}

TEST_CASE (



"SharedBuffer concurrent ownership"
,
"[memory][buffer][shared][concurrency][host]"
)
{
    FHeapAllocator Allocator;

    constexpr size_t ThreadCount = 4;
    constexpr size_t Iterations = 10000;
    constexpr size_t Capacity = 128;

    auto Result = FUniqueBuffer::Create(Allocator, Capacity, 64);

    REQUIRE(Result.IsSuccess());

    auto Unique = std::move(Result.GetValue());

    std::fill_n(Unique.GetData(), Capacity, uint8_t{42});

    REQUIRE(Unique.SetSize(Capacity).IsSuccess());

    auto Shared = std::move(Unique).Freeze();

    SECTION("Concurrent copies preserve data and reference count")
    {
        std::atomic<bool> Success{true};

        {
            std::array<std::jthread, ThreadCount> Threads;

            for (auto& Thread : Threads)
            {
                Thread = std::jthread(
                    [&]
                    {
                        for (size_t Index = 0; Index < Iterations; ++Index)
                        {
                            FSharedBuffer Copy = Shared;
                            FSharedBuffer Another = Copy;

                            if (Another.GetSize() != Capacity || Another.GetData() != Shared.GetData())
                            {
                                Success.store(false, std::memory_order_relaxed);

                                return;
                            }

                            for (const auto Value : Another.GetView())
                            {
                                if (Value != 42)
                                {
                                    Success.store(false, std::memory_order_relaxed);

                                    return;
                                }
                            }
                        }
                    });
            }
        }

        REQUIRE(Success.load(std::memory_order_relaxed));
        REQUIRE(Shared.GetRefCount() == 1);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 1);
    }

    SECTION("Last reference can be released by another thread")
    {
        {
            std::jthread Thread([Buffer = std::move(Shared)]() mutable { Buffer.Reset(); });
        }

        REQUIRE_FALSE(Shared.IsValid());
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }

    SECTION("Independent owners can release concurrently")
    {
        std::array<FSharedBuffer, ThreadCount> Owners;

        for (auto& Owner : Owners)
        {
            Owner = Shared;
        }

        REQUIRE(Shared.GetRefCount() == ThreadCount + 1);

        Shared.Reset();

        {
            std::array<std::jthread, ThreadCount> Threads;

            for (size_t Index = 0; Index < ThreadCount; ++Index)
            {
                Threads[Index] = std::jthread([Buffer = std::move(Owners[Index])]() mutable { Buffer.Reset(); });
            }
        }

        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }
}
