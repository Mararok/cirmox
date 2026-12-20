// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include <Cirmox/Platform/Memory/EspHeapAllocator.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <limits>

using namespace Cirmox;

TEST_CASE("FEspHeapAllocator", "[Platform][Memory][EspHeapAllocator]")
{
    FEspHeapAllocator Allocator(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);

    SECTION("Allocates and deallocates memory")
    {
        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        std::memset(Pointer, 0xAB, 128);

        const auto* Data = static_cast<const uint8_t*>(Pointer);

        for (size_t Index = 0; Index < 128; ++Index)
        {
            CHECK(Data[Index] == 0xAB);
        }

        Allocator.Deallocate(Pointer);
    }

    SECTION("Supports different allocation sizes")
    {
        constexpr std::array<size_t, 9> Sizes{1, 2, 4, 8, 16, 64, 128, 256, 1024};

        for (const size_t Size : Sizes)
        {
            void* Pointer = Allocator.Allocate(Size);

            REQUIRE(Pointer != nullptr);

            std::memset(Pointer, 0xCD, Size);

            Allocator.Deallocate(Pointer);
        }
    }

    SECTION("Supports default alignment")
    {
        void* Pointer = Allocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        CHECK(reinterpret_cast<uintptr_t>(Pointer) % IAllocator::DefaultAlignment == 0);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Supports custom alignment")
    {
        constexpr std::array<size_t, 8> Alignments{1, 2, 4, 8, 16, 32, 64, 128};

        for (const size_t Alignment : Alignments)
        {
            void* Pointer = Allocator.Allocate(256, Alignment);

            REQUIRE(Pointer != nullptr);

            CHECK(reinterpret_cast<uintptr_t>(Pointer) % Alignment == 0);

            Allocator.Deallocate(Pointer);
        }
    }

    SECTION("Supports sizes not divisible by alignment")
    {
        void* Pointer = Allocator.Allocate(37, 64);

        REQUIRE(Pointer != nullptr);

        CHECK(reinterpret_cast<uintptr_t>(Pointer) % 64 == 0);

        std::memset(Pointer, 0xAB, 37);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Rejects zero allocation size")
    {
        CHECK(Allocator.Allocate(0) == nullptr);
        CHECK(Allocator.Allocate(0, 64) == nullptr);
    }

    SECTION("Rejects invalid alignment")
    {
        CHECK(Allocator.Allocate(128, 0) == nullptr);
        CHECK(Allocator.Allocate(128, 3) == nullptr);
        CHECK(Allocator.Allocate(128, 6) == nullptr);
        CHECK(Allocator.Allocate(128, 24) == nullptr);
        CHECK(Allocator.Allocate(128, 48) == nullptr);
    }

    SECTION("Deallocating nullptr is safe")
    {
        Allocator.Deallocate(nullptr);

        SUCCEED();
    }

    SECTION("Allocates zeroed memory")
    {
        constexpr size_t Size = 256;

        void* Pointer = Allocator.AllocateZeroed(Size);

        REQUIRE(Pointer != nullptr);

        const auto* Data = static_cast<const uint8_t*>(Pointer);

        for (size_t Index = 0; Index < Size; ++Index)
        {
            CHECK(Data[Index] == 0);
        }

        Allocator.Deallocate(Pointer);
    }

    SECTION("Supports multiple simultaneous allocations")
    {
        std::array<void*, 16> Pointers{};

        for (size_t Index = 0; Index < Pointers.size(); ++Index)
        {
            Pointers[Index] = Allocator.Allocate(128);

            REQUIRE(Pointers[Index] != nullptr);

            for (size_t Previous = 0; Previous < Index; ++Previous)
            {
                CHECK(Pointers[Index] != Pointers[Previous]);
            }
        }

        for (void* Pointer : Pointers)
        {
            Allocator.Deallocate(Pointer);
        }
    }

    SECTION("Supports repeated allocations and deallocations")
    {
        for (size_t Index = 0; Index < 100; ++Index)
        {
            void* Pointer = Allocator.Allocate(128, 32);

            REQUIRE(Pointer != nullptr);

            std::memset(Pointer, 0xAB, 128);

            Allocator.Deallocate(Pointer);
        }
    }

    SECTION("Returns configured capabilities")
    { CHECK(Allocator.GetCapabilities() == (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)); }

    SECTION("Supports default capabilities")
    {
        FEspHeapAllocator DefaultAllocator;

        CHECK(DefaultAllocator.GetCapabilities() == MALLOC_CAP_DEFAULT);

        void* Pointer = DefaultAllocator.Allocate(128);

        REQUIRE(Pointer != nullptr);

        DefaultAllocator.Deallocate(Pointer);
    }

    SECTION("Provides heap statistics")
    {
        const auto Stats = Allocator.GetStats();

        REQUIRE(Stats.has_value());

        CHECK(Stats->Capacity > 0);
        CHECK(Stats->UsedBytes <= Stats->Capacity);
        CHECK(Stats->LargestFreeBlock <= Stats->Capacity - Stats->UsedBytes);
    }

    SECTION("Returns nullptr when allocation cannot be satisfied")
    {
        const auto Stats = Allocator.GetStats();

        REQUIRE(Stats.has_value());

        void* Pointer = Allocator.Allocate(Stats->Capacity + 1);

        CHECK(Pointer == nullptr);

        Allocator.Deallocate(Pointer);
    }

    SECTION("Supports external PSRAM")
    {
        constexpr uint32_t Capabilities = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;

        if (heap_caps_get_total_size(Capabilities) == 0) { SKIP("PSRAM is not available"); }

        FEspHeapAllocator ExternalAllocator(Capabilities);

        void* Pointer = ExternalAllocator.Allocate(4096, 32);

        REQUIRE(Pointer != nullptr);

        CHECK(reinterpret_cast<uintptr_t>(Pointer) % 32 == 0);

        std::memset(Pointer, 0xAB, 4096);

        ExternalAllocator.Deallocate(Pointer);
    }

    SECTION("Preserves heap integrity")
    {
        for (size_t Index = 0; Index < 100; ++Index)
        {
            void* Pointer = Allocator.Allocate(256, 64);

            REQUIRE(Pointer != nullptr);

            std::memset(Pointer, 0xFF, 256);

            Allocator.Deallocate(Pointer);
        }

        CHECK(heap_caps_check_integrity(Allocator.GetCapabilities(), true));
    }
}
