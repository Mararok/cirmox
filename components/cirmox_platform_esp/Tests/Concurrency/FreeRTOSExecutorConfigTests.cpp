// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include <Cirmox/Platform/Concurrency/FreeRTOSExecutor.h>

using namespace Cirmox;

TEST_CASE("FreeRTOSExecutorConfig validation", "[platform][executor][freertos]")
{
    FFreeRTOSExecutorConfig Config;

    SECTION("Default configuration is valid")
    { CHECK(Config.Validate().IsSuccess()); }

    SECTION("Custom configuration is valid")
    {
        Config.Name = "TestExecutor";
        Config.StackSize = 8192;
        Config.Priority = 1;
        Config.CoreId = 0;

        CHECK(Config.Validate().IsSuccess());
    }

    SECTION("Null name is invalid")
    {
        Config.Name = nullptr;

        CHECK_FALSE(Config.Validate().IsSuccess());
    }

    SECTION("Empty name is invalid")
    {
        Config.Name = "";

        CHECK_FALSE(Config.Validate().IsSuccess());
    }

    SECTION("Zero stack size is invalid")
    {
        Config.StackSize = 0;

        CHECK_FALSE(Config.Validate().IsSuccess());
    }

    SECTION("Minimum priority is valid")
    {
        Config.Priority = 0;

        CHECK(Config.Validate().IsSuccess());
    }

    SECTION("Maximum priority is valid")
    {
        Config.Priority = configMAX_PRIORITIES - 1;

        CHECK(Config.Validate().IsSuccess());
    }

    SECTION("Priority exceeding maximum is invalid")
    {
        Config.Priority = configMAX_PRIORITIES;

        CHECK_FALSE(Config.Validate().IsSuccess());
    }

    SECTION("No core affinity is valid")
    {
        Config.CoreId = tskNO_AFFINITY;

        CHECK(Config.Validate().IsSuccess());
    }

    SECTION("All available core IDs are valid")
    {
        for (BaseType_t CoreId = 0; CoreId < configNUMBER_OF_CORES; ++CoreId)
        {
            Config.CoreId = CoreId;

            CHECK(Config.Validate().IsSuccess());
        }
    }

    SECTION("Negative core ID is invalid")
    {
        Config.CoreId = -2;

        CHECK_FALSE(Config.Validate().IsSuccess());
    }

    SECTION("Core ID exceeding available cores is invalid")
    {
        Config.CoreId = configNUMBER_OF_CORES;

        CHECK_FALSE(Config.Validate().IsSuccess());
    }
}
