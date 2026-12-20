// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include <Cirmox/Util/Result.h>

using namespace Cirmox;

TEST_CASE (



"TResult success"
,
"[core][result]"
)
{
    SECTION("Stores a value")
    {
        auto Result = TResult<int>::Success(42);

        REQUIRE(Result.IsSuccess());
        CHECK_FALSE(Result.IsError());
        CHECK(static_cast<bool>(Result));
        CHECK(Result.GetValue() == 42);
    }

    SECTION("Provides mutable value access")
    {
        auto Result = TResult<int>::Success(42);

        REQUIRE(Result.IsSuccess());

        Result.GetValue() = 100;

        CHECK(Result.GetValue() == 100);
    }

    SECTION("Provides const value access")
    {
        const auto Result = TResult<int>::Success(42);

        REQUIRE(Result.IsSuccess());
        CHECK(Result.GetValue() == 42);
    }

    SECTION("Supports false as a successful value")
    {
        auto Result = TResult<bool>::Success(false);

        REQUIRE(Result.IsSuccess());
        CHECK(static_cast<bool>(Result));
        CHECK_FALSE(Result.GetValue());
    }

    SECTION("Supports non-trivial value types")
    {
        auto Result = TResult<std::string>::Success("Cirmox");

        REQUIRE(Result.IsSuccess());
        CHECK(Result.GetValue() == "Cirmox");
    }
}

TEST_CASE (



"TResult failure"
,
"[core][result]"
)
{
    SECTION("Stores complete error information")
    {
        auto Result = TResult<int>::Failure(EErrorCode::InvalidArgument, "Invalid value", -10);

        REQUIRE(Result.IsError());
        CHECK_FALSE(Result.IsSuccess());
        CHECK_FALSE(static_cast<bool>(Result));

        const auto& Error = Result.GetError();

        CHECK(Error.Code == EErrorCode::InvalidArgument);
        REQUIRE(Error.Message != nullptr);
        CHECK(std::string_view(Error.Message) == "Invalid value");
        CHECK(Error.NativeCode == -10);
    }

    SECTION("Supports default error parameters")
    {
        auto Result = TResult<int>::Failure(EErrorCode::OutOfMemory);

        REQUIRE(Result.IsError());

        const auto& Error = Result.GetError();

        CHECK(Error.Code == EErrorCode::OutOfMemory);
        CHECK(Error.Message == nullptr);
        CHECK(Error.NativeCode == 0);
    }

    SECTION("Accepts an existing error")
    {
        const FError Error{EErrorCode::PlatformError, "Platform failure", 123};

        auto Result = TResult<int>::Failure(Error);

        REQUIRE(Result.IsError());
        CHECK(Result.GetError().Code == Error.Code);
        CHECK(Result.GetError().Message == Error.Message);
        CHECK(Result.GetError().NativeCode == Error.NativeCode);
    }
}

TEST_CASE (



"TResult copy semantics"
,
"[core][result]"
)
{
    SECTION("Copies a successful result")
    {
        auto Original = TResult<std::string>::Success("Cirmox");
        auto Copy = Original;

        REQUIRE(Copy.IsSuccess());
        CHECK(Copy.GetValue() == Original.GetValue());

        Copy.GetValue() = "Modified";

        CHECK(Original.GetValue() == "Cirmox");
        CHECK(Copy.GetValue() == "Modified");
    }

    SECTION("Copies a failed result")
    {
        auto Original = TResult<int>::Failure(EErrorCode::Timeout, "Timeout", 10);
        auto Copy = Original;

        REQUIRE(Copy.IsError());
        CHECK(Copy.GetError().Code == Original.GetError().Code);
        CHECK(Copy.GetError().Message == Original.GetError().Message);
        CHECK(Copy.GetError().NativeCode == Original.GetError().NativeCode);
    }

    SECTION("Assigns a successful result to a failed result")
    {
        auto Source = TResult<int>::Success(42);
        auto Destination = TResult<int>::Failure(EErrorCode::Unknown);

        Destination = Source;

        REQUIRE(Destination.IsSuccess());
        CHECK(Destination.GetValue() == 42);
    }

    SECTION("Assigns a failed result to a successful result")
    {
        auto Source = TResult<int>::Failure(EErrorCode::Timeout);
        auto Destination = TResult<int>::Success(42);

        Destination = Source;

        REQUIRE(Destination.IsError());
        CHECK(Destination.GetError().Code == EErrorCode::Timeout);
    }
}

