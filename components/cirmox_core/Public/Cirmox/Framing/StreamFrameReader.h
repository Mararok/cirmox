// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace Cirmox
{
    enum class EStreamFrameReadResult : uint8_t
    {
        Pending,
        Completed,
        Overflow
    };

    class FStreamFrameReaderBase
    {
    public:
        FStreamFrameReaderBase(const FStreamFrameReaderBase&) = delete;
        FStreamFrameReaderBase& operator=(const FStreamFrameReaderBase&) = delete;

        [[nodiscard]] EStreamFrameReadResult Push(uint8_t Byte) noexcept;

        [[nodiscard]] std::span<const uint8_t> GetFrame() const noexcept;

        [[nodiscard]] bool HasFrame() const noexcept;
        [[nodiscard]] bool IsDiscarding() const noexcept;

        [[nodiscard]] size_t GetCapacity() const noexcept;
        [[nodiscard]] size_t GetSize() const noexcept;
        [[nodiscard]] uint8_t GetDelimiter() const noexcept;

        void Reset() noexcept;

    protected:
        explicit FStreamFrameReaderBase(uint8_t Delimiter) noexcept;
        ~FStreamFrameReaderBase() = default;

        void Initialize(std::span<uint8_t> InBuffer) noexcept;

    private:
        enum class EState : uint8_t
        {
            Collecting,
            Completed,
            Discarding
        };

        std::span<uint8_t> Buffer;
        size_t Size = 0;
        const uint8_t Delimiter;
        EState State = EState::Collecting;
    };

    template <size_t Capacity>
    class TStreamFrameReader final : public FStreamFrameReaderBase
    {
        static_assert(Capacity > 1);

    public:
        explicit TStreamFrameReader(uint8_t Delimiter = 0x00) noexcept : FStreamFrameReaderBase(Delimiter) { Initialize(Storage); }

    private:
        std::array<uint8_t, Capacity> Storage;
    };
}
