// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include <array>

#include <Cirmox/Messaging/Transport/InMemoryMessageTransport.h>

using namespace Cirmox;

TEST_CASE("MemoryMessageTransport", "[Messaging][Transport]")
{
    FInMemoryMessageTransport TransportA;
    FInMemoryMessageTransport TransportB;

    const std::array<uint8_t, 4> Data{1, 2, 3, 4};
    std::array<uint8_t, 4> Buffer{};

    SECTION("When transport is disconnected")
    {
        const auto Result = TransportA.Send(Data);
        REQUIRE(Result.IsError());
        CHECK(Result.GetError().Code == EErrorCode::InvalidState);
    }

    SECTION("Given connected transports")
    {
        TransportA.Connect(TransportB);

        SECTION("When no packets are available")
        {
            const auto Result = TransportB.Receive(Buffer);

            REQUIRE(Result);
            CHECK(Result.GetValue() == 0);
        }

        SECTION("When a packet is sent")
        {
            REQUIRE(TransportA.Send(Data));

            CHECK(TransportA.GetPendingCount() == 0);
            CHECK(TransportB.GetPendingCount() == 1);

            SECTION("Then the peer receives the packet")
            {
                const auto Result = TransportB.Receive(Buffer);

                REQUIRE(Result);
                CHECK(Result.GetValue() == Data.size());
                CHECK(Buffer == Data);
                CHECK(TransportB.GetPendingCount() == 0);
            }

            SECTION("When the receive buffer is too small")
            {
                std::array<uint8_t, 2> SmallBuffer{};

                const auto Result = TransportB.Receive(SmallBuffer);
                REQUIRE(Result.IsError());
                CHECK(Result.GetError().Code == EErrorCode::CapacityExceeded);
                CHECK(TransportB.GetPendingCount() == 1);
            }
        }

        SECTION("When multiple packets are sent")
        {
            const std::array<uint8_t, 4> OtherData{5, 6, 7, 8};

            REQUIRE(TransportA.Send(Data));
            REQUIRE(TransportA.Send(OtherData));

            REQUIRE(TransportB.Receive(Buffer));
            CHECK(Buffer == Data);

            REQUIRE(TransportB.Receive(Buffer));
            CHECK(Buffer == OtherData);

            CHECK(TransportB.GetPendingCount() == 0);
        }

        SECTION("When packets are sent in both directions")
        {
            REQUIRE(TransportA.Send(Data));
            REQUIRE(TransportB.Send(Data));

            CHECK(TransportA.GetPendingCount() == 1);
            CHECK(TransportB.GetPendingCount() == 1);
        }
    }
}
