// Copyright (c) 2026-present Andrzej Wasiak. All rights reserved.

#include <thread>
#include <cstdio>

#include <catch2/catch_session.hpp>

extern "C" void app_main()
{
    std::thread TestThread([]()
    {
        Catch::Session Session;

        const int Result = Session.run();

        printf("Catch2 exit code: %d\n", Result);
    });

    TestThread.join();
}
