// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_session.hpp>

#include <cstdio>
#include <string>

#include <sdkconfig.h>

#include <esp_err.h>
#include <i2cdev.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <thread>

namespace
{
    std::string ReadLine()
    {
        std::string Line;

        while (true)
        {
            const int Character = std::getchar();

            if (Character == EOF)
            {
                std::clearerr(stdin);
                vTaskDelay(pdMS_TO_TICKS(20));
                continue;
            }

            if (Character == '\n') { break; }

            if (Character == '\r') { continue; }

            if (Character == '\b' || Character == 127)
            {
                if (!Line.empty())
                {
                    Line.pop_back();
                    std::printf("\b \b");
                    std::fflush(stdout);
                }

                continue;
            }

            Line.push_back(static_cast<char>(Character));

            std::putchar(Character);
            std::fflush(stdout);
        }

        std::printf("\n");

        return Line;
    }

    int RunTests(Catch::Session& Session, const std::string& Filter, bool ListTests = false)
    {
        Catch::ConfigData Config;

        Config.listTests = ListTests;

        if (!Filter.empty()) { Config.testsOrTags.push_back(Filter); }

        Session.useConfigData(Config);

        return Session.run();
    }

    void RunInteractive(Catch::Session& Session)
    {
        std::printf("\nCirmox Test Runner\n");
        std::printf("==================\n");
        std::printf("Enter a Catch2 filter or command.\n");
        std::printf("Commands: help, list, all, exit\n\n");

        while (true)
        {
            std::printf("cirmox> ");
            std::fflush(stdout);

            const auto Input = ReadLine();

            if (Input == "exit") { break; }

            if (Input == "help")
            {
                std::printf("help       Show available commands\n");
                std::printf("list       List registered tests\n");
                std::printf("all        Run all tests, including hidden tests\n");
                std::printf("exit       Exit test runner\n");
                std::printf("[tag]      Run tests matching tag\n");
                std::printf("<empty>    Run default test filter\n\n");

                continue;
            }

            if (Input == "list")
            {
                RunTests(Session, "*", true);
                continue;
            }

            const auto Filter = Input == "all" ? "*" : Input.empty() ? CONFIG_CIRMOX_TEST_FILTER : Input;

            const int Result = RunTests(Session, Filter);

            std::printf("\nTest runner exit code: %d\n\n", Result);
        }
    }
}

extern "C" void app_main()
{
    std::thread TestThread(
        []()
        {
            ESP_ERROR_CHECK(i2cdev_init());

            Catch::Session Session;

#if CONFIG_CIRMOX_TEST_INTERACTIVE
            RunInteractive(Session);
#else
            RunTests(Session, CONFIG_CIRMOX_TEST_FILTER);
#endif

            ESP_ERROR_CHECK(i2cdev_done());
        });

    TestThread.join();
}
