// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <Cirmox/Memory/HeapAllocator.h>
#include <Cirmox/Memory/SharedBuffer.h>
#include <Cirmox/Memory/UniqueBuffer.h>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

using namespace Cirmox;

namespace
{
    class FFailingAllocator final : public IAllocator
    {
    public:
        size_t AllocationAttempts = 0;
        size_t DeallocationAttempts = 0;

        [[nodiscard]] void* Allocate(size_t Size, size_t Alignment) noexcept override
        {
            ++AllocationAttempts;

            return nullptr;
        }

        void Deallocate(void* Pointer) noexcept override { ++DeallocationAttempts; }
    };
} // namespace

static_assert(!std::is_copy_constructible_v<FUniqueBuffer>);
static_assert(!std::is_copy_assignable_v<FUniqueBuffer>);
static_assert(std::is_nothrow_move_constructible_v<FUniqueBuffer>);
static_assert(std::is_nothrow_move_assignable_v<FUniqueBuffer>);

TEST_CASE (



"UniqueBuffer creation"
,
"[memory][buffer][unique]"
)
{
    FHeapAllocator Allocator;

    SECTION("Default constructed buffer is invalid")
    {
        FUniqueBuffer Buffer;

        REQUIRE_FALSE(Buffer.IsValid());
        REQUIRE(Buffer.IsEmpty());
        REQUIRE(Buffer.GetData() == nullptr);
        REQUIRE(Buffer.GetSize() == 0);
        REQUIRE(Buffer.GetCapacity() == 0);
        REQUIRE(Buffer.GetView().empty());
        REQUIRE(Buffer.GetWritableView().empty());
    }

    SECTION("Buffer is created with requested capacity")
    {
        const size_t Capacity = GENERATE(1, 16, 128, 1024, 4096);

        auto Result = FUniqueBuffer::Create(Allocator, Capacity);

        REQUIRE(Result.IsSuccess());

        auto Buffer = std::move(Result.GetValue());

        REQUIRE(Buffer.IsValid());
        REQUIRE(Buffer.IsEmpty());
        REQUIRE(Buffer.GetData() != nullptr);
        REQUIRE(Buffer.GetSize() == 0);
        REQUIRE(Buffer.GetCapacity() == Capacity);
        REQUIRE(Buffer.GetWritableView().size() == Capacity);

        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
    }

    SECTION("Zero capacity buffer is valid but empty")
    {
        auto Result = FUniqueBuffer::Create(Allocator, 0);

        REQUIRE(Result.IsSuccess());

        auto Buffer = std::move(Result.GetValue());

        REQUIRE(Buffer.IsValid());
        REQUIRE(Buffer.IsEmpty());
        REQUIRE(Buffer.GetSize() == 0);
        REQUIRE(Buffer.GetCapacity() == 0);
        REQUIRE(Buffer.GetView().empty());
        REQUIRE(Buffer.GetWritableView().empty());
    }

    SECTION("Independent buffers use independent memory")
    {
        auto ResultA = FUniqueBuffer::Create(Allocator, 128);
        auto ResultB = FUniqueBuffer::Create(Allocator, 128);

        REQUIRE(ResultA.IsSuccess());
        REQUIRE(ResultB.IsSuccess());

        auto A = std::move(ResultA.GetValue());
        auto B = std::move(ResultB.GetValue());

        REQUIRE(A.GetData() != B.GetData());
        REQUIRE(Allocator.GetStats()->AllocationCount == 2);

        A.GetData()[0] = 42;
        B.GetData()[0] = 84;

        REQUIRE(A.GetData()[0] == 42);
        REQUIRE(B.GetData()[0] == 84);
    }
}

TEST_CASE (



"UniqueBuffer alignment"
,
"[memory][buffer][unique][alignment]"
)
{
    FHeapAllocator Allocator;

    SECTION("Default alignment is respected")
    {
        auto Result = FUniqueBuffer::Create(Allocator, 128);

        REQUIRE(Result.IsSuccess());

        auto Buffer = std::move(Result.GetValue());

        REQUIRE(reinterpret_cast<uintptr_t>(Buffer.GetData()) % FUniqueBuffer::DefaultAlignment == 0);
    }

    SECTION("Custom alignment is respected")
    {
        const size_t Alignment = GENERATE(1, 2, 4, 8, 16, 32, 64, 128, 256);
        const size_t Capacity = GENERATE(0, 1, 7, 64, 127, 1024);

        CAPTURE(Alignment, Capacity);

        auto Result = FUniqueBuffer::Create(Allocator, Capacity, Alignment);

        REQUIRE(Result.IsSuccess());

        auto Buffer = std::move(Result.GetValue());

        REQUIRE(Buffer.IsValid());
        REQUIRE(Buffer.GetCapacity() == Capacity);
        REQUIRE(reinterpret_cast<uintptr_t>(Buffer.GetData()) % Alignment == 0);
    }

    SECTION("Large alignment is respected")
    {
        const size_t Alignment = GENERATE(512, 1024, 2048, 4096);

        auto Result = FUniqueBuffer::Create(Allocator, 128, Alignment);

        REQUIRE(Result.IsSuccess());

        auto Buffer = std::move(Result.GetValue());

        REQUIRE(reinterpret_cast<uintptr_t>(Buffer.GetData()) % Alignment == 0);
    }

    SECTION("Invalid alignment is rejected before allocation")
    {
        const size_t Alignment = GENERATE(0, 3, 5, 7, 15, 24, 63);

        auto Result = FUniqueBuffer::Create(Allocator, 128, Alignment);

        REQUIRE(Result.IsError());
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 0);
        REQUIRE(Allocator.GetStats()->FailedAllocations == 0);
    }
}

