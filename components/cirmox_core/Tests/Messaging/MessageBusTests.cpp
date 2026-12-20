// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include <limits>

#include <Cirmox/Memory/FaultInjectionAllocator.h>
#include <Cirmox/Memory/HeapAllocator.h>
#include <Cirmox/Memory/TrackingAllocator.h>
#include <Cirmox/Messaging/MessageBus.h>

using namespace Cirmox;

// -----------------------------------------------------------------------------
// Test Messages
// -----------------------------------------------------------------------------

struct FBusTestCommand
{ int Value = 0; };

struct FBusTestEvent
{ int Value = 0; };

struct FBusTestResponse
{ int Value = 0; };

struct FBusTestQuery
{ int Value = 0; };

CIRMOX_DECLARE_COMMAND(FBusTestCommand, 0x1001);

CIRMOX_DECLARE_EVENT(FBusTestEvent, 0x1002);

CIRMOX_DECLARE_RESPONSE(FBusTestResponse, 0x1003);

CIRMOX_DECLARE_QUERY(FBusTestQuery, 0x1004, FBusTestResponse);

// -----------------------------------------------------------------------------
// Test Endpoint
// -----------------------------------------------------------------------------

namespace
{
    class FTestMessageEndpoint final : public IMessageEndpoint
    {
    public:
        explicit FTestMessageEndpoint(MessageEndpointId Id) noexcept : IMessageEndpoint(Id) {}

        [[nodiscard]] bool Accepts(MessageTypeId TypeId) const noexcept override
        { return AcceptMessages && (AcceptedTypeId == MessageTypeIds::Invalid || AcceptedTypeId == TypeId); }

        [[nodiscard]] FResult Receive(const FMessageEnvelope& Envelope) override
        {
            ++ReceiveCalls;

            if (ReceiveError != EErrorCode::None) { return Err(ReceiveError); }

            LastEnvelope = Envelope;

            return Ok();
        }

        void Reset()
        {
            ReceiveCalls = 0;
            LastEnvelope.Reset();
        }

        bool AcceptMessages = true;

        MessageTypeId AcceptedTypeId = MessageTypeIds::Invalid;

        EErrorCode ReceiveError = EErrorCode::None;

        size_t ReceiveCalls = 0;

        FMessageEnvelope LastEnvelope;
    };

    // -------------------------------------------------------------------------
    // Fixture
    // -------------------------------------------------------------------------

    struct FMessageBusFixture
    {
        static constexpr size_t Capacity = 3;

        static constexpr MessageEndpointId EndpointIdA = 1;
        static constexpr MessageEndpointId EndpointIdB = 2;
        static constexpr MessageEndpointId EndpointIdC = 3;
        static constexpr MessageEndpointId EndpointIdD = 4;

        FHeapAllocator HeapAllocator;
        FFaultInjectionAllocator FaultAllocator{HeapAllocator};
        FTrackingAllocator Allocator{FaultAllocator};

        FMessageEnvelopeFactory Factory{Allocator};

        FTestMessageEndpoint EndpointA{EndpointIdA};
        FTestMessageEndpoint EndpointB{EndpointIdB};
        FTestMessageEndpoint EndpointC{EndpointIdC};

        TMessageBus<Capacity> Bus{Factory};

        void RegisterAll()
        {
            REQUIRE(Bus.Register(EndpointA));
            REQUIRE(Bus.Register(EndpointB));
            REQUIRE(Bus.Register(EndpointC));
        }

        void ResetEndpoints()
        {
            EndpointA.Reset();
            EndpointB.Reset();
            EndpointC.Reset();
        }

        void CheckNoLeaks()
        {
            ResetEndpoints();

            CHECK_FALSE(Allocator.HasActiveAllocations());
        }

        template <typename T>
        void CheckError(const TResult<T>& Result, EErrorCode Code)
        {
            REQUIRE(Result.IsError());
            CHECK(Result.GetError().Code == Code);
        }

        template <CValidMessage T>
        [[nodiscard]] TResult<FMessageEnvelope> CreateEnvelope(const T& Message, MessageEndpointId Destination = MessageEndpointIds::Invalid,
                                                               MessageEndpointId Source = EndpointIdA, MessageId Id = 1,
                                                               MessageId CorrelationId = MessageIds::Invalid)
        {
            const FMessageEnvelopeHeader Header{.Id = Id, .CorrelationId = CorrelationId, .Source = Source, .Destination = Destination};

            return Factory.Create(Header, Message);
        }
    };
} // namespace

// -----------------------------------------------------------------------------
// Endpoint Registry
// -----------------------------------------------------------------------------

