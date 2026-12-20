// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include <Cirmox/Memory/FaultInjectionAllocator.h>
#include <Cirmox/Memory/HeapAllocator.h>
#include <Cirmox/Memory/TrackingAllocator.h>

#include <cstdint>

using namespace Cirmox;

TEST_CASE("FaultInjectionAllocator", "[core][memory][fault-injection]")
{
    FHeapAllocator HeapAllocator;
    FTrackingAllocator TrackingAllocator(HeapAllocator);
    FFaultInjectionAllocator Allocator(TrackingAllocator);

    SECTION("Allocations succeed by default")
    {
        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        CHECK(TrackingAllocator.GetStats()->TotalAllocations == 1);
        CHECK(TrackingAllocator.GetStats()->UsedBytes == 128);

        Allocator.Deallocate(Pointer);
    }

    SECTION("All allocations can be disabled")
    {
        Allocator.SetFailAllocations(true);

        CHECK(Allocator.Allocate(64) == nullptr);
        CHECK(Allocator.Allocate(128) == nullptr);
        CHECK(Allocator.Allocate(256) == nullptr);

        CHECK(TrackingAllocator.GetStats()->TotalAllocations == 0);
        CHECK(TrackingAllocator.GetStats()->FailedAllocations == 0);
    }

    SECTION("Allocations can be reenabled")
    {
        Allocator.SetFailAllocations(true);

        CHECK(Allocator.Allocate(128) == nullptr);

        Allocator.SetFailAllocations(false);

        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        CHECK(TrackingAllocator.GetStats()->TotalAllocations == 1);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Only next allocation fails")
    {
        Allocator.FailNextAllocation();

        CHECK(Allocator.Allocate(128) == nullptr);
        CHECK(TrackingAllocator.GetStats()->TotalAllocations == 0);

        void* First = Allocator.Allocate(128);
        void* Second = Allocator.Allocate(256);

        REQUIRE(First != nullptr);
        REQUIRE(Second != nullptr);

        CHECK(TrackingAllocator.GetStats()->TotalAllocations == 2);

        Allocator.Deallocate(First);
        Allocator.Deallocate(Second);
    }

    SECTION("Next allocation failure can be triggered repeatedly")
    {
        for (size_t Index = 0; Index < 3; ++Index)
        {
            Allocator.FailNextAllocation();

            CHECK(Allocator.Allocate(128) == nullptr);

            void* Pointer = Allocator.Allocate(128);

            REQUIRE(Pointer != nullptr);

            Allocator.Deallocate(Pointer);
        }

        CHECK(TrackingAllocator.GetStats()->TotalAllocations == 3);
        CHECK(TrackingAllocator.GetTotalDeallocations() == 3);
    }

    SECTION("Repeated FailNextAllocation calls do not accumulate")
    {
        Allocator.FailNextAllocation();
        Allocator.FailNextAllocation();

        CHECK(Allocator.Allocate(128) == nullptr);

        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Persistent failure takes precedence over next allocation failure")
    {
        Allocator.FailNextAllocation();
        Allocator.SetFailAllocations(true);

        CHECK(Allocator.Allocate(128) == nullptr);
        CHECK(Allocator.Allocate(128) == nullptr);

        Allocator.SetFailAllocations(false);

        CHECK(Allocator.Allocate(128) == nullptr);

        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Reset clears persistent failure")
    {
        Allocator.SetFailAllocations(true);

        CHECK(Allocator.Allocate(128) == nullptr);

        Allocator.Reset();

        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Reset clears pending allocation failure")
    {
        Allocator.FailNextAllocation();
        Allocator.Reset();

        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Reset clears all failure modes")
    {
        Allocator.SetFailAllocations(true);
        Allocator.FailNextAllocation();
        Allocator.Reset();

        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Deallocation succeeds during persistent failure")
    {
        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        Allocator.SetFailAllocations(true);

        Allocator.Deallocate(Pointer);

        CHECK_FALSE(TrackingAllocator.HasActiveAllocations());
        CHECK(TrackingAllocator.GetTotalDeallocations() == 1);
    }

    SECTION("Deallocation does not consume pending allocation failure")
    {
        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        Allocator.FailNextAllocation();
        Allocator.Deallocate(Pointer);

        CHECK(Allocator.Allocate(128) == nullptr);

        Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Requested alignment is forwarded")
    {
        constexpr size_t Alignment = 128;

        void* Pointer = Allocator.Allocate(37, Alignment);

        REQUIRE(Pointer != nullptr);

        CHECK(reinterpret_cast<uintptr_t>(Pointer) % Alignment == 0);
        CHECK(TrackingAllocator.GetStats()->UsedBytes == 37);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Statistics are forwarded from underlying allocator")
    {
        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        const auto Stats = Allocator.GetStats();

        REQUIRE(Stats.has_value());

        CHECK(Stats->UsedBytes == 128);
        CHECK(Stats->PeakUsedBytes == 128);
        CHECK(Stats->AllocationCount == 1);
        CHECK(Stats->TotalAllocations == 1);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Zeroed allocation respects failure injection")
    {
        Allocator.FailNextAllocation();

        CHECK(Allocator.AllocateZeroed(128) == nullptr);

        auto* Pointer = static_cast<uint8_t*>(Allocator.AllocateZeroed(128));

        REQUIRE(Pointer != nullptr);

        for (size_t Index = 0; Index < 128; ++Index)
        {
            CHECK(Pointer[Index] == 0);
        }

        Allocator.Deallocate(Pointer);
    }

    SECTION("Null deallocation is safe during failure")
    {
        Allocator.SetFailAllocations(true);

        Allocator.Deallocate(nullptr);

        CHECK(TrackingAllocator.GetTotalDeallocations() == 0);
    }

    CHECK_FALSE(TrackingAllocator.HasActiveAllocations());
    CHECK(TrackingAllocator.GetStats()->UsedBytes == 0);
    CHECK(TrackingAllocator.GetTotalDeallocations() == TrackingAllocator.GetStats()->TotalAllocations);
}
