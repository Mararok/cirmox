// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Framing/StreamFrameReader.h>

#include <cassert>

namespace Cirmox
{
    FStreamFrameReaderBase::FStreamFrameReaderBase(uint8_t Delimiter) noexcept : Delimiter(Delimiter) {}

    void FStreamFrameReaderBase::Initialize(std::span<uint8_t> InBuffer) noexcept
    {
        assert(InBuffer.size() > 1);

        Buffer = InBuffer;
        Reset();
    }

    EStreamFrameReadResult FStreamFrameReaderBase::Push(uint8_t Byte) noexcept
    {
        if (State == EState::Completed) { Reset(); }

        if (State == EState::Discarding)
        {
            if (Byte == Delimiter) { Reset(); }

            return EStreamFrameReadResult::Pending;
        }

        if (Byte == Delimiter)
        {
            if (Size == 0) { return EStreamFrameReadResult::Pending; }

            Buffer[Size++] = Byte;
            State = EState::Completed;

            return EStreamFrameReadResult::Completed;
        }

        if (Size >= Buffer.size() - 1)
        {
            Size = 0;
            State = EState::Discarding;

            return EStreamFrameReadResult::Overflow;
        }

        Buffer[Size++] = Byte;

        return EStreamFrameReadResult::Pending;
    }

    std::span<const uint8_t> FStreamFrameReaderBase::GetFrame() const noexcept
    {
        if (!HasFrame()) { return {}; }

        return Buffer.first(Size);
    }

    bool FStreamFrameReaderBase::HasFrame() const noexcept
    { return State == EState::Completed; }

    bool FStreamFrameReaderBase::IsDiscarding() const noexcept
    { return State == EState::Discarding; }

    size_t FStreamFrameReaderBase::GetCapacity() const noexcept
    { return Buffer.size(); }

    size_t FStreamFrameReaderBase::GetSize() const noexcept
    { return Size; }

    uint8_t FStreamFrameReaderBase::GetDelimiter() const noexcept
    { return Delimiter; }

    void FStreamFrameReaderBase::Reset() noexcept
    {
        Size = 0;
        State = EState::Collecting;
    }
}