TEST_CASE_METHOD(FMessageBusFixture, "MessageBus manages endpoint registration", "[Messaging][MessageBus]")
{
    SECTION("Given an empty bus")
    {
        CHECK(Bus.GetEndpointCount() == 0);
        CHECK(Bus.GetEndpointCapacity() == Capacity);

        CHECK_FALSE(Bus.HasEndpoint(EndpointIdA));
        CHECK(Bus.FindEndpoint(EndpointIdA) == nullptr);

        SECTION("When a valid endpoint is registered")
        {
            REQUIRE(Bus.Register(EndpointA));

            CHECK(Bus.GetEndpointCount() == 1);
            CHECK(Bus.HasEndpoint(EndpointIdA));
            CHECK(Bus.FindEndpoint(EndpointIdA) == &EndpointA);

            SECTION("When the same endpoint is registered again")
            {
                const auto Result = Bus.Register(EndpointA);

                REQUIRE_FALSE(Result);
                CHECK(Result.GetError().Code == EErrorCode::AlreadyExists);

                CHECK(Bus.GetEndpointCount() == 1);
                CHECK(Bus.FindEndpoint(EndpointIdA) == &EndpointA);
            }

            SECTION("When another endpoint with the same ID is registered")
            {
                FTestMessageEndpoint Duplicate(EndpointIdA);

                const auto Result = Bus.Register(Duplicate);

                REQUIRE_FALSE(Result);
                CHECK(Result.GetError().Code == EErrorCode::AlreadyExists);

                CHECK(Bus.GetEndpointCount() == 1);
                CHECK(Bus.FindEndpoint(EndpointIdA) == &EndpointA);
            }

            SECTION("When the endpoint is unregistered")
            {
                REQUIRE(Bus.Unregister(EndpointIdA));

                CHECK(Bus.GetEndpointCount() == 0);
                CHECK_FALSE(Bus.HasEndpoint(EndpointIdA));
                CHECK(Bus.FindEndpoint(EndpointIdA) == nullptr);

                SECTION("When the endpoint is registered again")
                {
                    REQUIRE(Bus.Register(EndpointA));

                    CHECK(Bus.GetEndpointCount() == 1);
                    CHECK(Bus.FindEndpoint(EndpointIdA) == &EndpointA);
                }

                SECTION("When the endpoint is unregistered again")
                {
                    const auto Result = Bus.Unregister(EndpointIdA);

                    REQUIRE_FALSE(Result);
                    CHECK(Result.GetError().Code == EErrorCode::NotFound);
                }
            }
        }

        SECTION("When an endpoint with an invalid ID is registered")
        {
            FTestMessageEndpoint Invalid(MessageEndpointIds::Invalid);

            const auto Result = Bus.Register(Invalid);

            CheckError(Result, EErrorCode::InvalidArgument);

            CHECK(Bus.GetEndpointCount() == 0);
        }

        SECTION("When an unknown endpoint is unregistered")
        {
            const auto Result = Bus.Unregister(EndpointIdA);

            CheckError(Result, EErrorCode::NotFound);
        }

        SECTION("When an invalid endpoint ID is unregistered")
        {
            const auto Result = Bus.Unregister(MessageEndpointIds::Invalid);

            REQUIRE_FALSE(Result);
            CHECK(Result.GetError().Code == EErrorCode::InvalidArgument);
        }
    }

    SECTION("Given a bus with multiple registered endpoints")
    {
        RegisterAll();

        CHECK(Bus.GetEndpointCount() == Capacity);

        CHECK(Bus.FindEndpoint(EndpointIdA) == &EndpointA);
        CHECK(Bus.FindEndpoint(EndpointIdB) == &EndpointB);
        CHECK(Bus.FindEndpoint(EndpointIdC) == &EndpointC);

        SECTION("When another endpoint is registered")
        {
            FTestMessageEndpoint EndpointD(EndpointIdD);

            const auto Result = Bus.Register(EndpointD);

            REQUIRE_FALSE(Result);
            CHECK(Result.GetError().Code == EErrorCode::CapacityExceeded);

            CHECK(Bus.GetEndpointCount() == Capacity);
            CHECK_FALSE(Bus.HasEndpoint(EndpointIdD));
        }

        SECTION("When an already registered endpoint is registered again")
        {
            const auto Result = Bus.Register(EndpointA);

            REQUIRE_FALSE(Result);
            CHECK(Result.GetError().Code == EErrorCode::AlreadyExists);
        }

        SECTION("When one endpoint is unregistered")
        {
            REQUIRE(Bus.Unregister(EndpointIdB));

            CHECK(Bus.GetEndpointCount() == Capacity - 1);

            CHECK(Bus.FindEndpoint(EndpointIdA) == &EndpointA);
            CHECK(Bus.FindEndpoint(EndpointIdB) == nullptr);
            CHECK(Bus.FindEndpoint(EndpointIdC) == &EndpointC);

            SECTION("When a new endpoint is registered")
            {
                FTestMessageEndpoint EndpointD(EndpointIdD);

                REQUIRE(Bus.Register(EndpointD));

                CHECK(Bus.GetEndpointCount() == Capacity);
                CHECK(Bus.FindEndpoint(EndpointIdD) == &EndpointD);

                REQUIRE(Bus.Unregister(EndpointIdD));
            }
        }
    }

    CheckNoLeaks();
}

