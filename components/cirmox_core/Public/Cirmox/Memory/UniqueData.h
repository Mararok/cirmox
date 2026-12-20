// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Memory/UniqueBuffer.h>
#include <utility>

namespace Cirmox
{
    class FUniqueData
    {
    public:
        using ReleaseHandler = void (*)(void* Data, const void* Context) noexcept;

        FUniqueData() noexcept = default;

        explicit FUniqueData(FUniqueBuffer&& Buffer, ReleaseHandler Release = nullptr, const void* Context = nullptr) noexcept :
            Buffer(std::move(Buffer)), Release(Release), Context(Context)
        {
        }

        ~FUniqueData() { Reset(); }

        FUniqueData(const FUniqueData&) = delete;
        FUniqueData& operator=(const FUniqueData&) = delete;

        FUniqueData(FUniqueData&& Other) noexcept :
            Buffer(std::move(Other.Buffer)), Release(std::exchange(Other.Release, nullptr)), Context(std::exchange(Other.Context, nullptr))
        {
        }

        FUniqueData& operator=(FUniqueData&& Other) noexcept
        {
            if (this != &Other)
            {
                Reset();

                Buffer = std::move(Other.Buffer);
                Release = std::exchange(Other.Release, nullptr);
                Context = std::exchange(Other.Context, nullptr);
            }

            return *this;
        }

        [[nodiscard]] void* Get() noexcept { return Buffer.GetData(); }
        [[nodiscard]] const void* Get() const noexcept { return Buffer.GetData(); }

        [[nodiscard]] std::size_t GetSize() const noexcept { return Buffer.GetSize(); }

        [[nodiscard]] bool IsValid() const noexcept { return Get() != nullptr; }

        explicit operator bool() const noexcept { return IsValid(); }

        void Reset() noexcept
        {
            if (Get() && Release) { Release(Get(), Context); }

            Release = nullptr;
            Context = nullptr;

            Buffer.Reset();
        }

        void Swap(FUniqueData& Other) noexcept
        {
            using std::swap;

            swap(Buffer, Other.Buffer);
            swap(Release, Other.Release);
            swap(Context, Other.Context);
        }

    private:
        FUniqueBuffer Buffer;
        ReleaseHandler Release = nullptr;
        const void* Context = nullptr;
    };

    template <typename T>
    class TUniqueData
    {
    public:
        TUniqueData() noexcept = default;

        explicit TUniqueData(FUniqueData&& Data) noexcept : Data(std::move(Data)) {}

        TUniqueData(const TUniqueData&) = delete;
        TUniqueData& operator=(const TUniqueData&) = delete;

        TUniqueData(TUniqueData&&) noexcept = default;
        TUniqueData& operator=(TUniqueData&&) noexcept = default;

        [[nodiscard]] T* Get() noexcept { return static_cast<T*>(Data.Get()); }
        [[nodiscard]] const T* Get() const noexcept { return static_cast<const T*>(Data.Get()); }

        [[nodiscard]] std::size_t GetSize() const noexcept { return Data.GetSize(); }

        [[nodiscard]] bool IsValid() const noexcept { return Data.IsValid(); }

        T* operator->() noexcept { return Get(); }
        const T* operator->() const noexcept { return Get(); }

        T& operator*() noexcept { return *Get(); }
        const T& operator*() const noexcept { return *Get(); }

        explicit operator bool() const noexcept { return IsValid(); }

        void Reset() noexcept { Data.Reset(); }

        void Swap(TUniqueData& Other) noexcept { Data.Swap(Other.Data); }

        [[nodiscard]] FUniqueData IntoUntyped() && noexcept { return std::move(Data); }

    private:
        FUniqueData Data;
    };
}
