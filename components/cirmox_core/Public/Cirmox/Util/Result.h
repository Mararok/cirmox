// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstdint>
#include <expected>
#include <type_traits>
#include <utility>

namespace Cirmox
{
    namespace ErrorCodeRange
    {
        inline constexpr uint16_t FrameworkBegin = 0x0001;
        inline constexpr uint16_t FrameworkEnd = 0x3FFF;

        inline constexpr uint16_t ExtensionBegin = 0x4000;
        inline constexpr uint16_t ExtensionEnd = 0x7FFF;

        inline constexpr uint16_t UserDefinedBegin = 0x8000;
        inline constexpr uint16_t UserDefinedEnd = 0xFFFF;
    } // namespace ErrorCodeRange


    enum class EErrorCode : uint16_t
    {
        // General
        None = 0,
        Unknown = 1,
        InternalError = 2,
        NotSupported = 3,
        NotImplemented = 4,
        PermissionDenied = 5,

        // Arguments and state
        InvalidArgument = 100,
        InvalidState = 101,
        InvalidOperation = 102,
        OutOfRange = 103,
        NotInitialized = 104,
        AlreadyInitialized = 105,

        // Resources and memory
        NotFound = 200,
        AlreadyExists = 201,
        OutOfMemory = 202,
        ResourceExhausted = 203,
        BufferTooSmall = 204,
        CapacityExceeded = 205,
        ResourceUnavailable = 206,

        // Execution and concurrency
        Timeout = 300,
        Busy = 301,
        Cancelled = 302,
        WouldBlock = 303,
        Interrupted = 304,

        // Input/output
        IOError = 400,
        ReadFailed = 401,
        WriteFailed = 402,
        EndOfStream = 403,
        StorageFull = 404,

        // Data and serialization
        InvalidData = 500,
        CorruptedData = 501,
        InvalidFormat = 502,
        SerializationFailed = 503,
        DeserializationFailed = 504,
        VersionMismatch = 505,
        ChecksumMismatch = 506,

        // Communication
        ConnectionFailed = 600,
        ConnectionLost = 601,
        NotConnected = 602,
        ProtocolError = 603,
        SendFailed = 604,
        ReceiveFailed = 605,

        // Security
        AuthenticationFailed = 700,
        IntegrityCheckFailed = 701,

        // Platform and hardware
        PlatformError = 800,
        HardwareError = 801,
        DeviceNotReady = 802,
        DeviceNotFound = 803,
    };

    [[nodiscard]] constexpr bool IsUserDefinedError(EErrorCode Code) noexcept
    { return static_cast<uint16_t>(Code) >= static_cast<uint16_t>(ErrorCodeRange::UserDefinedBegin); }

    struct FError
    {
        EErrorCode Code = EErrorCode::Unknown;
        const char* Message = nullptr;
        int32_t NativeCode = 0;
    };

    template <typename T>
    class [[nodiscard]] TResult
    {
    public:
        constexpr TResult(std::unexpected<FError> Error) : Storage(std::move(Error)) {}

        [[nodiscard]] constexpr bool IsSuccess() const noexcept { return Storage.has_value(); }
        [[nodiscard]] constexpr bool IsError() const noexcept { return !Storage.has_value(); }

        constexpr explicit operator bool() const noexcept { return IsSuccess(); }

        constexpr T& operator*() & noexcept { return *Storage; }
        constexpr const T& operator*() const& noexcept { return *Storage; }
        constexpr T&& operator*() && noexcept { return *std::move(Storage); }
        constexpr const T&& operator*() const&& noexcept { return *std::move(Storage); }

        constexpr T* operator->() noexcept { return std::addressof(*Storage); }
        constexpr const T* operator->() const noexcept { return std::addressof(*Storage); }

        [[nodiscard]] constexpr const FError& GetError() const& noexcept { return Storage.error(); }
        [[nodiscard]] constexpr FError GetError() && { return std::move(Storage).error(); }
        [[nodiscard]] constexpr FError GetError() const&& { return Storage.error(); }

        static constexpr TResult Success(T Value) { return TResult(std::move(Value)); }

        static constexpr TResult Failure(EErrorCode Code, const char* Message = nullptr, int32_t NativeCode = 0)
        { return Failure(FError{Code, Message, NativeCode}); }

        static constexpr TResult Failure(FError Error) { return TResult(std::unexpected(std::move(Error))); }

    private:
        constexpr explicit TResult(T Value) : Storage(std::move(Value)) {}

        std::expected<T, FError> Storage;
    };

    template <>
    class [[nodiscard]] TResult<void>
    {
    public:
        constexpr TResult(std::unexpected<FError> Error) : Storage(std::move(Error)) {}

        [[nodiscard]] constexpr bool IsSuccess() const noexcept { return Storage.has_value(); }
        [[nodiscard]] constexpr bool IsError() const noexcept { return !Storage.has_value(); }

        constexpr explicit operator bool() const noexcept { return IsSuccess(); }

        [[nodiscard]] constexpr const FError& GetError() const& noexcept { return Storage.error(); }
        [[nodiscard]] constexpr FError GetError() && { return std::move(Storage).error(); }
        [[nodiscard]] constexpr FError GetError() const&& { return Storage.error(); }

        static constexpr TResult Success() { return {}; }

        static constexpr TResult Failure(EErrorCode Code, const char* Message = nullptr, int32_t NativeCode = 0)
        { return Failure(FError{Code, Message, NativeCode}); }

        static constexpr TResult Failure(FError Error) { return TResult(std::unexpected(std::move(Error))); }

    private:
        constexpr TResult() = default;

        std::expected<void, FError> Storage;
    };

    using FResult = TResult<void>;

    [[nodiscard]] constexpr FResult Ok()
    { return FResult::Success(); }

    template <typename T>
    [[nodiscard]] constexpr TResult<std::decay_t<T>> Ok(T&& Value)
    { return TResult<std::decay_t<T>>::Success(std::forward<T>(Value)); }

    [[nodiscard]] constexpr std::unexpected<FError> Err(EErrorCode Code, const char* Message = nullptr, int32_t NativeCode = 0)
    { return std::unexpected(FError{.Code = Code, .Message = Message, .NativeCode = NativeCode}); }

    [[nodiscard]] constexpr std::unexpected<FError> Err(FError Error)
    { return std::unexpected(std::move(Error)); }
}