// -----------------------------------------------------------------------------
// Direct Routing
// -----------------------------------------------------------------------------

TEST_CASE_METHOD(FMessageBusFixture, "MessageBus routes direct messages to their destination", "[Messaging][MessageBus]")
{
    SECTION("Given multiple registered endpoints")
    {
        RegisterAll();

        SECTION("When a command is sent")
        {
            REQUIRE(Bus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{42}));

            CHECK(EndpointA.ReceiveCalls == 0);
            CHECK(EndpointB.ReceiveCalls == 1);
            CHECK(EndpointC.ReceiveCalls == 0);

            REQUIRE(EndpointB.LastEnvelope.IsValid());

            const auto& Header = EndpointB.LastEnvelope.GetHeader();

            CHECK(Header.IsValid());
            CHECK(Header.Id != MessageIds::Invalid);
            CHECK(Header.CorrelationId == MessageIds::Invalid);
            CHECK(Header.Source == EndpointIdA);
            CHECK(Header.Destination == EndpointIdB);
            CHECK(Header.Kind == EMessageKind::Command);
            CHECK(Header.TypeId == MessageTypeIdOf<FBusTestCommand>);

            const auto* Payload = EndpointB.LastEnvelope.GetPayload<FBusTestCommand>();

            REQUIRE(Payload);
            CHECK(Payload->Value == 42);
        }

        SECTION("When an existing command envelope is sent")
        {
            auto Envelope = CreateEnvelope(FBusTestCommand{42}, EndpointIdB);

            REQUIRE(Envelope);
            REQUIRE(Bus.Send(Envelope.GetValue()));

            CHECK(EndpointA.ReceiveCalls == 0);
            CHECK(EndpointB.ReceiveCalls == 1);
            CHECK(EndpointC.ReceiveCalls == 0);

            CHECK(EndpointB.LastEnvelope.GetHeader().Id == Envelope.GetValue().GetHeader().Id);
            CHECK(EndpointB.LastEnvelope.GetPayload() == Envelope.GetValue().GetPayload());
        }

        SECTION("When an existing query envelope is sent")
        {
            auto Envelope = CreateEnvelope(FBusTestQuery{42}, EndpointIdB);

            REQUIRE(Envelope);
            REQUIRE(Bus.Send(Envelope.GetValue()));

            CHECK(EndpointA.ReceiveCalls == 0);
            CHECK(EndpointB.ReceiveCalls == 1);
            CHECK(EndpointC.ReceiveCalls == 0);

            CHECK(EndpointB.LastEnvelope.GetHeader().Kind == EMessageKind::Query);
            CHECK(EndpointB.LastEnvelope.GetHeader().TypeId == MessageTypeIdOf<FBusTestQuery>);
        }

        SECTION("When an existing response envelope is sent")
        {
            auto Envelope = CreateEnvelope(FBusTestResponse{42}, EndpointIdA, EndpointIdB, 2, 1);

            REQUIRE(Envelope);
            REQUIRE(Bus.Send(Envelope.GetValue()));

            CHECK(EndpointA.ReceiveCalls == 1);
            CHECK(EndpointB.ReceiveCalls == 0);
            CHECK(EndpointC.ReceiveCalls == 0);

            const auto& Header = EndpointA.LastEnvelope.GetHeader();

            CHECK(Header.Kind == EMessageKind::Response);
            CHECK(Header.CorrelationId == 1);
        }

        SECTION("When the destination does not accept events")
        {
            EndpointB.AcceptMessages = false;

            REQUIRE(Bus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{42}));

            CHECK(EndpointB.ReceiveCalls == 1);
        }

        SECTION("When the destination rejects a message")
        {
            EndpointB.ReceiveError = EErrorCode::CapacityExceeded;

            const auto Result = Bus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{42});

            REQUIRE_FALSE(Result);
            CHECK(Result.GetError().Code == EErrorCode::CapacityExceeded);

            CHECK(EndpointA.ReceiveCalls == 0);
            CHECK(EndpointB.ReceiveCalls == 1);
            CHECK(EndpointC.ReceiveCalls == 0);

            CHECK_FALSE(EndpointB.LastEnvelope.IsValid());
        }

        SECTION("When the destination is unregistered")
        {
            REQUIRE(Bus.Unregister(EndpointIdB));

            const auto Result = Bus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{42});

            REQUIRE_FALSE(Result);
            CHECK(Result.GetError().Code == EErrorCode::NotFound);

            CHECK(EndpointB.ReceiveCalls == 0);
        }

        SECTION("When a command is sent to its own source")
        {
            REQUIRE(Bus.Send(EndpointIdA, EndpointIdA, FBusTestCommand{42}));

            CHECK(EndpointA.ReceiveCalls == 1);
            CHECK(EndpointB.ReceiveCalls == 0);
            CHECK(EndpointC.ReceiveCalls == 0);
        }
    }

    SECTION("Given a bus without the destination endpoint")
    {
        REQUIRE(Bus.Register(EndpointA));

        const auto Result = Bus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{42});

        REQUIRE_FALSE(Result);
        CHECK(Result.GetError().Code == EErrorCode::NotFound);

        CHECK(EndpointA.ReceiveCalls == 0);
        CHECK(EndpointB.ReceiveCalls == 0);
    }

    SECTION("Given a bus without the source endpoint")
    {
        REQUIRE(Bus.Register(EndpointB));

        SECTION("When an existing envelope is routed")
        {
            auto Envelope = CreateEnvelope(FBusTestCommand{42}, EndpointIdB);

            REQUIRE(Envelope);
            REQUIRE(Bus.Send(Envelope.GetValue()));

            CHECK(EndpointB.ReceiveCalls == 1);
        }
    }

    CheckNoLeaks();
}

