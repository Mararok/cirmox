// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Framing/CobsFraming.h>

#include <algorithm>

#include <Cirmox/Hash/Crc32.h>

namespace Cirmox::Messaging::Transport::CobsCrc32Framing
{
    namespace
    {
        void WriteChecksum(uint32_t Value, std::span<uint8_t> Output) noexcept
        {
            for (size_t Index = 0; Index < ChecksumSize; ++Index)
            {
                Output[Index] = static_cast<uint8_t>(Value >> (Index * 8));
            }
        }

        uint32_t ReadChecksum(std::span<const uint8_t> Input) noexcept
        {
            uint32_t Value = 0;

            for (size_t Index = 0; Index < ChecksumSize; ++Index)
            {
                Value |= static_cast<uint32_t>(Input[Index]) << (Index * 8);
            }

            return Value;
        }
    } // namespace

    TResult<size_t> Encode(std::span<const uint8_t> Payload, std::span<uint8_t> Output, std::span<uint8_t> Scratch)
    {
        if (Output.empty()) { return Err(EErrorCode::CapacityExceeded); }

        if (Scratch.size() < ChecksumSize || Payload.size() > Scratch.size() - ChecksumSize) { return Err(EErrorCode::CapacityExceeded); }

        const auto Checksum = Crc32::Compute(Payload);

        std::ranges::copy(Payload, Scratch.begin());

        WriteChecksum(Checksum, Scratch.subspan(Payload.size(), ChecksumSize));

        const auto Result = Cobs::Encode(Scratch.first(GetRequiredScratchSize(Payload.size())), Output.first(Output.size() - 1));

        if (!Result) { return Err(Result.GetError()); }

        const auto EncodedSize = Result.GetValue();

        Output[EncodedSize] = Delimiter;

        return Ok(EncodedSize + 1);
    }

    TResult<size_t> Decode(std::span<const uint8_t> Frame, std::span<uint8_t> Output)
    {
        if (Frame.empty() || Frame.back() != Delimiter) { return Err(EErrorCode::InvalidArgument); }

        const auto Result = Cobs::Decode(Frame.first(Frame.size() - 1), Output);

        if (!Result) { return Err(Result.GetError()); }

        const auto DecodedSize = Result.GetValue();

        if (DecodedSize < ChecksumSize) { return Err(EErrorCode::InvalidArgument); }

        const auto PayloadSize = DecodedSize - ChecksumSize;
        const auto ExpectedChecksum = ReadChecksum(Output.subspan(PayloadSize, ChecksumSize));

        if (Crc32::Compute(Output.first(PayloadSize)) != ExpectedChecksum) { return Err(EErrorCode::ChecksumMismatch); }

        return Ok(PayloadSize);
    }
}
