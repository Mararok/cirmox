// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <Cirmox/Platform/Time/EspSystemClock.h>

#include <cerrno>
#include <sys/time.h>
#include <utility>

namespace Cirmox
{
    FResult FEspSystemClock::SetTime(const FDateTime& Time)
    {
        const auto Timestamp = Time.ToUnixTimestamp();

        timeval Value{};

        if (!std::in_range<decltype(Value.tv_sec)>(Timestamp.Seconds)) { return Err(EErrorCode::OutOfRange, "System clock time out of range"); }

        Value.tv_sec = static_cast<decltype(Value.tv_sec)>(Timestamp.Seconds);
        Value.tv_usec = static_cast<decltype(Value.tv_usec)>(Timestamp.Nanoseconds / 1000);

        if (settimeofday(&Value, nullptr) != 0) { return Err(EErrorCode::PlatformError, "Failed to set system clock time", errno); }

        return Ok();
    }
}