// -----------------------------------------------------------------------------
// Event Routing
// -----------------------------------------------------------------------------

TEST_CASE_METHOD(FMessageBusFixture, "MessageBus distributes events to interested endpoints", "[Messaging][MessageBus]")
{
    SECTION("Given a bus without registered endpoints")
    {
        SECTION("When an event is published")
        {
            REQUIRE(Bus.Send(EndpointIdA, FBusTestEvent{42}));

            CHECK(EndpointA.ReceiveCalls == 0);
            CHECK(EndpointB.ReceiveCalls == 0);
            CHECK(EndpointC.ReceiveCalls == 0);
        }
    }

    SECTION("Given multiple registered endpoints")
    {
        RegisterAll();

        SECTION("When all endpoints accept the event")
        {
            REQUIRE(Bus.Send(EndpointIdA, FBusTestEvent{42}));

            CHECK(EndpointA.ReceiveCalls == 1);
            CHECK(EndpointB.ReceiveCalls == 1);
            CHECK(EndpointC.ReceiveCalls == 1);

            REQUIRE(EndpointA.LastEnvelope.IsValid());

            const auto& Header = EndpointA.LastEnvelope.GetHeader();

            CHECK(Header.IsValid());
            CHECK(Header.Kind == EMessageKind::Event);
            CHECK(Header.TypeId == MessageTypeIdOf<FBusTestEvent>);
            CHECK(Header.Source == EndpointIdA);
            CHECK(Header.Destination == MessageEndpointIds::Invalid);
            CHECK(Header.CorrelationId == MessageIds::Invalid);
        }

        SECTION("When one endpoint is not interested")
        {
            EndpointB.AcceptMessages = false;

            REQUIRE(Bus.Send(EndpointIdA, FBusTestEvent{42}));

            CHECK(EndpointA.ReceiveCalls == 1);
            CHECK(EndpointB.ReceiveCalls == 0);
            CHECK(EndpointC.ReceiveCalls == 1);
        }

        SECTION("When endpoints filter events by message type")
        {
            EndpointA.AcceptedTypeId = MessageTypeIdOf<FBusTestEvent>;
            EndpointB.AcceptedTypeId = MessageTypeIdOf<FBusTestCommand>;
            EndpointC.AcceptedTypeId = MessageTypeIdOf<FBusTestEvent>;

            REQUIRE(Bus.Send(EndpointIdA, FBusTestEvent{42}));

            CHECK(EndpointA.ReceiveCalls == 1);
            CHECK(EndpointB.ReceiveCalls == 0);
            CHECK(EndpointC.ReceiveCalls == 1);
        }

        SECTION("When no endpoints are interested")
        {
            EndpointA.AcceptMessages = false;
            EndpointB.AcceptMessages = false;
            EndpointC.AcceptMessages = false;

            REQUIRE(Bus.Send(EndpointIdA, FBusTestEvent{42}));

            CHECK(EndpointA.ReceiveCalls == 0);
            CHECK(EndpointB.ReceiveCalls == 0);
            CHECK(EndpointC.ReceiveCalls == 0);
        }

        SECTION("When an endpoint rejects the event")
        {
            EndpointB.ReceiveError = EErrorCode::CapacityExceeded;

            const auto Result = Bus.Send(EndpointIdA, FBusTestEvent{42});

            REQUIRE_FALSE(Result);
            CHECK(Result.GetError().Code == EErrorCode::CapacityExceeded);

            CHECK(EndpointA.ReceiveCalls == 1);
            CHECK(EndpointB.ReceiveCalls == 1);
            CHECK(EndpointC.ReceiveCalls == 1);

            CHECK(EndpointA.LastEnvelope.IsValid());
            CHECK_FALSE(EndpointB.LastEnvelope.IsValid());
            CHECK(EndpointC.LastEnvelope.IsValid());
        }

        SECTION("When multiple endpoints reject the event")
        {
            EndpointA.ReceiveError = EErrorCode::CapacityExceeded;
            EndpointB.ReceiveError = EErrorCode::InvalidState;

            const auto Result = Bus.Send(EndpointIdA, FBusTestEvent{42});

            REQUIRE_FALSE(Result);
            CHECK(Result.GetError().Code == EErrorCode::CapacityExceeded);

            CHECK(EndpointA.ReceiveCalls == 1);
            CHECK(EndpointB.ReceiveCalls == 1);
            CHECK(EndpointC.ReceiveCalls == 1);

            CHECK(EndpointC.LastEnvelope.IsValid());
        }

        SECTION("When all endpoints reject the event")
        {
            EndpointA.ReceiveError = EErrorCode::InvalidState;
            EndpointB.ReceiveError = EErrorCode::InvalidState;
            EndpointC.ReceiveError = EErrorCode::InvalidState;

            const auto Result = Bus.Send(EndpointIdA, FBusTestEvent{42});

            REQUIRE_FALSE(Result);
            CHECK(Result.GetError().Code == EErrorCode::InvalidState);

            CHECK(EndpointA.ReceiveCalls == 1);
            CHECK(EndpointB.ReceiveCalls == 1);
            CHECK(EndpointC.ReceiveCalls == 1);

            CHECK_FALSE(EndpointA.LastEnvelope.IsValid());
            CHECK_FALSE(EndpointB.LastEnvelope.IsValid());
            CHECK_FALSE(EndpointC.LastEnvelope.IsValid());
        }
    }

    CheckNoLeaks();
}

