// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Encoding/Cobs.h>


namespace Cirmox::Cobs
{
    TResult<size_t> Encode(std::span<const uint8_t> Input, std::span<uint8_t> Output)
    {
        if (Output.empty()) { return Err(EErrorCode::CapacityExceeded); }

        size_t CodeIndex = 0;
        size_t WriteIndex = 1;

        uint8_t Code = 1;

        for (const auto Byte : Input)
        {
            if (Byte != 0)
            {
                if (WriteIndex >= Output.size()) { return Err(EErrorCode::CapacityExceeded); }

                Output[WriteIndex++] = Byte;

                if (++Code != 0xFF) { continue; }
            }

            Output[CodeIndex] = Code;

            if (WriteIndex >= Output.size()) { return Err(EErrorCode::CapacityExceeded); }

            CodeIndex = WriteIndex++;
            Code = 1;
        }

        Output[CodeIndex] = Code;

        return Ok(WriteIndex);
    }

    TResult<size_t> Decode(std::span<const uint8_t> Input, std::span<uint8_t> Output)
    {
        if (Input.empty()) { return Err(EErrorCode::InvalidArgument); }

        size_t ReadIndex = 0;
        size_t WriteIndex = 0;

        while (ReadIndex < Input.size())
        {
            const uint8_t Code = Input[ReadIndex++];

            if (Code == 0) { return Err(EErrorCode::InvalidArgument); }

            const size_t Count = Code - 1;

            if (Count > Input.size() - ReadIndex) { return Err(EErrorCode::InvalidArgument); }
            if (Count > Output.size() - WriteIndex) { return Err(EErrorCode::CapacityExceeded); }

            for (size_t Index = 0; Index < Count; ++Index)
            {
                const auto Byte = Input[ReadIndex++];

                if (Byte == 0) { return Err(EErrorCode::InvalidArgument); }

                Output[WriteIndex++] = Byte;
            }

            if (Code != 0xFF && ReadIndex < Input.size())
            {
                if (WriteIndex >= Output.size()) { return Err(EErrorCode::CapacityExceeded); }

                Output[WriteIndex++] = 0;
            }
        }

        return Ok(WriteIndex);
    }
} // namespace Cirmox::Cobs
