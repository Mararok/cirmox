// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <Cirmox/Memory/HeapAllocator.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <limits>
#include <thread>

using namespace Cirmox;

TEST_CASE("HeapAllocator allocation", "[memory][allocator][heap]")
{
    FHeapAllocator Allocator;

    SECTION("Allocates and releases memory")
    {
        auto* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);
        REQUIRE(Allocator.GetStats()->UsedBytes == 128);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);

        std::memset(Pointer, 0xAB, 128);

        Allocator.Deallocate(Pointer);

        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 1);
    }

    SECTION("Rejects zero size")
    {
        REQUIRE(Allocator.Allocate(0) == nullptr);
        REQUIRE(Allocator.GetStats()->FailedAllocations == 1);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 0);
    }

    SECTION("Accepts null deallocation")
    {
        Allocator.Deallocate(nullptr);

        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->FailedAllocations == 0);
    }

    SECTION("Rejects invalid alignment")
    {
        const size_t Alignment = GENERATE(0, 3, 5, 7, 24, 63);

        CAPTURE(Alignment);

        REQUIRE(Allocator.Allocate(128, Alignment) == nullptr);
        REQUIRE(Allocator.GetStats()->FailedAllocations == 1);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }

    SECTION("Rejects allocation size overflow")
    {
        constexpr auto MaxSize = std::numeric_limits<size_t>::max();

        REQUIRE(Allocator.Allocate(MaxSize) == nullptr);
        REQUIRE(Allocator.Allocate(MaxSize - 1, 256) == nullptr);

        REQUIRE(Allocator.GetStats()->FailedAllocations == 2);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }

    SECTION("Allocates independent memory blocks")
    {
        auto* A = static_cast<uint8_t*>(Allocator.Allocate(128));
        auto* B = static_cast<uint8_t*>(Allocator.Allocate(128));

        REQUIRE(A != nullptr);
        REQUIRE(B != nullptr);
        REQUIRE(A != B);

        std::memset(A, 0xAA, 128);
        std::memset(B, 0xBB, 128);

        for (size_t Index = 0; Index < 128; ++Index)
        {
            REQUIRE(A[Index] == 0xAA);
            REQUIRE(B[Index] == 0xBB);
        }

        Allocator.Deallocate(A);
        Allocator.Deallocate(B);

        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
    }
}

TEST_CASE(


    "HeapAllocator alignment"
    ,
    "[memory][allocator][heap]"
    )
{
    FHeapAllocator Allocator;

    SECTION("Provides default alignment")
    {
        const size_t Size = GENERATE(1, 3, 7, 16, 63, 128, 255);

        CAPTURE(Size);

        auto* Pointer = Allocator.Allocate(Size);

        REQUIRE(Pointer != nullptr);
        REQUIRE(reinterpret_cast<uintptr_t>(Pointer) % IAllocator::DefaultAlignment == 0);

        std::memset(Pointer, 0xAB, Size);

        Allocator.Deallocate(Pointer);

        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }

    SECTION("Provides custom alignment")
    {
        const size_t Alignment = GENERATE(1, 2, 4, 8, 16, 32, 64, 128, 256);
        const size_t Size = GENERATE(1, 3, 7, 16, 63, 128, 255);

        CAPTURE(Alignment, Size);

        auto* Pointer = Allocator.Allocate(Size, Alignment);

        REQUIRE(Pointer != nullptr);
        REQUIRE(reinterpret_cast<uintptr_t>(Pointer) % Alignment == 0);

        std::memset(Pointer, 0xAB, Size);

        Allocator.Deallocate(Pointer);

        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 1);
    }

    SECTION("Provides large alignment")
    {
        const size_t Alignment = GENERATE(512, 1024, 2048, 4096);

        CAPTURE(Alignment);

        auto* Pointer = Allocator.Allocate(128, Alignment);

        REQUIRE(Pointer != nullptr);
        REQUIRE(reinterpret_cast<uintptr_t>(Pointer) % Alignment == 0);

        std::memset(Pointer, 0xAB, 128);

        Allocator.Deallocate(Pointer);

        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }
}