TEST_CASE_METHOD(FMessageBusFixture, "MessageBus rejects invalid envelopes", "[Messaging][MessageBus]")
{
    RegisterAll();

    SECTION("When an empty envelope is sent")
    {
        const auto Result = Bus.Send(FMessageEnvelope{});

        REQUIRE_FALSE(Result);
        CHECK(Result.GetError().Code == EErrorCode::InvalidArgument);
    }

    SECTION("When an envelope has an invalid header")
    {
        auto Envelope = CreateEnvelope(FBusTestCommand{}, MessageEndpointIds::Invalid);

        REQUIRE(Envelope);
        REQUIRE_FALSE(Envelope.GetValue().GetHeader().IsValid());

        const auto Result = Bus.Send(Envelope.GetValue());

        REQUIRE_FALSE(Result);
        CHECK(Result.GetError().Code == EErrorCode::InvalidArgument);
    }

    CHECK(EndpointA.ReceiveCalls == 0);
    CHECK(EndpointB.ReceiveCalls == 0);
    CHECK(EndpointC.ReceiveCalls == 0);

    CheckNoLeaks();
}

// -----------------------------------------------------------------------------
// Message IDs
// -----------------------------------------------------------------------------

TEST_CASE_METHOD(FMessageBusFixture, "MessageBus generates valid message identifiers", "[Messaging][MessageBus]")
{
    REQUIRE(Bus.Register(EndpointB));

    SECTION("When multiple commands are sent")
    {
        MessageId PreviousId = MessageIds::Invalid;

        for (size_t Index = 0; Index < 128; ++Index)
        {
            REQUIRE(Bus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{}));

            const auto Id = EndpointB.LastEnvelope.GetHeader().Id;

            CHECK(Id != MessageIds::Invalid);

            if (PreviousId != MessageIds::Invalid) { CHECK(Id == PreviousId + 1); }

            PreviousId = Id;
        }
    }

    SECTION("When the bus starts with a custom message ID")
    {
        constexpr MessageId InitialId = 1000;

        TMessageBus<Capacity> CustomBus(Factory, InitialId);

        REQUIRE(CustomBus.Register(EndpointB));

        REQUIRE(CustomBus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{}));

        CHECK(EndpointB.LastEnvelope.GetHeader().Id == InitialId);

        REQUIRE(CustomBus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{}));

        CHECK(EndpointB.LastEnvelope.GetHeader().Id == InitialId + 1);
    }

    SECTION("When the initial message ID is invalid")
    {
        TMessageBus<Capacity> CustomBus(Factory, MessageIds::Invalid);

        REQUIRE(CustomBus.Register(EndpointB));
        REQUIRE(CustomBus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{}));

        CHECK(EndpointB.LastEnvelope.GetHeader().Id == 1);
    }

    SECTION("When the message ID overflows")
    {
        constexpr auto MaxId = std::numeric_limits<MessageId>::max();

        TMessageBus<Capacity> CustomBus(Factory, MaxId);

        REQUIRE(CustomBus.Register(EndpointB));

        REQUIRE(CustomBus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{}));

        CHECK(EndpointB.LastEnvelope.GetHeader().Id == MaxId);

        REQUIRE(CustomBus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{}));

        CHECK(EndpointB.LastEnvelope.GetHeader().Id == 1);

        REQUIRE(CustomBus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{}));

        CHECK(EndpointB.LastEnvelope.GetHeader().Id == 2);
    }

    CheckNoLeaks();
}

