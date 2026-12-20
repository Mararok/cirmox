// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <memory>
#include <type_traits>
#include <utility>

#include <Cirmox/Container/FixedVector.h>

using namespace Cirmox;

TEST_CASE("FixedVector", "[Core][Containers][FixedVector]")
{
    constexpr size_t Capacity = 4;

    TFixedVector<int, Capacity> Items;

    const auto Fill = [&]()
    {
        REQUIRE(Items.Add(10));
        REQUIRE(Items.Add(20));
        REQUIRE(Items.Add(30));
        REQUIRE(Items.Add(40));
    };

    SECTION("Initial state")
    {
        CHECK(Items.IsEmpty());
        CHECK_FALSE(Items.IsFull());
        CHECK(Items.GetCount() == 0);
        CHECK(Items.GetCapacity() == Capacity);
        CHECK(Items.GetRemainingCapacity() == Capacity);

        CHECK(Items.begin() == Items.end());
        CHECK(Items.cbegin() == Items.cend());
        CHECK(Items.GetSpan().empty());
    }

    SECTION("Add elements")
    {
        REQUIRE(Items.Add(10));
        REQUIRE(Items.Add(20));

        CHECK_FALSE(Items.IsEmpty());
        CHECK_FALSE(Items.IsFull());

        CHECK(Items.GetCount() == 2);
        CHECK(Items.GetRemainingCapacity() == 2);

        CHECK(Items[0] == 10);
        CHECK(Items[1] == 20);
    }

    SECTION("Add lvalue")
    {
        const int Value = 42;

        REQUIRE(Items.Add(Value));

        CHECK(Items[0] == 42);
    }

    SECTION("Reach capacity")
    {
        Fill();

        CHECK(Items.IsFull());
        CHECK_FALSE(Items.IsEmpty());
        CHECK(Items.GetCount() == Capacity);
        CHECK(Items.GetRemainingCapacity() == 0);
    }

    SECTION("Reject addition when full")
    {
        Fill();

        CHECK_FALSE(Items.Add(50));

        CHECK(Items.GetCount() == Capacity);
        CHECK(Items.IsFull());

        CHECK(std::ranges::equal(Items, std::array{10, 20, 30, 40}));
    }

    SECTION("Modify element")
    {
        REQUIRE(Items.Add(10));

        Items[0] = 100;

        CHECK(Items[0] == 100);
    }

    SECTION("Const element access")
    {
        Fill();

        const auto& ConstItems = Items;

        static_assert(std::is_same_v<decltype(ConstItems[0]), const int&>);

        CHECK(ConstItems[0] == 10);
        CHECK(ConstItems[3] == 40);
    }

    SECTION("Remove first element")
    {
        Fill();

        REQUIRE(Items.RemoveAt(0));

        CHECK(Items.GetCount() == 3);
        CHECK(std::ranges::equal(Items, std::array{20, 30, 40}));
    }

    SECTION("Remove middle element")
    {
        Fill();

        REQUIRE(Items.RemoveAt(1));

        CHECK(Items.GetCount() == 3);
        CHECK(std::ranges::equal(Items, std::array{10, 30, 40}));
    }

    SECTION("Remove last element")
    {
        Fill();

        REQUIRE(Items.RemoveAt(3));

        CHECK(Items.GetCount() == 3);
        CHECK(std::ranges::equal(Items, std::array{10, 20, 30}));
    }

    SECTION("Remove only element")
    {
        REQUIRE(Items.Add(10));
        REQUIRE(Items.RemoveAt(0));

        CHECK(Items.IsEmpty());
        CHECK(Items.GetCount() == 0);
        CHECK(Items.GetRemainingCapacity() == Capacity);
    }

    SECTION("Reject invalid removal index")
    {
        Fill();

        CHECK_FALSE(Items.RemoveAt(Capacity));
        CHECK_FALSE(Items.RemoveAt(100));

        CHECK(Items.GetCount() == Capacity);
        CHECK(std::ranges::equal(Items, std::array{10, 20, 30, 40}));
    }

    SECTION("Reject removal from empty vector")
    {
        CHECK_FALSE(Items.RemoveAt(0));
        CHECK_FALSE(Items.RemoveAtSwap(0));

        CHECK(Items.IsEmpty());
    }

    SECTION("Add after removal")
    {
        Fill();

        REQUIRE(Items.RemoveAt(1));
        REQUIRE(Items.Add(50));

        CHECK(Items.IsFull());
        CHECK(std::ranges::equal(Items, std::array{10, 30, 40, 50}));
    }

    SECTION("RemoveAtSwap first element")
    {
        Fill();

        REQUIRE(Items.RemoveAtSwap(0));

        CHECK(Items.GetCount() == 3);
        CHECK(std::ranges::equal(Items, std::array{40, 20, 30}));
    }

    SECTION("RemoveAtSwap middle element")
    {
        Fill();

        REQUIRE(Items.RemoveAtSwap(1));

        CHECK(Items.GetCount() == 3);
        CHECK(std::ranges::equal(Items, std::array{10, 40, 30}));
    }

    SECTION("RemoveAtSwap last element")
    {
        Fill();

        REQUIRE(Items.RemoveAtSwap(3));

        CHECK(Items.GetCount() == 3);
        CHECK(std::ranges::equal(Items, std::array{10, 20, 30}));
    }

    SECTION("RemoveAtSwap only element")
    {
        REQUIRE(Items.Add(10));
        REQUIRE(Items.RemoveAtSwap(0));

        CHECK(Items.IsEmpty());
    }

    SECTION("RemoveAtSwap invalid index")
    {
        Fill();

        CHECK_FALSE(Items.RemoveAtSwap(Capacity));
        CHECK_FALSE(Items.RemoveAtSwap(100));

        CHECK(Items.GetCount() == Capacity);
        CHECK(std::ranges::equal(Items, std::array{10, 20, 30, 40}));
    }

    SECTION("RemoveIf matching elements")
    {
        Fill();

        const size_t Removed = Items.RemoveIf([](const int& Value) { return Value >= 20 && Value <= 30; });

        CHECK(Removed == 2);
        CHECK(Items.GetCount() == 2);
        CHECK(std::ranges::equal(Items, std::array{10, 40}));
    }

    SECTION("RemoveIf preserves order")
    {
        REQUIRE(Items.Add(1));
        REQUIRE(Items.Add(2));
        REQUIRE(Items.Add(3));
        REQUIRE(Items.Add(4));

        const size_t Removed = Items.RemoveIf([](int Value) { return Value % 2 == 0; });

        CHECK(Removed == 2);
        CHECK(std::ranges::equal(Items, std::array{1, 3}));
    }

    SECTION("RemoveIf all elements")
    {
        Fill();

        const size_t Removed = Items.RemoveIf([](int) { return true; });

        CHECK(Removed == Capacity);
        CHECK(Items.IsEmpty());
        CHECK(Items.GetRemainingCapacity() == Capacity);
    }

    SECTION("RemoveIf no matching elements")
    {
        Fill();

        const size_t Removed = Items.RemoveIf([](int) { return false; });

        CHECK(Removed == 0);
        CHECK(Items.IsFull());
        CHECK(std::ranges::equal(Items, std::array{10, 20, 30, 40}));
    }

    SECTION("RemoveIf empty vector")
    {
        size_t PredicateCalls = 0;

        const size_t Removed = Items.RemoveIf(
            [&](int)
            {
                ++PredicateCalls;
                return true;
            });

        CHECK(Removed == 0);
        CHECK(PredicateCalls == 0);
        CHECK(Items.IsEmpty());
    }

    SECTION("Add after RemoveIf")
    {
        Fill();

        REQUIRE(Items.RemoveIf([](int Value) { return Value >= 30; }) == 2);

        REQUIRE(Items.Add(50));
        REQUIRE(Items.Add(60));

        CHECK(Items.IsFull());
        CHECK(std::ranges::equal(Items, std::array{10, 20, 50, 60}));
    }

    SECTION("FindIf matching element")
    {
        Fill();

        auto* Found = Items.FindIf([](int Value) { return Value == 30; });

        REQUIRE(Found != nullptr);

        CHECK(*Found == 30);
        CHECK(Found == &Items[2]);
    }

    SECTION("FindIf returns first matching element")
    {
        Fill();

        auto* Found = Items.FindIf([](int Value) { return Value >= 20; });

        REQUIRE(Found != nullptr);

        CHECK(*Found == 20);
        CHECK(Found == &Items[1]);
    }

    SECTION("Modify element returned by FindIf")
    {
        Fill();

        auto* Found = Items.FindIf([](int Value) { return Value == 20; });

        REQUIRE(Found != nullptr);

        *Found = 200;

        CHECK(Items[1] == 200);
    }

    SECTION("FindIf nonexistent element")
    {
        Fill();

        CHECK(Items.FindIf([](int Value) { return Value == 100; }) == nullptr);
    }

    SECTION("FindIf ignores inactive elements")
    {
        REQUIRE(Items.Add(10));

        CHECK(Items.FindIf([](int Value) { return Value == 0; }) == nullptr);
    }

    SECTION("FindIf const vector")
    {
        Fill();

        const auto& ConstItems = Items;

        auto* Found = ConstItems.FindIf([](int Value) { return Value == 20; });

        static_assert(std::is_same_v<decltype(Found), const int*>);

        REQUIRE(Found != nullptr);
        CHECK(*Found == 20);
    }

    SECTION("FindIf empty vector")
    {
        size_t PredicateCalls = 0;

        auto* Found = Items.FindIf(
            [&](int)
            {
                ++PredicateCalls;
                return true;
            });

        CHECK(Found == nullptr);
        CHECK(PredicateCalls == 0);
    }

    SECTION("ContainsIf")
    {
        Fill();

        CHECK(Items.ContainsIf([](int Value) { return Value == 20; }));
        CHECK_FALSE(Items.ContainsIf([](int Value) { return Value == 100; }));
    }

    SECTION("ContainsIf empty vector")
    {
        CHECK_FALSE(Items.ContainsIf([](int) { return true; }));
    }

    SECTION("CountIf counts matching elements")
    {
        TFixedVector<int, 8> Vector;

        const auto IsEven = [](int Value) { return Value % 2 == 0; };

        CHECK(Vector.CountIf(IsEven) == 0);

        REQUIRE(Vector.Add(1));
        REQUIRE(Vector.Add(2));
        REQUIRE(Vector.Add(3));
        REQUIRE(Vector.Add(4));

        CHECK(Vector.CountIf(IsEven) == 2);
        CHECK(Vector.CountIf([](int Value) { return Value > 10; }) == 0);
        CHECK(Vector.CountIf([](int) { return true; }) == 4);

        REQUIRE(Vector.RemoveAt(1));

        CHECK(Vector.CountIf(IsEven) == 1);

        Vector.Clear();

        CHECK(Vector.CountIf(IsEven) == 0);
    }

    SECTION("Clear")
    {
        Fill();

        Items.Clear();

        CHECK(Items.IsEmpty());
        CHECK_FALSE(Items.IsFull());
        CHECK(Items.GetCount() == 0);
        CHECK(Items.GetRemainingCapacity() == Capacity);
        CHECK(Items.begin() == Items.end());
    }

    SECTION("Clear empty vector")
    {
        Items.Clear();
        Items.Clear();

        CHECK(Items.IsEmpty());
    }

    SECTION("Reuse after Clear")
    {
        Fill();

        Items.Clear();

        REQUIRE(Items.Add(100));
        REQUIRE(Items.Add(200));

        CHECK(Items.GetCount() == 2);
        CHECK(std::ranges::equal(Items, std::array{100, 200}));
    }

    SECTION("Range-based iteration")
    {
        REQUIRE(Items.Add(10));
        REQUIRE(Items.Add(20));
        REQUIRE(Items.Add(30));

        size_t Iterations = 0;
        int Sum = 0;

        for (const auto& Item : Items)
        {
            ++Iterations;
            Sum += Item;
        }

        CHECK(Iterations == 3);
        CHECK(Sum == 60);
    }

    SECTION("Mutable iteration")
    {
        Fill();

        for (auto& Item : Items)
        {
            Item *= 2;
        }

        CHECK(std::ranges::equal(Items, std::array{20, 40, 60, 80}));
    }

    SECTION("Const iteration")
    {
        Fill();

        const auto& ConstItems = Items;

        int Sum = 0;

        for (const auto& Item : ConstItems)
        {
            Sum += Item;
        }

        CHECK(Sum == 100);
        CHECK(ConstItems.cend() - ConstItems.cbegin() == Capacity);
    }

    SECTION("GetData")
    {
        Fill();

        auto* Data = Items.GetData();

        REQUIRE(Data != nullptr);

        CHECK(Data == &Items[0]);
        CHECK(Data == Items.begin());

        Data[1] = 200;

        CHECK(Items[1] == 200);
    }

    SECTION("Const GetData")
    {
        Fill();

        const auto& ConstItems = Items;
        auto* Data = ConstItems.GetData();

        static_assert(std::is_same_v<decltype(Data), const int*>);

        CHECK(Data == &ConstItems[0]);
        CHECK(Data[1] == 20);
    }

    SECTION("GetSpan")
    {
        REQUIRE(Items.Add(10));
        REQUIRE(Items.Add(20));

        auto Span = Items.GetSpan();

        CHECK(Span.size() == 2);
        CHECK(Span.data() == Items.GetData());

        Span[1] = 200;

        CHECK(Items[1] == 200);
    }

    SECTION("Const GetSpan")
    {
        Fill();

        const auto& ConstItems = Items;

        auto Span = ConstItems.GetSpan();

        static_assert(std::is_same_v<decltype(Span)::element_type, const int>);

        CHECK(Span.size() == Capacity);
        CHECK(Span[0] == 10);
        CHECK(Span[3] == 40);
    }

    SECTION("Single element capacity")
    {
        TFixedVector<int, 1> Single;

        CHECK(Single.IsEmpty());

        REQUIRE(Single.Add(42));

        CHECK(Single.IsFull());
        CHECK_FALSE(Single.Add(100));
        CHECK(Single[0] == 42);

        REQUIRE(Single.RemoveAtSwap(0));

        CHECK(Single.IsEmpty());

        REQUIRE(Single.Add(100));

        CHECK(Single[0] == 100);
    }

    SECTION("When the vector is copied")
    {
        Fill();

        auto Copy = Items;

        REQUIRE(Copy.GetCount() == Items.GetCount());
        CHECK(std::ranges::equal(Copy, Items));

        Copy[0] = 100;

        CHECK(Copy[0] == 100);
        CHECK(Items[0] == 10);
    }

    SECTION("Move-only elements")
    {
        TFixedVector<std::unique_ptr<int>, 4> Vector;

        auto Value = std::make_unique<int>(42);

        REQUIRE(Vector.Add(std::move(Value)));

        CHECK(Value == nullptr);
        REQUIRE(Vector[0] != nullptr);
        CHECK(*Vector[0] == 42);
    }

    SECTION("Failed addition preserves move-only value")
    {
        TFixedVector<std::unique_ptr<int>, 1> Vector;

        REQUIRE(Vector.Add(std::make_unique<int>(10)));

        auto Value = std::make_unique<int>(20);

        CHECK_FALSE(Vector.Add(std::move(Value)));

        REQUIRE(Value != nullptr);
        CHECK(*Value == 20);

        REQUIRE(Vector[0] != nullptr);
        CHECK(*Vector[0] == 10);
    }

    SECTION("Remove move-only element")
    {
        TFixedVector<std::unique_ptr<int>, 4> Vector;

        REQUIRE(Vector.Add(std::make_unique<int>(10)));
        REQUIRE(Vector.Add(std::make_unique<int>(20)));
        REQUIRE(Vector.Add(std::make_unique<int>(30)));

        REQUIRE(Vector.RemoveAt(1));

        CHECK(Vector.GetCount() == 2);

        REQUIRE(Vector[0] != nullptr);
        REQUIRE(Vector[1] != nullptr);

        CHECK(*Vector[0] == 10);
        CHECK(*Vector[1] == 30);
    }

    SECTION("RemoveAtSwap move-only element")
    {
        TFixedVector<std::unique_ptr<int>, 4> Vector;

        REQUIRE(Vector.Add(std::make_unique<int>(10)));
        REQUIRE(Vector.Add(std::make_unique<int>(20)));
        REQUIRE(Vector.Add(std::make_unique<int>(30)));

        REQUIRE(Vector.RemoveAtSwap(0));

        CHECK(Vector.GetCount() == 2);

        REQUIRE(Vector[0] != nullptr);
        REQUIRE(Vector[1] != nullptr);

        CHECK(*Vector[0] == 30);
        CHECK(*Vector[1] == 20);
    }

    SECTION("RemoveIf move-only elements")
    {
        TFixedVector<std::unique_ptr<int>, 4> Vector;

        REQUIRE(Vector.Add(std::make_unique<int>(10)));
        REQUIRE(Vector.Add(std::make_unique<int>(20)));
        REQUIRE(Vector.Add(std::make_unique<int>(30)));

        CHECK(Vector.RemoveIf([](const auto& Value) { return *Value == 20; }) == 1);

        CHECK(Vector.GetCount() == 2);

        REQUIRE(Vector[0] != nullptr);
        REQUIRE(Vector[1] != nullptr);

        CHECK(*Vector[0] == 10);
        CHECK(*Vector[1] == 30);
    }

    SECTION("RemoveAt releases owned resources")
    {
        TFixedVector<std::shared_ptr<int>, 4> Vector;

        auto Resource = std::make_shared<int>(42);
        std::weak_ptr<int> Observer = Resource;

        REQUIRE(Vector.Add(std::move(Resource)));

        CHECK_FALSE(Observer.expired());

        REQUIRE(Vector.RemoveAt(0));

        CHECK(Observer.expired());
    }

    SECTION("RemoveAtSwap releases owned resources")
    {
        TFixedVector<std::shared_ptr<int>, 4> Vector;

        auto Resource = std::make_shared<int>(42);
        std::weak_ptr<int> Observer = Resource;

        REQUIRE(Vector.Add(std::move(Resource)));
        REQUIRE(Vector.Add(std::make_shared<int>(100)));

        REQUIRE(Vector.RemoveAtSwap(0));

        CHECK(Observer.expired());
        CHECK(Vector.GetCount() == 1);
    }

    SECTION("RemoveIf releases owned resources")
    {
        TFixedVector<std::shared_ptr<int>, 4> Vector;

        auto Resource = std::make_shared<int>(42);
        std::weak_ptr<int> Observer = Resource;

        REQUIRE(Vector.Add(std::move(Resource)));

        CHECK(Vector.RemoveIf([](const auto&) { return true; }) == 1);

        CHECK(Observer.expired());
        CHECK(Vector.IsEmpty());
    }

    SECTION("Clear releases owned resources")
    {
        TFixedVector<std::shared_ptr<int>, 4> Vector;

        auto Resource = std::make_shared<int>(42);
        std::weak_ptr<int> Observer = Resource;

        REQUIRE(Vector.Add(std::move(Resource)));

        CHECK_FALSE(Observer.expired());

        Vector.Clear();

        CHECK(Observer.expired());
        CHECK(Vector.IsEmpty());
    }

    SECTION("Destructor releases owned resources")
    {
        std::weak_ptr<int> Observer;

        {
            TFixedVector<std::shared_ptr<int>, 4> Vector;

            auto Resource = std::make_shared<int>(42);
            Observer = Resource;

            REQUIRE(Vector.Add(std::move(Resource)));

            CHECK_FALSE(Observer.expired());
        }

        CHECK(Observer.expired());
    }
}