TEST_CASE("HeapAllocator statistics","[memory][allocator][heap]")
{
    FHeapAllocator Allocator;

    SECTION("Reports initial state")
    {
        const auto Stats = Allocator.GetStats();

        REQUIRE(Stats.has_value());
        REQUIRE(Stats->Capacity == 0);
        REQUIRE(Stats->UsedBytes == 0);
        REQUIRE(Stats->FreeBytes == 0);
        REQUIRE(Stats->PeakUsedBytes == 0);
        REQUIRE(Stats->LargestFreeBlock == 0);
        REQUIRE(Stats->AllocationCount == 0);
        REQUIRE(Stats->TotalAllocations == 0);
        REQUIRE(Stats->FailedAllocations == 0);
    }

    SECTION("Tracks active allocations")
    {
        auto* A = Allocator.Allocate(128);
        auto* B = Allocator.Allocate(256);

        REQUIRE(A != nullptr);
        REQUIRE(B != nullptr);

        REQUIRE(Allocator.GetStats()->UsedBytes == 384);
        REQUIRE(Allocator.GetStats()->AllocationCount == 2);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 2);

        Allocator.Deallocate(A);

        REQUIRE(Allocator.GetStats()->UsedBytes == 256);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 2);

        Allocator.Deallocate(B);

        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 2);
    }

    SECTION("Tracks peak memory usage")
    {
        auto* A = Allocator.Allocate(128);
        auto* B = Allocator.Allocate(256);

        REQUIRE(A != nullptr);
        REQUIRE(B != nullptr);

        REQUIRE(Allocator.GetStats()->UsedBytes == 384);
        REQUIRE(Allocator.GetStats()->PeakUsedBytes == 384);

        Allocator.Deallocate(A);

        REQUIRE(Allocator.GetStats()->UsedBytes == 256);
        REQUIRE(Allocator.GetStats()->PeakUsedBytes == 384);

        auto* C = Allocator.Allocate(512);

        REQUIRE(C != nullptr);
        REQUIRE(Allocator.GetStats()->UsedBytes == 768);
        REQUIRE(Allocator.GetStats()->PeakUsedBytes == 768);

        Allocator.Deallocate(B);
        Allocator.Deallocate(C);

        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
        REQUIRE(Allocator.GetStats()->PeakUsedBytes == 768);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 3);
    }

    SECTION("Tracks failed allocations independently")
    {
        auto* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        REQUIRE(Allocator.Allocate(0) == nullptr);
        REQUIRE(Allocator.Allocate(128, 3) == nullptr);

        REQUIRE(Allocator.GetStats()->UsedBytes == 128);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 1);
        REQUIRE(Allocator.GetStats()->FailedAllocations == 2);

        Allocator.Deallocate(Pointer);

        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->FailedAllocations == 2);
    }

    SECTION("Maintains independent allocator statistics")
    {
        FHeapAllocator OtherAllocator;

        auto* A = Allocator.Allocate(128);
        auto* B = OtherAllocator.Allocate(256);

        REQUIRE(A != nullptr);
        REQUIRE(B != nullptr);

        REQUIRE(Allocator.GetStats()->UsedBytes == 128);
        REQUIRE(OtherAllocator.GetStats()->UsedBytes == 256);

        Allocator.Deallocate(A);

        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
        REQUIRE(OtherAllocator.GetStats()->UsedBytes == 256);

        OtherAllocator.Deallocate(B);

        REQUIRE(OtherAllocator.GetStats()->UsedBytes == 0);
    }
}

TEST_CASE("HeapAllocator zeroed allocation","[memory][allocator][heap]")
{
    FHeapAllocator Allocator;

    SECTION("Allocates zeroed memory")
    {
        const size_t Size = GENERATE(1, 16, 128, 256, 1024);

        CAPTURE(Size);

        auto* Pointer = static_cast<uint8_t*>(Allocator.AllocateZeroed(Size));

        REQUIRE(Pointer != nullptr);

        bool AllZero = true;

        for (size_t Index = 0; Index < Size; ++Index)
        {
            AllZero &= Pointer[Index] == 0;
        }

        Allocator.Deallocate(Pointer);

        REQUIRE(AllZero);
        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }

    SECTION("Allocates aligned zeroed memory")
    {
        const size_t Alignment = GENERATE(8, 16, 32, 64, 128, 256);
        constexpr size_t Size = 255;

        CAPTURE(Alignment);

        auto* Pointer = static_cast<uint8_t*>(Allocator.AllocateZeroed(Size, Alignment));

        REQUIRE(Pointer != nullptr);
        REQUIRE(reinterpret_cast<uintptr_t>(Pointer) % Alignment == 0);

        bool AllZero = true;

        for (size_t Index = 0; Index < Size; ++Index)
        {
            AllZero &= Pointer[Index] == 0;
        }

        Allocator.Deallocate(Pointer);

        REQUIRE(AllZero);
        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }

    SECTION("Rejects invalid zeroed allocation")
    {
        REQUIRE(Allocator.AllocateZeroed(0) == nullptr);
        REQUIRE(Allocator.AllocateZeroed(128, 3) == nullptr);

        REQUIRE(Allocator.GetStats()->FailedAllocations == 2);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
    }
}

