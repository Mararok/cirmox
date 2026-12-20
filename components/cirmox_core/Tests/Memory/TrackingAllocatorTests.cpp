// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include <Cirmox/Memory/FaultInjectionAllocator.h>
#include <Cirmox/Memory/HeapAllocator.h>
#include <Cirmox/Memory/TrackingAllocator.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <limits>

using namespace Cirmox;

TEST_CASE("TrackingAllocator", "[core][memory][tracking]")
{
    FHeapAllocator HeapAllocator;
    FFaultInjectionAllocator FaultAllocator(HeapAllocator);
    FTrackingAllocator Allocator(FaultAllocator);

    SECTION("Initial statistics are empty")
    {
        const auto Stats = Allocator.GetStats();

        REQUIRE(Stats.has_value());

        CHECK(Stats->UsedBytes == 0);
        CHECK(Stats->PeakUsedBytes == 0);
        CHECK(Stats->AllocationCount == 0);
        CHECK(Stats->TotalAllocations == 0);
        CHECK(Stats->FailedAllocations == 0);
        CHECK(Allocator.GetTotalDeallocations() == 0);
        CHECK_FALSE(Allocator.HasActiveAllocations());
    }

    SECTION("Single allocation updates statistics")
    {
        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        const auto Stats = Allocator.GetStats();

        CHECK(Stats->UsedBytes == 128);
        CHECK(Stats->PeakUsedBytes == 128);
        CHECK(Stats->AllocationCount == 1);
        CHECK(Stats->TotalAllocations == 1);
        CHECK(Stats->FailedAllocations == 0);
        CHECK(Allocator.HasActiveAllocations());

        Allocator.Deallocate(Pointer);

        CHECK(Allocator.GetStats()->UsedBytes == 0);
        CHECK(Allocator.GetStats()->PeakUsedBytes == 128);
        CHECK(Allocator.GetStats()->AllocationCount == 0);
        CHECK(Allocator.GetStats()->TotalAllocations == 1);
        CHECK(Allocator.GetTotalDeallocations() == 1);
    }

    SECTION("Multiple allocations update statistics")
    {
        void* First = Allocator.Allocate(64);
        void* Second = Allocator.Allocate(128);
        void* Third = Allocator.Allocate(256);

        REQUIRE(First != nullptr);
        REQUIRE(Second != nullptr);
        REQUIRE(Third != nullptr);

        CHECK(Allocator.GetStats()->UsedBytes == 448);
        CHECK(Allocator.GetStats()->PeakUsedBytes == 448);
        CHECK(Allocator.GetStats()->AllocationCount == 3);
        CHECK(Allocator.GetStats()->TotalAllocations == 3);

        Allocator.Deallocate(Second);

        CHECK(Allocator.GetStats()->UsedBytes == 320);
        CHECK(Allocator.GetStats()->AllocationCount == 2);
        CHECK(Allocator.GetTotalDeallocations() == 1);

        Allocator.Deallocate(First);
        Allocator.Deallocate(Third);

        CHECK(Allocator.GetStats()->PeakUsedBytes == 448);
        CHECK(Allocator.GetTotalDeallocations() == 3);
    }

    SECTION("Peak usage remains unchanged after smaller allocations")
    {
        void* First = Allocator.Allocate(256);

        REQUIRE(First != nullptr);

        Allocator.Deallocate(First);

        void* Second = Allocator.Allocate(64);

        REQUIRE(Second != nullptr);

        CHECK(Allocator.GetStats()->UsedBytes == 64);
        CHECK(Allocator.GetStats()->PeakUsedBytes == 256);

        Allocator.Deallocate(Second);
    }

    SECTION("Peak usage increases when previous peak is exceeded")
    {
        void* First = Allocator.Allocate(128);

        REQUIRE(First != nullptr);

        Allocator.Deallocate(First);

        void* Second = Allocator.Allocate(256);

        REQUIRE(Second != nullptr);

        CHECK(Allocator.GetStats()->PeakUsedBytes == 256);

        Allocator.Deallocate(Second);
    }

    SECTION("Allocation respects requested alignment")
    {
        constexpr std::array<size_t, 9> Alignments{1, 2, 4, 8, 16, 32, 64, 128, 256};

        for (const size_t Alignment : Alignments)
        {
            CAPTURE(Alignment);

            void* Pointer = Allocator.Allocate(37, Alignment);

            REQUIRE(Pointer != nullptr);

            CHECK(reinterpret_cast<uintptr_t>(Pointer) % Alignment == 0);
            CHECK(Allocator.GetStats()->UsedBytes == 37);

            Allocator.Deallocate(Pointer);
        }

        CHECK(Allocator.GetStats()->TotalAllocations == Alignments.size());
        CHECK(Allocator.GetTotalDeallocations() == Alignments.size());
    }

    SECTION("Allocated memory is writable")
    {
        constexpr size_t Size = 257;

        auto* Pointer = static_cast<uint8_t*>(Allocator.Allocate(Size));

        REQUIRE(Pointer != nullptr);

        std::memset(Pointer, 0xAB, Size);

        for (size_t Index = 0; Index < Size; ++Index)
        {
            CHECK(Pointer[Index] == 0xAB);
        }

        Allocator.Deallocate(Pointer);
    }

    SECTION("Zeroed allocation initializes memory")
    {
        constexpr size_t Size = 128;

        auto* Pointer = static_cast<uint8_t*>(Allocator.AllocateZeroed(Size));

        REQUIRE(Pointer != nullptr);

        for (size_t Index = 0; Index < Size; ++Index)
        {
            CHECK(Pointer[Index] == 0);
        }

        CHECK(Allocator.GetStats()->UsedBytes == Size);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Zero size allocation is rejected")
    {
        CHECK(Allocator.Allocate(0) == nullptr);
        CHECK(Allocator.GetStats()->FailedAllocations == 1);
        CHECK(Allocator.GetStats()->TotalAllocations == 0);
    }

    SECTION("Invalid alignment is rejected")
    {
        constexpr std::array<size_t, 5> Alignments{0, 3, 5, 6, 24};

        for (const size_t Alignment : Alignments)
        {
            CAPTURE(Alignment);

            CHECK(Allocator.Allocate(128, Alignment) == nullptr);
        }

        CHECK(Allocator.GetStats()->FailedAllocations == Alignments.size());
        CHECK(Allocator.GetStats()->TotalAllocations == 0);
    }

    SECTION("Allocation size overflow is rejected")
    {
        constexpr size_t MaxSize = std::numeric_limits<size_t>::max();

        CHECK(Allocator.Allocate(MaxSize) == nullptr);
        CHECK(Allocator.GetStats()->FailedAllocations == 1);
        CHECK(Allocator.GetStats()->TotalAllocations == 0);
    }

    SECTION("Underlying allocation failure updates statistics")
    {
        FaultAllocator.SetFailAllocations(true);

        CHECK(Allocator.Allocate(128) == nullptr);
        CHECK(Allocator.GetStats()->FailedAllocations == 1);
        CHECK(Allocator.GetStats()->TotalAllocations == 0);
        CHECK(Allocator.GetStats()->PeakUsedBytes == 0);
    }

    SECTION("Failed allocation does not affect existing allocations")
    {
        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        FaultAllocator.FailNextAllocation();

        CHECK(Allocator.Allocate(256) == nullptr);
        CHECK(Allocator.GetStats()->UsedBytes == 128);
        CHECK(Allocator.GetStats()->PeakUsedBytes == 128);
        CHECK(Allocator.GetStats()->AllocationCount == 1);
        CHECK(Allocator.GetStats()->TotalAllocations == 1);
        CHECK(Allocator.GetStats()->FailedAllocations == 1);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Allocator recovers after allocation failure")
    {
        FaultAllocator.FailNextAllocation();

        CHECK(Allocator.Allocate(128) == nullptr);

        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        CHECK(Allocator.GetStats()->FailedAllocations == 1);
        CHECK(Allocator.GetStats()->TotalAllocations == 1);
        CHECK(Allocator.GetStats()->AllocationCount == 1);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Null deallocation does not affect statistics")
    {
        Allocator.Deallocate(nullptr);

        CHECK(Allocator.GetStats()->TotalAllocations == 0);
        CHECK(Allocator.GetStats()->FailedAllocations == 0);
        CHECK(Allocator.GetTotalDeallocations() == 0);
    }

    SECTION("Underlying allocator is accessible")
    { CHECK(&Allocator.GetAllocator() == &FaultAllocator); }

    const auto FinalStats = Allocator.GetStats();

    REQUIRE(FinalStats.has_value());

    CHECK_FALSE(Allocator.HasActiveAllocations());
    CHECK(FinalStats->UsedBytes == 0);
    CHECK(FinalStats->AllocationCount == 0);
    CHECK(Allocator.GetTotalDeallocations() == FinalStats->TotalAllocations);
}
