// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <functional>
#include <span>
#include <utility>

namespace Cirmox
{
    template <typename T>
    class TFixedVectorBase
    {
    public:
        using ValueType = T;
        using Iterator = T*;
        using ConstIterator = const T*;

        TFixedVectorBase(const TFixedVectorBase&) = delete;
        TFixedVectorBase(TFixedVectorBase&&) = delete;

        TFixedVectorBase& operator=(const TFixedVectorBase&) = delete;
        TFixedVectorBase& operator=(TFixedVectorBase&&) = delete;

        [[nodiscard]] size_t GetCount() const noexcept { return Count; }

        [[nodiscard]] size_t GetCapacity() const noexcept { return Storage.size(); }

        [[nodiscard]] size_t GetRemainingCapacity() const noexcept { return GetCapacity() - Count; }

        [[nodiscard]] bool IsEmpty() const noexcept { return Count == 0; }

        [[nodiscard]] bool IsFull() const noexcept { return Count == GetCapacity(); }

        [[nodiscard]] bool Add(const T& Item)
        {
            if (IsFull()) { return false; }

            Storage[Count] = Item;
            ++Count;

            return true;
        }

        [[nodiscard]] bool Add(T&& Item)
        {
            if (IsFull()) { return false; }

            Storage[Count] = std::move(Item);
            ++Count;

            return true;
        }

        [[nodiscard]] bool RemoveAt(size_t Index)
        {
            if (Index >= Count) { return false; }

            std::shift_left(begin() + Index, end(), 1);

            Storage[Count - 1] = T{};
            --Count;

            return true;
        }

        [[nodiscard]] bool RemoveAtSwap(size_t Index)
        {
            if (Index >= Count) { return false; }

            if (Index != Count - 1) { Storage[Index] = std::move(Storage[Count - 1]); }

            Storage[Count - 1] = T{};
            --Count;

            return true;
        }

        template <typename TPredicate>
        size_t RemoveIf(TPredicate&& Predicate)
        {
            const auto Removed = std::ranges::remove_if(*this, [&](const T& Item) { return std::invoke(Predicate, Item); });

            const auto RemovedCount = static_cast<size_t>(Removed.size());

            for (auto& Item : Removed)
            {
                Item = T{};
            }

            Count -= RemovedCount;

            return RemovedCount;
        }

        template <typename TPredicate>
        [[nodiscard]] T* FindIf(TPredicate&& Predicate)
        {
            const auto It = std::ranges::find_if(*this, [&](const T& Item) { return std::invoke(Predicate, Item); });

            return It != end() ? std::addressof(*It) : nullptr;
        }

        template <typename TPredicate>
        [[nodiscard]] const T* FindIf(TPredicate&& Predicate) const
        {
            const auto It = std::ranges::find_if(*this, std::ref(Predicate));

            return It != end() ? std::addressof(*It) : nullptr;
        }

        template <typename TPredicate>
        [[nodiscard]] bool ContainsIf(TPredicate&& Predicate) const
        { return std::ranges::any_of(*this, std::ref(Predicate)); }

        template <typename TPredicate>
        [[nodiscard]] size_t CountIf(TPredicate&& Predicate) const
        { return static_cast<size_t>(std::ranges::count_if(*this, std::ref(Predicate))); }

        void Clear()
        {
            for (auto& Item : *this)
            {
                Item = T{};
            }

            Count = 0;
        }

        [[nodiscard]] T& operator[](size_t Index) noexcept
        {
            assert(Index < Count);

            return Storage[Index];
        }

        [[nodiscard]] const T& operator[](size_t Index) const noexcept
        {
            assert(Index < Count);

            return Storage[Index];
        }

        [[nodiscard]] T* GetData() noexcept { return Storage.data(); }

        [[nodiscard]] const T* GetData() const noexcept { return Storage.data(); }

        [[nodiscard]] std::span<T> GetSpan() noexcept { return Storage.first(Count); }

        [[nodiscard]] std::span<const T> GetSpan() const noexcept { return Storage.first(Count); }

        [[nodiscard]] Iterator begin() noexcept { return GetData(); }

        [[nodiscard]] Iterator end() noexcept { return Count == 0 ? GetData() : GetData() + Count; }

        [[nodiscard]] ConstIterator begin() const noexcept { return GetData(); }

        [[nodiscard]] ConstIterator end() const noexcept { return Count == 0 ? GetData() : GetData() + Count; }

        [[nodiscard]] ConstIterator cbegin() const noexcept { return begin(); }

        [[nodiscard]] ConstIterator cend() const noexcept { return end(); }

    protected:
        TFixedVectorBase() noexcept = default;

        ~TFixedVectorBase() = default;

        void Initialize(std::span<T> InStorage) noexcept
        {
            Storage = InStorage;
            Count = 0;
        }

    private:
        std::span<T> Storage;

        size_t Count = 0;
    };


    template <typename T, size_t Capacity>
    class TFixedVector final : public TFixedVectorBase<T>
    {
    public:
        TFixedVector() { this->Initialize(Items); }

        TFixedVector(const TFixedVector& Other) : TFixedVector() { *this = Other; }

        TFixedVector(TFixedVector&& Other) noexcept : TFixedVector() { *this = std::move(Other); }

        TFixedVector& operator=(const TFixedVector& Other)
        {
            if (this == &Other) { return *this; }

            this->Clear();

            for (const auto& Item : Other)
            {
                static_cast<void>(this->Add(Item));
            }

            return *this;
        }

        TFixedVector& operator=(TFixedVector&& Other) noexcept
        {
            if (this == &Other) { return *this; }

            this->Clear();

            for (auto& Item : Other)
            {
                static_cast<void>(this->Add(std::move(Item)));
            }

            Other.Clear();

            return *this;
        }

        [[nodiscard]] static constexpr size_t GetStaticCapacity() noexcept { return Capacity; }

    private:
        std::array<T, Capacity> Items{};
    };
}