// -----------------------------------------------------------------------------
// Reply
// -----------------------------------------------------------------------------

TEST_CASE_METHOD(FMessageBusFixture, "MessageBus creates correlated responses", "[Messaging][MessageBus]")
{
    RegisterAll();

    SECTION("Given a valid query header")
    {
        const FMessageEnvelopeHeader Request{
            .Id = 42, .TypeId = MessageTypeIdOf<FBusTestQuery>, .Source = EndpointIdA, .Destination = EndpointIdB, .Kind = EMessageKind::Query};

        REQUIRE(Request.IsValid());

        SECTION("When a response is sent")
        {
            REQUIRE(Bus.Reply(Request, FBusTestResponse{123}));

            CHECK(EndpointA.ReceiveCalls == 1);
            CHECK(EndpointB.ReceiveCalls == 0);
            CHECK(EndpointC.ReceiveCalls == 0);

            REQUIRE(EndpointA.LastEnvelope.IsValid());

            const auto& Header = EndpointA.LastEnvelope.GetHeader();

            CHECK(Header.IsValid());
            CHECK(Header.Id != MessageIds::Invalid);
            CHECK(Header.CorrelationId == Request.Id);
            CHECK(Header.Source == Request.Destination);
            CHECK(Header.Destination == Request.Source);
            CHECK(Header.Kind == EMessageKind::Response);
            CHECK(Header.TypeId == MessageTypeIdOf<FBusTestResponse>);

            const auto* Payload = EndpointA.LastEnvelope.GetPayload<FBusTestResponse>();

            REQUIRE(Payload);
            CHECK(Payload->Value == 123);
        }

        SECTION("When the original source no longer exists")
        {
            REQUIRE(Bus.Unregister(EndpointIdA));

            const auto Result = Bus.Reply(Request, FBusTestResponse{});

            REQUIRE_FALSE(Result);
            CHECK(Result.GetError().Code == EErrorCode::NotFound);
        }

        SECTION("When the original source rejects the response")
        {
            EndpointA.ReceiveError = EErrorCode::CapacityExceeded;

            const auto Result = Bus.Reply(Request, FBusTestResponse{});

            REQUIRE_FALSE(Result);
            CHECK(Result.GetError().Code == EErrorCode::CapacityExceeded);

            CHECK(EndpointA.ReceiveCalls == 1);
        }
    }

    SECTION("Given an invalid request header")
    {
        const FMessageEnvelopeHeader Request{};

        const auto Result = Bus.Reply(Request, FBusTestResponse{});

        REQUIRE_FALSE(Result);
        CHECK(Result.GetError().Code == EErrorCode::InvalidArgument);
    }

    SECTION("Given a valid event header")
    {
        const FMessageEnvelopeHeader Request{.Id = 42, .TypeId = MessageTypeIdOf<FBusTestEvent>, .Source = EndpointIdA, .Kind = EMessageKind::Event};

        REQUIRE(Request.IsValid());

        const auto Result = Bus.Reply(Request, FBusTestResponse{});

        REQUIRE_FALSE(Result);
        CHECK(Result.GetError().Code == EErrorCode::InvalidArgument);
    }

    SECTION("Given a valid response header")
    {
        const FMessageEnvelopeHeader Request{.Id = 42,
                                             .CorrelationId = 41,
                                             .TypeId = MessageTypeIdOf<FBusTestResponse>,
                                             .Source = EndpointIdA,
                                             .Destination = EndpointIdB,
                                             .Kind = EMessageKind::Response};

        REQUIRE(Request.IsValid());

        const auto Result = Bus.Reply(Request, FBusTestResponse{});

        REQUIRE_FALSE(Result);
        CHECK(Result.GetError().Code == EErrorCode::InvalidArgument);
    }

    CheckNoLeaks();
}

