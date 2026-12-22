// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <Cirmox/Platform/Time/EspDs3231Clock.h>

#include <cmath>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <sdkconfig.h>

using namespace Cirmox;

namespace
{
    constexpr ClockId TestClockId = 1;

    constexpr i2c_port_t TestPort = I2C_NUM_0;
    constexpr gpio_num_t TestSda = static_cast<gpio_num_t>(CONFIG_I2CDEV_DEFAULT_SDA_PIN);
    constexpr gpio_num_t TestScl = static_cast<gpio_num_t>(CONFIG_I2CDEV_DEFAULT_SCL_PIN);
}


TEST_CASE("FEspDs3231Clock uninitialized operations", "[clock][ds3231]")
{
    FEspDs3231Clock Clock(TestClockId);

    SECTION("Now fails before initialization")
    { CHECK(Clock.Now().IsError()); }

    SECTION("SetTime fails before initialization")
    { CHECK(Clock.SetTime(FDateTime{}).IsError()); }

    SECTION("GetTemperature fails before initialization")
    { CHECK(Clock.GetTemperature().IsError()); }
}

TEST_CASE("FEspDs3231Clock initialization", "[clock][ds3231][.hardware]")
{
    FEspDs3231Clock Clock(TestClockId);

    SECTION("Initialize succeeds")
    { REQUIRE(Clock.Initialize(TestPort, TestSda, TestScl).IsSuccess()); }

    SECTION("Clock is accessible after initialization")
    {
        REQUIRE(Clock.Initialize(TestPort, TestSda, TestScl).IsSuccess());

        CHECK(Clock.Now().IsSuccess());
        CHECK(Clock.GetTemperature().IsSuccess());
    }
}

TEST_CASE("FEspDs3231Clock resource lifecycle", "[clock][ds3231][.hardware]")
{
    for (int Index = 0; Index < 10; ++Index)
    {
        FEspDs3231Clock Clock(TestClockId);

        REQUIRE(Clock.Initialize(TestPort, TestSda, TestScl).IsSuccess());
        REQUIRE(Clock.Now().IsSuccess());
    }
}

TEST_CASE("FEspDs3231Clock hardware operations", "[clock][ds3231][.hardware]")
{
    FEspDs3231Clock Clock(TestClockId);

    REQUIRE(Clock.Initialize(I2C_NUM_0, GPIO_NUM_7, GPIO_NUM_8).IsSuccess());

    SECTION("Read current time")
    {
        const auto Result = Clock.Now();

        REQUIRE(Result.IsSuccess());
    }

    SECTION("Read temperature")
    {
        const auto Result = Clock.GetTemperature();

        REQUIRE(Result.IsSuccess());

        const auto Celsius = Result->To(ETemperatureUnit::Celsius);

        REQUIRE(Celsius.IsSuccess());

        CHECK(*Celsius >= -40.0f);
        CHECK(*Celsius <= 85.0f);
    }

    SECTION("temperature resolution")
    {
        const auto Temperature = Clock.GetTemperature();

        REQUIRE(Temperature.IsSuccess());

        const auto Celsius = Temperature->To(ETemperatureUnit::Celsius);

        REQUIRE(Celsius.IsSuccess());

        const float Scaled = *Celsius * 4.0f;

        CHECK(std::abs(Scaled - std::round(Scaled)) < 0.001f);
    }

    SECTION("time progresses")
    {
        const auto Before = Clock.Now();

        REQUIRE(Before.IsSuccess());

        vTaskDelay(pdMS_TO_TICKS(2100));

        const auto After = Clock.Now();

        REQUIRE(After.IsSuccess());

        CHECK(*After > *Before);
    }

    SECTION("writes and reads time")
    {
        const auto Time = *GENERATE(FDateTime::FromCalendar(2026, 1, 1, 0, 0, 0),
                                    FDateTime::FromCalendar(2026, 12, 31, 23, 59, 59),
                                    FDateTime::FromCalendar(2024, 2, 29, 12, 30, 45),
                                    FDateTime::FromCalendar(2000, 1, 1, 12, 0, 0),
                                    FDateTime::FromCalendar(2099, 12, 31, 12, 0, 0));

        REQUIRE(Clock.SetTime(Time).IsSuccess());

        const auto Result = Clock.Now();

        REQUIRE(Result.IsSuccess());

        CHECK(*Result >= Time);
        CHECK(*Result <= Time + std::chrono::seconds(1));
    }
}
