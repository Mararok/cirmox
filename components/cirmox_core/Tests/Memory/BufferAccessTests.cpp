// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0


#include <catch2/catch_test_macros.hpp>

#include <Cirmox/Memory/HeapAllocator.h>
#include <Cirmox/Memory/Internal/BufferAccess.h>
#include <Cirmox/Memory/SharedBuffer.h>
#include <Cirmox/Memory/UniqueBuffer.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <utility>

using namespace Cirmox;
using Cirmox::Internal::FBufferAccess;

static_assert(std::is_trivially_copyable_v<FBufferAccess::Handle>);
static_assert(std::is_trivially_destructible_v<FBufferAccess::Handle>);
static_assert(sizeof(FBufferAccess::Handle) == sizeof(void*));

TEST_CASE (



"BufferAccess ownership transfer"
,
"[memory][buffer][access]"
)
{
    FHeapAllocator Allocator;

    auto Result = FUniqueBuffer::Create(Allocator, 128, 64);

    REQUIRE(Result.IsSuccess());

    auto Unique = std::move(Result.GetValue());

    Unique.GetData()[0] = 42;

    REQUIRE(Unique.SetSize(1).IsSuccess());

    auto Shared = std::move(Unique).Freeze();

    SECTION("Detach transfers existing reference")
    {
        auto* Data = Shared.GetData();

        auto Handle = FBufferAccess::Detach(Shared);

        REQUIRE(Handle != nullptr);
        REQUIRE_FALSE(Shared.IsValid());
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);

        auto Adopted = FBufferAccess::Adopt(Handle);

        REQUIRE(Adopted.IsValid());
        REQUIRE(Adopted.GetRefCount() == 1);
        REQUIRE(Adopted.GetData() == Data);
        REQUIRE(Adopted.GetData()[0] == 42);
        REQUIRE(Adopted.GetSize() == 1);
        REQUIRE(Adopted.GetCapacity() == 128);
        REQUIRE(reinterpret_cast<uintptr_t>(Adopted.GetData()) % 64 == 0);

        REQUIRE(Allocator.GetStats()->TotalAllocations == 1);
    }

    SECTION("Retain creates additional reference")
    {
        auto Handle = FBufferAccess::Retain(Shared);

        REQUIRE(Handle != nullptr);
        REQUIRE(Shared.GetRefCount() == 2);

        auto Adopted = FBufferAccess::Adopt(Handle);

        REQUIRE(Adopted.GetRefCount() == 2);
        REQUIRE(Adopted.GetData() == Shared.GetData());
    }

    SECTION("Adopt does not increment reference count")
    {
        auto Handle = FBufferAccess::Retain(Shared);

        REQUIRE(Shared.GetRefCount() == 2);

        auto Adopted = FBufferAccess::Adopt(Handle);

        REQUIRE(Shared.GetRefCount() == 2);
        REQUIRE(Adopted.GetRefCount() == 2);
    }

    SECTION("Retained handle survives destruction of original owner")
    {
        auto Handle = FBufferAccess::Retain(Shared);

        Shared.Reset();

        REQUIRE_FALSE(Shared.IsValid());
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);

        auto Adopted = FBufferAccess::Adopt(Handle);

        REQUIRE(Adopted.GetRefCount() == 1);
        REQUIRE(Adopted.GetData()[0] == 42);
    }

    SECTION("Detached handle can be released directly")
    {
        auto Handle = FBufferAccess::Detach(Shared);

        REQUIRE_FALSE(Shared.IsValid());
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);

        FBufferAccess::Release(Handle);

        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }

    SECTION("Retained reference can be rolled back")
    {
        auto Handle = FBufferAccess::Retain(Shared);

        REQUIRE(Shared.GetRefCount() == 2);

        FBufferAccess::Release(Handle);

        REQUIRE(Shared.GetRefCount() == 1);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
    }
}