// -----------------------------------------------------------------------------
// Request Validation
// -----------------------------------------------------------------------------

TEST_CASE_METHOD(FMessageBusFixture, "MessageBus validates request sources and response bindings", "[Messaging][MessageBus]")
{
    const TResponseBinding<FBusTestResponse> Binding{.EndpointId = EndpointIdA, .Id = 1};

    REQUIRE(Bus.Register(EndpointB));

    SECTION("When the response binding is invalid")
    {
        const TResponseBinding<FBusTestResponse> InvalidBinding{};

        const auto Result = Bus.Send(EndpointIdA, EndpointIdB, FBusTestQuery{}, InvalidBinding);

        REQUIRE_FALSE(Result);
        CHECK(Result.GetError().Code == EErrorCode::InvalidArgument);

        CHECK(EndpointB.ReceiveCalls == 0);
    }

    SECTION("When the response binding belongs to another endpoint")
    {
        const auto Result = Bus.Send(EndpointIdC, EndpointIdB, FBusTestQuery{}, Binding);

        REQUIRE_FALSE(Result);
        CHECK(Result.GetError().Code == EErrorCode::InvalidArgument);

        CHECK(EndpointB.ReceiveCalls == 0);
    }

    SECTION("When the source endpoint is not registered")
    {
        const auto Result = Bus.Send(EndpointIdA, EndpointIdB, FBusTestQuery{}, Binding);

        REQUIRE_FALSE(Result);
        CHECK(Result.GetError().Code == EErrorCode::NotFound);

        CHECK(EndpointB.ReceiveCalls == 0);
    }

    SECTION("Given a registered non-local source endpoint")
    {
        REQUIRE(Bus.Register(EndpointA));

        SECTION("When a request is sent")
        {
            const auto Result = Bus.Send(EndpointIdA, EndpointIdB, FBusTestQuery{}, Binding);

            REQUIRE_FALSE(Result);
            CHECK(Result.GetError().Code == EErrorCode::NotSupported);

            CHECK(EndpointA.ReceiveCalls == 0);
            CHECK(EndpointB.ReceiveCalls == 0);
        }
    }

    CheckNoLeaks();
}

// -----------------------------------------------------------------------------
// Memory Management
// -----------------------------------------------------------------------------

TEST_CASE_METHOD(FMessageBusFixture, "MessageBus shares envelope storage without additional allocations", "[Messaging][MessageBus][Memory]")
{
    RegisterAll();

    SECTION("Given an existing command envelope")
    {
        auto Envelope = CreateEnvelope(FBusTestCommand{42}, EndpointIdB);

        REQUIRE(Envelope);

        SECTION("When the envelope is routed")
        {
            REQUIRE(Bus.Send(Envelope.GetValue()));

            CHECK(EndpointB.LastEnvelope.GetPayload() == Envelope.GetValue().GetPayload());
            CHECK(Envelope.GetValue().GetReferenceCount() == 2);
        }

        SECTION("When further allocations are disabled")
        {
            const auto Before = Allocator.GetStats()->TotalAllocations;

            FaultAllocator.SetFailAllocations(true);

            REQUIRE(Bus.Send(Envelope.GetValue()));

            CHECK(Allocator.GetStats()->TotalAllocations == Before);
            CHECK(EndpointB.ReceiveCalls == 1);

            FaultAllocator.SetFailAllocations(false);
        }
    }

    SECTION("Given an existing event envelope")
    {
        auto Envelope = CreateEnvelope(FBusTestEvent{42});

        REQUIRE(Envelope);

        SECTION("When the event is distributed")
        {
            REQUIRE(Bus.Send(Envelope.GetValue()));

            const auto* Payload = Envelope.GetValue().GetPayload();

            CHECK(EndpointA.LastEnvelope.GetPayload() == Payload);
            CHECK(EndpointB.LastEnvelope.GetPayload() == Payload);
            CHECK(EndpointC.LastEnvelope.GetPayload() == Payload);

            CHECK(Envelope.GetValue().GetReferenceCount() == 4);
        }

        SECTION("When further allocations are disabled")
        {
            const auto Before = Allocator.GetStats()->TotalAllocations;

            FaultAllocator.SetFailAllocations(true);

            REQUIRE(Bus.Send(Envelope.GetValue()));

            CHECK(Allocator.GetStats()->TotalAllocations == Before);

            CHECK(EndpointA.ReceiveCalls == 1);
            CHECK(EndpointB.ReceiveCalls == 1);
            CHECK(EndpointC.ReceiveCalls == 1);

            FaultAllocator.SetFailAllocations(false);
        }
    }

    SECTION("When the sender releases its envelope")
    {
        {
            auto Envelope = CreateEnvelope(FBusTestCommand{42}, EndpointIdB);

            REQUIRE(Envelope);
            REQUIRE(Bus.Send(Envelope.GetValue()));

            CHECK(Envelope.GetValue().GetReferenceCount() == 2);
        }

        REQUIRE(EndpointB.LastEnvelope.IsValid());

        CHECK(EndpointB.LastEnvelope.GetReferenceCount() == 1);
        CHECK(Allocator.HasActiveAllocations());

        const auto* Payload = EndpointB.LastEnvelope.GetPayload<FBusTestCommand>();

        REQUIRE(Payload);
        CHECK(Payload->Value == 42);

        EndpointB.LastEnvelope.Reset();

        CHECK_FALSE(Allocator.HasActiveAllocations());
    }

    CheckNoLeaks();
}

