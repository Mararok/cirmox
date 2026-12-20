// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <algorithm>
#include <array>
#include "catch2/catch_test_macros.hpp"

#include <driver/uart.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <Cirmox/Platform/Messaging/EspUartMessageTransport.h>
#include <Cirmox/Testing/Catch2.h>


using namespace Cirmox;

namespace
{
    class FUartLoopbackFixture
    {
    public:
        static constexpr uart_port_t Port = UART_NUM_1;

        FUartLoopbackFixture()
        {
            REQUIRE_FALSE(uart_is_driver_installed(Port));

            uart_config_t Config{};

            Config.baud_rate = 115200;
            Config.data_bits = UART_DATA_8_BITS;
            Config.parity = UART_PARITY_DISABLE;
            Config.stop_bits = UART_STOP_BITS_1;
            Config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
            Config.source_clk = UART_SCLK_DEFAULT;

            REQUIRE(uart_param_config(Port, &Config) == ESP_OK);
            REQUIRE(uart_driver_install(Port, 2048, 2048, 0, nullptr, 0) == ESP_OK);

            const auto Result = uart_set_loop_back(Port, true);

            if (Result != ESP_OK) { uart_driver_delete(Port); }

            REQUIRE(Result == ESP_OK);
        }

        ~FUartLoopbackFixture()
        {
            uart_set_loop_back(Port, false);
            uart_driver_delete(Port);
        }

        FUartLoopbackFixture(const FUartLoopbackFixture&) = delete;
        FUartLoopbackFixture& operator=(const FUartLoopbackFixture&) = delete;
    };
} // namespace