TEST_CASE (



"TResult move semantics"
,
"[core][result][move]"
)
{
    SECTION("Stores a move-only value")
    {
        auto Result = TResult<std::unique_ptr<int>>::Success(std::make_unique<int>(42));

        REQUIRE(Result.IsSuccess());
        REQUIRE(Result.GetValue() != nullptr);
        CHECK(*Result.GetValue() == 42);
    }

    SECTION("Move constructs a result")
    {
        auto Source = Ok(std::make_unique<int>(42));
        auto Destination = std::move(Source);

        REQUIRE(Destination.IsSuccess());
        REQUIRE(Destination.GetValue() != nullptr);
        CHECK(*Destination.GetValue() == 42);

        REQUIRE(Source.IsSuccess());
        CHECK(Source.GetValue() == nullptr);
    }

    SECTION("Move assigns a result")
    {
        auto Source = Ok(std::make_unique<int>(42));
        auto Destination = TResult<std::unique_ptr<int>>::Failure(EErrorCode::Unknown);

        Destination = std::move(Source);

        REQUIRE(Destination.IsSuccess());
        REQUIRE(Destination.GetValue() != nullptr);
        CHECK(*Destination.GetValue() == 42);

        REQUIRE(Source.IsSuccess());
        CHECK(Source.GetValue() == nullptr);
    }

    SECTION("Moves a value out of a result")
    {
        auto Result = Ok(std::make_unique<int>(42));

        REQUIRE(Result.IsSuccess());

        auto Value = std::move(Result).GetValue();

        REQUIRE(Value != nullptr);
        CHECK(*Value == 42);

        CHECK(Result.GetValue() == nullptr);
    }
}

TEST_CASE (



"TResult error propagation"
,
"[core][result]"
)
{
    auto Source = TResult<int>::Failure(EErrorCode::Timeout, "Timeout", 100);

    REQUIRE(Source.IsError());

    SECTION("Propagates to another value type")
    {
        TResult<std::string> Destination = Err(Source.GetError());

        REQUIRE(Destination.IsError());
        CHECK(Destination.GetError().Code == Source.GetError().Code);
        CHECK(Destination.GetError().Message == Source.GetError().Message);
        CHECK(Destination.GetError().NativeCode == Source.GetError().NativeCode);
    }

    SECTION("Propagates to a void result")
    {
        FResult Destination = Err(Source.GetError());

        REQUIRE(Destination.IsError());
        CHECK(Destination.GetError().Code == Source.GetError().Code);
        CHECK(Destination.GetError().Message == Source.GetError().Message);
        CHECK(Destination.GetError().NativeCode == Source.GetError().NativeCode);
    }
}

TEST_CASE (



"TResult compile-time contract"
,
"[core][result][constexpr]"
)
{
    SECTION("Supports constexpr operations")
    {
        STATIC_REQUIRE(TResult<int>::Success(42).IsSuccess());
        STATIC_REQUIRE(TResult<int>::Success(42).GetValue() == 42);
        STATIC_REQUIRE(TResult<int>::Failure(EErrorCode::Timeout).IsError());
        STATIC_REQUIRE(TResult<int>::Failure(EErrorCode::Timeout).GetError().Code == EErrorCode::Timeout);
    }

    SECTION("Preserves value categories")
    {
        STATIC_REQUIRE(std::is_same_v<decltype(std::declval<TResult<int>&>().GetValue()), int&>);
        STATIC_REQUIRE(std::is_same_v<decltype(std::declval<const TResult<int>&>().GetValue()), const int&>);
        STATIC_REQUIRE(std::is_same_v<decltype(std::declval<TResult<int>&&>().GetValue()), int&&>);
    }

    SECTION("Requires explicit success or failure construction")
    {
        STATIC_REQUIRE_FALSE(std::is_default_constructible_v<TResult<int>>);
        STATIC_REQUIRE_FALSE(std::is_convertible_v<int, TResult<int>>);
        STATIC_REQUIRE(std::is_convertible_v<std::unexpected<FError>, TResult<int>>);
    }

    SECTION("Preserves value type copy and move constraints")
    {
        STATIC_REQUIRE(std::is_copy_constructible_v<TResult<int>>);
        STATIC_REQUIRE(std::is_move_constructible_v<TResult<int>>);

        STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<TResult<std::unique_ptr<int>>>);
        STATIC_REQUIRE(std::is_move_constructible_v<TResult<std::unique_ptr<int>>>);
    }
}

TEST_CASE (



"User-defined error codes"
,
"[core][result]"
)
{
    SECTION("Recognizes framework errors")
    {
        CHECK_FALSE(IsUserDefinedError(EErrorCode::Unknown));
        CHECK_FALSE(IsUserDefinedError(EErrorCode::PlatformError));
        CHECK_FALSE(IsUserDefinedError(static_cast<EErrorCode>(0x7FFF)));
    }

    SECTION("Preserves user-defined error codes")
    {
        constexpr auto Code = static_cast<EErrorCode>(0x8001);

        auto Result = FResult::Failure(Code, "Custom error");

        REQUIRE(Result.IsError());
        CHECK(Result.GetError().Code == Code);
        CHECK(IsUserDefinedError(Result.GetError().Code));
    }
}