// -----------------------------------------------------------------------------
// Allocation Failures
// -----------------------------------------------------------------------------

TEST_CASE_METHOD(FMessageBusFixture, "MessageBus propagates envelope allocation failures", "[Messaging][MessageBus][Memory]")
{
    RegisterAll();

    FaultAllocator.SetFailAllocations(true);

    SECTION("When a command is sent")
    {
        const auto Result = Bus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{});

        REQUIRE_FALSE(Result);
        CHECK(Result.GetError().Code == EErrorCode::OutOfMemory);
    }

    SECTION("When an event is published")
    {
        const auto Result = Bus.Send(EndpointIdA, FBusTestEvent{});

        REQUIRE_FALSE(Result);
        CHECK(Result.GetError().Code == EErrorCode::OutOfMemory);
    }

    SECTION("When a request is sent")
    {
        const TResponseBinding<FBusTestResponse> Binding{.EndpointId = EndpointIdA, .Id = 1};

        const auto Result = Bus.Send(EndpointIdA, EndpointIdB, FBusTestQuery{}, Binding);

        REQUIRE_FALSE(Result);
        CHECK(Result.GetError().Code == EErrorCode::OutOfMemory);
    }

    SECTION("When a response is sent")
    {
        const FMessageEnvelopeHeader Request{
            .Id = 42, .TypeId = MessageTypeIdOf<FBusTestQuery>, .Source = EndpointIdA, .Destination = EndpointIdB, .Kind = EMessageKind::Query};

        const auto Result = Bus.Reply(Request, FBusTestResponse{});

        REQUIRE_FALSE(Result);
        CHECK(Result.GetError().Code == EErrorCode::OutOfMemory);
    }

    FaultAllocator.SetFailAllocations(false);

    CHECK(EndpointA.ReceiveCalls == 0);
    CHECK(EndpointB.ReceiveCalls == 0);
    CHECK(EndpointC.ReceiveCalls == 0);

    CheckNoLeaks();
}

// -----------------------------------------------------------------------------
// Bus Isolation
// -----------------------------------------------------------------------------

TEST_CASE_METHOD(FMessageBusFixture, "MessageBus instances operate independently", "[Messaging][MessageBus]")
{
    FTestMessageEndpoint OtherEndpoint(EndpointIdB);

    TMessageBus<Capacity> OtherBus(Factory);

    REQUIRE(Bus.Register(EndpointB));
    REQUIRE(OtherBus.Register(OtherEndpoint));

    SECTION("When a message is sent through the first bus")
    {
        REQUIRE(Bus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{42}));

        CHECK(EndpointB.ReceiveCalls == 1);
        CHECK(OtherEndpoint.ReceiveCalls == 0);
    }

    SECTION("When a message is sent through the second bus")
    {
        REQUIRE(OtherBus.Send(EndpointIdA, EndpointIdB, FBusTestCommand{42}));

        CHECK(EndpointB.ReceiveCalls == 0);
        CHECK(OtherEndpoint.ReceiveCalls == 1);
    }

    SECTION("When an endpoint is unregistered from the first bus")
    {
        REQUIRE(Bus.Unregister(EndpointIdB));

        CHECK_FALSE(Bus.HasEndpoint(EndpointIdB));

        CHECK(OtherBus.HasEndpoint(EndpointIdB));
        CHECK(OtherBus.FindEndpoint(EndpointIdB) == &OtherEndpoint);
    }

    OtherEndpoint.Reset();

    CheckNoLeaks();
}
