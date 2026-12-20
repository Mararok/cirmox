// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <catch2/catch_test_macros.hpp>

#define CIRMOX_CHECK_ERROR(Expression, ExpectedCode)                                                                                                           \
    do                                                                                                                                                         \
    {                                                                                                                                                          \
        const auto& TestResult = (Expression);                                                                                                                 \
        REQUIRE(TestResult.IsError());                                                                                                                         \
        CHECK(TestResult.GetError().Code == (ExpectedCode));                                                                                                   \
    } while (false)