TEST_CASE (



"BufferAccess invalid handles"
,
"[memory][buffer][access]"
)
{
    SECTION("Detach invalid buffer returns null")
    {
        FSharedBuffer Buffer;

        REQUIRE(FBufferAccess::Detach(Buffer) == nullptr);
    }

    SECTION("Retain invalid buffer returns null")
    {
        FSharedBuffer Buffer;

        REQUIRE(FBufferAccess::Retain(Buffer) == nullptr);
    }

    SECTION("Adopting null handle returns invalid buffer")
    {
        auto Buffer = FBufferAccess::Adopt(nullptr);

        REQUIRE_FALSE(Buffer.IsValid());
        REQUIRE(Buffer.GetRefCount() == 0);
    }

    SECTION("Releasing null handle is safe")
    {
        FBufferAccess::Release(nullptr);

        SUCCEED();
    }
}

TEST_CASE (



"BufferAccess queue ownership simulation"
,
"[memory][buffer][access][queue]"
)
{
    FHeapAllocator Allocator;

    struct FQueueItem
    {
        uint32_t MessageId;
        FBufferAccess::Handle Payload;
    };

    static_assert(std::is_trivially_copyable_v<FQueueItem>);

    auto Result = FUniqueBuffer::Create(Allocator, 128, 64);

    REQUIRE(Result.IsSuccess());

    auto Unique = std::move(Result.GetValue());

    Unique.GetData()[0] = 42;

    REQUIRE(Unique.SetSize(1).IsSuccess());

    auto Shared = std::move(Unique).Freeze();

    SECTION("Queue transfers ownership through byte copy")
    {
        FQueueItem Sender{.MessageId = 123, .Payload = FBufferAccess::Detach(Shared)};

        REQUIRE_FALSE(Shared.IsValid());

        FQueueItem Receiver{};

        std::memcpy(&Receiver, &Sender, sizeof(FQueueItem));

        Sender.Payload = nullptr;

        auto Received = FBufferAccess::Adopt(std::exchange(Receiver.Payload, nullptr));

        REQUIRE(Receiver.MessageId == 123);
        REQUIRE(Received.IsValid());
        REQUIRE(Received.GetRefCount() == 1);
        REQUIRE(Received.GetData()[0] == 42);
        REQUIRE(Allocator.GetStats()->TotalAllocations == 1);
    }

    SECTION("Queue retains additional reference")
    {
        FQueueItem Sender{.MessageId = 123, .Payload = FBufferAccess::Retain(Shared)};

        REQUIRE(Shared.GetRefCount() == 2);

        FQueueItem Receiver{};

        std::memcpy(&Receiver, &Sender, sizeof(FQueueItem));

        Sender.Payload = nullptr;

        Shared.Reset();

        auto Received = FBufferAccess::Adopt(std::exchange(Receiver.Payload, nullptr));

        REQUIRE(Received.IsValid());
        REQUIRE(Received.GetRefCount() == 1);
        REQUIRE(Received.GetData()[0] == 42);
    }

    SECTION("Failed queue send restores transferred ownership")
    {
        auto Handle = FBufferAccess::Detach(Shared);

        REQUIRE_FALSE(Shared.IsValid());

        Shared = FBufferAccess::Adopt(Handle);

        REQUIRE(Shared.IsValid());
        REQUIRE(Shared.GetRefCount() == 1);
        REQUIRE(Shared.GetData()[0] == 42);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
    }

    SECTION("Failed queue send releases retained reference")
    {
        auto Handle = FBufferAccess::Retain(Shared);

        REQUIRE(Shared.GetRefCount() == 2);

        FBufferAccess::Release(Handle);

        REQUIRE(Shared.GetRefCount() == 1);
        REQUIRE(Allocator.GetStats()->AllocationCount == 1);
    }

    SECTION("Queue cleanup releases all pending references")
    {
        constexpr size_t QueueSize = 8;

        std::array<FQueueItem, QueueSize> Queue{};

        for (size_t Index = 0; Index < QueueSize; ++Index)
        {
            Queue[Index] = {.MessageId = static_cast<uint32_t>(Index + 1), .Payload = FBufferAccess::Retain(Shared)};
        }

        REQUIRE(Shared.GetRefCount() == QueueSize + 1);

        Shared.Reset();

        REQUIRE(Allocator.GetStats()->AllocationCount == 1);

        for (auto& Item : Queue)
        {
            FBufferAccess::Release(std::exchange(Item.Payload, nullptr));
        }

        REQUIRE(Allocator.GetStats()->AllocationCount == 0);
        REQUIRE(Allocator.GetStats()->UsedBytes == 0);
    }
}