TEST_CASE("HeapAllocator concurrency","[memory][allocator][heap][concurrency]")
{
    FHeapAllocator Allocator;

    SECTION("Supports concurrent allocations and deallocations")
    {
        constexpr size_t ThreadCount = 4;
        constexpr size_t Iterations = 10000;
        constexpr size_t AllocationSize = 128;

        std::atomic<bool> Failed{false};

        {
            std::array<std::jthread, ThreadCount> Threads;

            for (auto& Thread : Threads)
            {
                Thread = std::jthread(
                    [&]()
                    {
                        for (size_t Index = 0; Index < Iterations; ++Index)
                        {
                            auto* Pointer = Allocator.Allocate(AllocationSize);

                            if (!Pointer)
                            {
                                Failed.store(true, std::memory_order_relaxed);
                                return;
                            }

                            std::memset(Pointer, 0xAB, AllocationSize);

                            Allocator.Deallocate(Pointer);
                        }
                    });
            }
        }

        const auto Stats = Allocator.GetStats();

        REQUIRE_FALSE(Failed.load(std::memory_order_relaxed));
        REQUIRE(Stats.has_value());
        REQUIRE(Stats->UsedBytes == 0);
        REQUIRE(Stats->AllocationCount == 0);
        REQUIRE(Stats->FailedAllocations == 0);
        REQUIRE(Stats->TotalAllocations == ThreadCount * Iterations);
        REQUIRE(Stats->PeakUsedBytes >= AllocationSize);
        REQUIRE(Stats->PeakUsedBytes <= ThreadCount * AllocationSize);
    }

    SECTION("Supports deallocation from another thread")
    {
        constexpr size_t AllocationCount = 128;
        constexpr size_t AllocationSize = 256;

        std::array<void*, AllocationCount> Pointers{};

        for (auto& Pointer : Pointers)
        {
            Pointer = Allocator.Allocate(AllocationSize);

            REQUIRE(Pointer != nullptr);

            std::memset(Pointer, 0xAB, AllocationSize);
        }

        REQUIRE(Allocator.GetStats()->AllocationCount == AllocationCount);
        REQUIRE(Allocator.GetStats()->UsedBytes == AllocationCount * AllocationSize);

        {
            std::jthread Worker(
                [&]()
                {
                    for (auto* Pointer : Pointers)
                    {
                        Allocator.Deallocate(Pointer);
                    }
                });
        }

        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->TotalAllocations == AllocationCount);
    }

    SECTION("Supports concurrent deallocation of independent blocks")
    {
        constexpr size_t ThreadCount = 4;
        constexpr size_t BlocksPerThread = 128;
        constexpr size_t AllocationSize = 64;
        constexpr size_t TotalBlocks = ThreadCount * BlocksPerThread;

        std::array<void*, TotalBlocks> Pointers{};

        for (auto& Pointer : Pointers)
        {
            Pointer = Allocator.Allocate(AllocationSize);

            REQUIRE(Pointer != nullptr);
        }

        REQUIRE(Allocator.GetStats()->AllocationCount == TotalBlocks);

        {
            std::array<std::jthread, ThreadCount> Threads;

            for (size_t Index = 0; Index < ThreadCount; ++Index)
            {
                Threads[Index] = std::jthread(
                    [&, Index]()
                    {
                        const size_t Begin = Index * BlocksPerThread;
                        const size_t End = Begin + BlocksPerThread;

                        for (size_t Block = Begin; Block < End; ++Block)
                        {
                            Allocator.Deallocate(Pointers[Block]);
                        }
                    });
            }
        }

        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->TotalAllocations == TotalBlocks);
        REQUIRE(Allocator.GetStats()->PeakUsedBytes == TotalBlocks * AllocationSize);
    }
}