TEST_CASE (



"UniqueBuffer allocation failures"
,
"[memory][buffer][unique][error]"
)
{
    SECTION("Allocation failure is handled")
    {
        FFailingAllocator Allocator;

        auto Result = FUniqueBuffer::Create(Allocator, 128);

        REQUIRE(Result.IsError());
        REQUIRE(Allocator.AllocationAttempts == 1);
        REQUIRE(Allocator.DeallocationAttempts == 0);
    }

    SECTION("Allocation size overflow is rejected")
    {
        FFailingAllocator Allocator;

        auto Result = FUniqueBuffer::Create(Allocator, std::numeric_limits<size_t>::max());

        REQUIRE(Result.IsError());
        REQUIRE(Allocator.AllocationAttempts == 0);
        REQUIRE(Allocator.DeallocationAttempts == 0);
    }

    SECTION("Allocation size overflow with custom alignment is rejected")
    {
        FFailingAllocator Allocator;

        auto Result = FUniqueBuffer::Create(Allocator, std::numeric_limits<size_t>::max() - 1, 256);

        REQUIRE(Result.IsError());
        REQUIRE(Allocator.AllocationAttempts == 0);
    }

    SECTION("Invalid alignment does not reach allocator")
    {
        FFailingAllocator Allocator;

        auto Result = FUniqueBuffer::Create(Allocator, 128, 3);

        REQUIRE(Result.IsError());
        REQUIRE(Allocator.AllocationAttempts == 0);
    }
}

TEST_CASE (



"UniqueBuffer size management"
,
"[memory][buffer][unique]"
)
{
    FHeapAllocator Allocator;

    auto Result = FUniqueBuffer::Create(Allocator, 128);

    REQUIRE(Result.IsSuccess());

    auto Buffer = std::move(Result.GetValue());

    SECTION("Size can be increased")
    {
        REQUIRE(Buffer.SetSize(64).IsSuccess());
        REQUIRE(Buffer.GetSize() == 64);
        REQUIRE_FALSE(Buffer.IsEmpty());
    }

    SECTION("Size can be decreased")
    {
        REQUIRE(Buffer.SetSize(128).IsSuccess());
        REQUIRE(Buffer.SetSize(16).IsSuccess());
        REQUIRE(Buffer.GetSize() == 16);
        REQUIRE(Buffer.GetCapacity() == 128);
    }

    SECTION("Size can equal capacity")
    {
        REQUIRE(Buffer.SetSize(128).IsSuccess());
        REQUIRE(Buffer.GetSize() == Buffer.GetCapacity());
    }

    SECTION("Size cannot exceed capacity")
    {
        REQUIRE(Buffer.SetSize(32).IsSuccess());
        REQUIRE(Buffer.SetSize(129).IsError());

        REQUIRE(Buffer.GetSize() == 32);
        REQUIRE(Buffer.GetCapacity() == 128);
    }

    SECTION("Clear preserves allocation")
    {
        REQUIRE(Buffer.SetSize(64).IsSuccess());

        auto* Data = Buffer.GetData();

        Buffer.Clear();

        REQUIRE(Buffer.IsValid());
        REQUIRE(Buffer.IsEmpty());
        REQUIRE(Buffer.GetSize() == 0);
        REQUIRE(Buffer.GetCapacity() == 128);
        REQUIRE(Buffer.GetData() == Data);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
    }

    SECTION("Invalid buffer cannot change size")
    {
        Buffer.Reset();

        REQUIRE(Buffer.SetSize(1).IsError());
        REQUIRE(Buffer.GetSize() == 0);
    }
}

