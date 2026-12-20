// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include <Cirmox/Messaging/LocalMessageEndpoint.h>
#include <Cirmox/Messaging/MessageBus.h>
#include <Cirmox/Messaging/RemoteMessageEndpoint.h>
#include <Cirmox/Messaging/Transport/MessageConnection.h>

#include <Cirmox/Messaging/ProtobufMessageEnvelopeCodec.h>
#include <Cirmox/Serialization/ProtobufSerializer.h>

#include <Cirmox/Testing/Catch2.h>

#include "Cirmox/Concurrency/Executors.h"
#include "Cirmox/Memory/FaultInjectionAllocator.h"
#include "Cirmox/Memory/HeapAllocator.h"
#include "Cirmox/Memory/TrackingAllocator.h"
#include "Cirmox/Messaging/Transport/InMemoryMessageTransport.h"
#include "Fixtures/TestData.pb.h"

using namespace Cirmox;

CIRMOX_DECLARE_COMMAND(CirmoxTest_RemoteCommand, 0x2001);

CIRMOX_DECLARE_RESPONSE(CirmoxTest_RemoteResponse, 0x2002);

CIRMOX_DECLARE_QUERY(CirmoxTest_RemoteQuery, 0x2003, CirmoxTest_RemoteResponse);

struct FRemoteDevice
{
    FHeapAllocator HeapAllocator;
    FFaultInjectionAllocator FaultAllocator{HeapAllocator};
    FTrackingAllocator Allocator{FaultAllocator};

    FProtobufSerializer Serializer{Allocator};
    FMessageEnvelopeFactory Factory{Allocator};
    FProtobufMessageEnvelopeCodec Codec{Serializer, Factory};

    FInlineExecutor Executor;
    FMessageBus Bus{Factory};

    FInMemoryMessageTransport Transport;
    TMessageConnection<256> Connection{Bus, Codec, Transport};

    FLocalMessageEndpoint LocalEndpoint;
    FRemoteMessageEndpoint RemoteEndpoint;

    FRemoteDevice(MessageEndpointId LocalId, MessageEndpointId RemoteId) : LocalEndpoint(LocalId, Executor), RemoteEndpoint(RemoteId, Connection)
    {
        RegisterType<CirmoxTest_RemoteCommand>(CirmoxTest_RemoteCommand_fields);
        RegisterType<CirmoxTest_RemoteQuery>(CirmoxTest_RemoteQuery_fields);
        RegisterType<CirmoxTest_RemoteResponse>(CirmoxTest_RemoteResponse_fields);

        REQUIRE(Bus.Register(LocalEndpoint));
        REQUIRE(Bus.Register(RemoteEndpoint));
    }

    template <CMessage T>
    void RegisterType(const pb_msgdesc_t* Descriptor)
    { REQUIRE(Serializer.Register(MessageTypeIdOf<T>, Descriptor, sizeof(T), alignof(T))); }
};

TEST_CASE("Remote messaging between independent devices", "[Messaging][Remote][Integration]")
{
    constexpr MessageEndpointId EndpointIdA = 100;
    constexpr MessageEndpointId EndpointIdB = 200;

    FRemoteDevice DeviceA(EndpointIdA, EndpointIdB);
    FRemoteDevice DeviceB(EndpointIdB, EndpointIdA);

    DeviceA.Transport.Connect(DeviceB.Transport);

    SECTION("When no messages are available")
    {
        const auto Result = DeviceA.Connection.Receive();

        REQUIRE(Result);
        CHECK_FALSE(Result.GetValue());
    }

    SECTION("When a remote command is sent")
    {
        size_t Calls = 0;
        int32_t Value = 0;

        auto Handler = [&](const CirmoxTest_RemoteCommand& Message, const FMessageEnvelopeHeader& Header)
        {
            ++Calls;
            Value = Message.value;

            CHECK(Header.Source == EndpointIdA);
            CHECK(Header.Destination == EndpointIdB);
            CHECK(Header.Kind == EMessageKind::Command);
        };

        REQUIRE(DeviceB.LocalEndpoint.Bind<CirmoxTest_RemoteCommand>(Handler));

        REQUIRE(DeviceA.Bus.Send(EndpointIdA, EndpointIdB, CirmoxTest_RemoteCommand{42}));

        CHECK(Calls == 0);
        CHECK(DeviceB.Transport.GetPendingCount() == 1);

        const auto Received = DeviceB.Connection.Receive();

        REQUIRE(Received);
        CHECK(Received.GetValue());

        CHECK(Calls == 1);
        CHECK(Value == 42);
        CHECK(DeviceB.Transport.GetPendingCount() == 0);
    }

    SECTION("When a remote query is sent")
    {
        size_t QueryCalls = 0;
        size_t ResponseCalls = 0;

        int32_t ResponseValue = 0;
        MessageId CorrelationId = MessageIds::Invalid;

        auto QueryHandler = [&](const CirmoxTest_RemoteQuery& Message, const FMessageEnvelopeHeader& Header)
        {
            ++QueryCalls;

            REQUIRE(DeviceB.Bus.Reply(Header, CirmoxTest_RemoteResponse{Message.value * 2}));
        };

        auto ResponseHandler = [&](const CirmoxTest_RemoteResponse& Message, const FMessageEnvelopeHeader& Header)
        {
            ++ResponseCalls;
            ResponseValue = Message.value;
            CorrelationId = Header.CorrelationId;

            CHECK(Header.Source == EndpointIdB);
            CHECK(Header.Destination == EndpointIdA);
        };

        REQUIRE(DeviceB.LocalEndpoint.Bind<CirmoxTest_RemoteQuery>(QueryHandler));

        const auto Binding = DeviceA.LocalEndpoint.BindResponse<CirmoxTest_RemoteResponse>(ResponseHandler);

        REQUIRE(Binding);

        const auto Request = DeviceA.Bus.Send(EndpointIdA, EndpointIdB, CirmoxTest_RemoteQuery{21}, Binding.GetValue());

        REQUIRE(Request);

        CHECK(DeviceA.LocalEndpoint.GetPendingRequestCount() == 1);
        CHECK(QueryCalls == 0);
        CHECK(ResponseCalls == 0);

        SECTION("Then the remote device receives the query and sends a response")
        {
            const auto Received = DeviceB.Connection.Receive();

            REQUIRE(Received);
            CHECK(Received.GetValue());

            CHECK(QueryCalls == 1);
            CHECK(ResponseCalls == 0);
            CHECK(DeviceA.Transport.GetPendingCount() == 1);

            SECTION("Then the source device receives the correlated response")
            {
                const auto Response = DeviceA.Connection.Receive();

                REQUIRE(Response);
                CHECK(Response.GetValue());

                CHECK(ResponseCalls == 1);
                CHECK(ResponseValue == 42);
                CHECK(CorrelationId == Request.GetValue());

                CHECK(DeviceA.LocalEndpoint.GetPendingRequestCount() == 0);
            }
        }
    }

    SECTION("When a remote message cannot be decoded due to allocation failure")
    {
        REQUIRE(DeviceA.Bus.Send(EndpointIdA, EndpointIdB, CirmoxTest_RemoteCommand{42}));

        DeviceB.FaultAllocator.SetFailAllocations(true);

        CIRMOX_CHECK_ERROR(DeviceB.Connection.Receive(), EErrorCode::OutOfMemory);
    }

    CHECK_FALSE(DeviceA.Allocator.HasActiveAllocations());
    CHECK_FALSE(DeviceB.Allocator.HasActiveAllocations());
}