TEST_CASE (



"UniqueBuffer data access"
,
"[memory][buffer][unique]"
)
{
    FHeapAllocator Allocator;

    auto Result = FUniqueBuffer::Create(Allocator, 128);

    REQUIRE(Result.IsSuccess());

    auto Buffer = std::move(Result.GetValue());

    SECTION("Writable view covers entire capacity")
    {
        auto View = Buffer.GetWritableView();

        REQUIRE(View.size() == 128);

        std::fill(View.begin(), View.end(), uint8_t{42});

        REQUIRE(Buffer.SetSize(128).IsSuccess());

        REQUIRE(std::all_of(Buffer.GetView().begin(), Buffer.GetView().end(), [](uint8_t Value) { return Value == 42; }));
    }

    SECTION("Read view covers only logical size")
    {
        REQUIRE(Buffer.SetSize(32).IsSuccess());

        REQUIRE(Buffer.GetView().size() == 32);
        REQUIRE(Buffer.GetWritableView().size() == 128);
    }

    SECTION("Changing size preserves existing data")
    {
        Buffer.GetData()[0] = 42;

        REQUIRE(Buffer.SetSize(64).IsSuccess());
        REQUIRE(Buffer.SetSize(1).IsSuccess());

        REQUIRE(Buffer.GetData()[0] == 42);
    }

    SECTION("Const buffer exposes read-only data")
    {
        const auto& ConstBuffer = Buffer;

        static_assert(std::is_same_v<decltype(ConstBuffer.GetData()), const uint8_t*>);

        REQUIRE(ConstBuffer.GetData() == Buffer.GetData());
    }
}

TEST_CASE (



"UniqueBuffer ownership"
,
"[memory][buffer][unique][ownership]"
)
{
    FHeapAllocator Allocator;

    SECTION("Move construction transfers ownership")
    {
        auto Result = FUniqueBuffer::Create(Allocator, 128, 64);

        REQUIRE(Result.IsSuccess());

        auto Source = std::move(Result.GetValue());

        Source.GetData()[0] = 42;

        REQUIRE(Source.SetSize(1).IsSuccess());

        auto* Data = Source.GetData();

        FUniqueBuffer Target(std::move(Source));

        REQUIRE_FALSE(Source.IsValid());
        REQUIRE(Source.GetData() == nullptr);

        REQUIRE(Target.IsValid());
        REQUIRE(Target.GetData() == Data);
        REQUIRE(Target.GetData()[0] == 42);
        REQUIRE(Target.GetSize() == 1);
        REQUIRE(Target.GetCapacity() == 128);

        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 1);
    }

    SECTION("Move assignment releases previous allocation")
    {
        auto ResultA = FUniqueBuffer::Create(Allocator, 128);
        auto ResultB = FUniqueBuffer::Create(Allocator, 256);

        REQUIRE(ResultA.IsSuccess());
        REQUIRE(ResultB.IsSuccess());

        auto A = std::move(ResultA.GetValue());
        auto B = std::move(ResultB.GetValue());

        auto* Data = B.GetData();

        A = std::move(B);

        REQUIRE_FALSE(B.IsValid());
        REQUIRE(A.GetData() == Data);
        REQUIRE(A.GetCapacity() == 256);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
    }

    SECTION("Self move assignment preserves buffer")
    {
        auto Result = FUniqueBuffer::Create(Allocator, 128);

        REQUIRE(Result.IsSuccess());

        auto Buffer = std::move(Result.GetValue());
        auto* Data = Buffer.GetData();

        auto& Alias = Buffer;

        Buffer = std::move(Alias);

        REQUIRE(Buffer.IsValid());
        REQUIRE(Buffer.GetData() == Data);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
    }

    SECTION("Reset releases allocation")
    {
        auto Result = FUniqueBuffer::Create(Allocator, 128);

        REQUIRE(Result.IsSuccess());

        auto Buffer = std::move(Result.GetValue());

        Buffer.Reset();

        REQUIRE_FALSE(Buffer.IsValid());
        REQUIRE(Buffer.IsEmpty());
        REQUIRE(Buffer.GetData() == nullptr);
        REQUIRE(Buffer.GetCapacity() == 0);
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }

    SECTION("Repeated reset is safe")
    {
        auto Result = FUniqueBuffer::Create(Allocator, 128);

        REQUIRE(Result.IsSuccess());

        auto Buffer = std::move(Result.GetValue());

        Buffer.Reset();
        Buffer.Reset();

        REQUIRE_FALSE(Buffer.IsValid());
        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }

    SECTION("Destructor releases allocation")
    {
        {
            auto Result = FUniqueBuffer::Create(Allocator, 128);

            REQUIRE(Result.IsSuccess());

            auto Buffer = std::move(Result.GetValue());

            REQUIRE(Allocator.GetStats()->AllocationCount == 1);
        }

        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }
}
