// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#include <catch2/catch_test_macros.hpp>

#include <array>

#include <Cirmox/Concurrency/Executors.h>
#include <Cirmox/Memory/FaultInjectionAllocator.h>
#include <Cirmox/Memory/HeapAllocator.h>
#include <Cirmox/Memory/TrackingAllocator.h>
#include <Cirmox/Messaging/LocalMessageEndpoint.h>
#include <Cirmox/Messaging/MessageBus.h>

using namespace Cirmox;

namespace
{
    struct FTestCommand
    { int Value = 0; };

    struct FTestQuery
    { int Value = 0; };

    struct FTestResponse
    { int Value = 0; };

    struct FTestEvent
    { int Value = 0; };
} // namespace

CIRMOX_DECLARE_COMMAND(FTestCommand, 10002);

CIRMOX_DECLARE_RESPONSE(FTestResponse, 10003);

CIRMOX_DECLARE_QUERY(FTestQuery, 10004, FTestResponse);

CIRMOX_DECLARE_EVENT(FTestEvent, 10005);

namespace
{
    struct FTestHandler
    {
        size_t Calls = 0;
        int Value = 0;
        FMessageEnvelopeHeader Header{};

        template <CValidMessage T>
        void operator()(const T& Message, const FMessageEnvelopeHeader& InHeader)
        {
            ++Calls;
            Value = Message.Value;
            Header = InHeader;
        }

        void OnCommand(const FTestCommand& Message, const FMessageEnvelopeHeader& InHeader) { (*this)(Message, InHeader); }
    };

    struct FEndpointFixture
    {
        static constexpr size_t MaxBindings = 4;
        static constexpr size_t MaxPendingRequests = 2;

        static constexpr MessageEndpointId EndpointId = 100;
        static constexpr MessageEndpointId SourceId = 200;

        FHeapAllocator HeapAllocator;
        FFaultInjectionAllocator FaultAllocator{HeapAllocator};
        FTrackingAllocator Allocator{FaultAllocator};
        FMessageEnvelopeFactory Factory{Allocator};

        FInlineExecutor Executor;

        FTestHandler HandlerA;
        FTestHandler HandlerB;
        FTestHandler HandlerC;

        TLocalMessageEndpoint<MaxBindings, MaxPendingRequests> Endpoint{EndpointId, Executor};

        template <CValidMessage T>
        [[nodiscard]] FMessageEnvelope CreateEnvelope(const T& Message, MessageEndpointId Destination = CEvent<T> ? MessageEndpointIds::Invalid : EndpointId,
                                                      MessageId CorrelationId = MessageIds::Invalid)
        {
            auto Result =
                Factory.Create(FMessageEnvelopeHeader{.Id = 123, .CorrelationId = CorrelationId, .Source = SourceId, .Destination = Destination}, Message);

            REQUIRE(Result);

            return std::move(Result.GetValue());
        }

        template <CValidMessage T>
        [[nodiscard]] FResult Receive(const T& Message, MessageEndpointId Destination = CEvent<T> ? MessageEndpointIds::Invalid : EndpointId)
        { return Endpoint.Receive(CreateEnvelope(Message, Destination)); }

        template <typename TResultType>
        static void CheckError(const TResultType& Result, EErrorCode Error)
        { CHECK((!Result && Result.GetError().Code == Error)); }
    };
} // namespace

TEST_CASE_METHOD(FEndpointFixture, "LocalMessageEndpoint manages message bindings", "[Messaging][MessageEndpoint]")
{
    SECTION("Given an empty endpoint")
    {
        CHECK(Endpoint.GetId() == EndpointId);
        CHECK(Endpoint.GetBindingCount() == 0);
        CHECK(Endpoint.GetPendingRequestCount() == 0);
        CHECK(Endpoint.GetPendingRequestCapacity() == MaxPendingRequests);
        CHECK_FALSE(Endpoint.HasBinding<FTestCommand>());

        SECTION("When an unknown handler is removed")
        {
            CheckError(Endpoint.Unbind<FTestCommand>(HandlerA), EErrorCode::NotFound);
            CHECK(Endpoint.UnbindAll<FTestCommand>() == 0);
        }
    }

    SECTION("Given a command binding")
    {
        REQUIRE(Endpoint.Bind<FTestCommand>(HandlerA));
        CHECK(Endpoint.HasBinding<FTestCommand>());
        CHECK(Endpoint.GetBindingCount(MessageTypeIdOf<FTestCommand>) == 1);

        SECTION("When duplicate handlers are registered")
        {
            CheckError(Endpoint.Bind<FTestCommand>(HandlerA), EErrorCode::AlreadyExists);
            CheckError(Endpoint.Bind<FTestCommand>(HandlerB), EErrorCode::AlreadyExists);
            CHECK(Endpoint.GetBindingCount() == 1);
        }

        SECTION("When the handler is removed and registered again")
        {
            REQUIRE(Endpoint.Unbind<FTestCommand>(HandlerA));
            CHECK_FALSE(Endpoint.HasBinding<FTestCommand>());
            REQUIRE(Endpoint.Bind<FTestCommand>(HandlerA));
            CHECK(Endpoint.GetBindingCount() == 1);
        }
    }

    SECTION("Given a query binding")
    {
        REQUIRE(Endpoint.Bind<FTestQuery>(HandlerA));

        SECTION("When another query handler is registered")
        {
            CheckError(Endpoint.Bind<FTestQuery>(HandlerB), EErrorCode::AlreadyExists);
            CHECK(Endpoint.GetBindingCount() == 1);
        }
    }

    SECTION("Given multiple event bindings")
    {
        REQUIRE(Endpoint.Bind<FTestEvent>(HandlerA));
        REQUIRE(Endpoint.Bind<FTestEvent>(HandlerB));
        CHECK(Endpoint.GetBindingCount(MessageTypeIdOf<FTestEvent>) == 2);

        SECTION("When the same handler is registered again")
        { CheckError(Endpoint.Bind<FTestEvent>(HandlerA), EErrorCode::AlreadyExists); }

        SECTION("When a specific handler is removed")
        {
            REQUIRE(Endpoint.Unbind<FTestEvent>(HandlerA));
            CHECK(Endpoint.GetBindingCount() == 1);
            REQUIRE(Receive(FTestEvent{42}));
            CHECK(HandlerA.Calls == 0);
            CHECK(HandlerB.Calls == 1);
        }

        SECTION("When all event handlers are removed")
        {
            REQUIRE(Endpoint.Bind<FTestCommand>(HandlerA));
            REQUIRE(Endpoint.Bind<FTestQuery>(HandlerA));

            CHECK(Endpoint.UnbindAll<FTestEvent>() == 2);
            CHECK(Endpoint.GetBindingCount() == 2);
            CHECK_FALSE(Endpoint.HasBinding<FTestEvent>());
            CHECK(Endpoint.HasBinding<FTestCommand>());
            CHECK(Endpoint.HasBinding<FTestQuery>());
        }

        SECTION("When all bindings are cleared")
        {
            Endpoint.ClearBindings();
            CHECK(Endpoint.GetBindingCount() == 0);
            CHECK_FALSE(Endpoint.HasBinding<FTestEvent>());
        }
    }

    SECTION("Given a full binding registry")
    {
        std::array<FTestHandler, MaxBindings + 1> Handlers{};

        for (size_t Index = 0; Index < MaxBindings; ++Index)
        {
            REQUIRE(Endpoint.Bind<FTestEvent>(Handlers[Index]));
        }

        CheckError(Endpoint.Bind<FTestEvent>(Handlers.back()), EErrorCode::CapacityExceeded);
        CHECK(Endpoint.GetBindingCount() == MaxBindings);

        SECTION("When a binding slot is released")
        {
            REQUIRE(Endpoint.Unbind<FTestEvent>(Handlers.front()));
            REQUIRE(Endpoint.Bind<FTestEvent>(Handlers.back()));
            CHECK(Endpoint.GetBindingCount() == MaxBindings);
        }

        Endpoint.ClearBindings();
    }

    CHECK_FALSE(Allocator.HasActiveAllocations());
}

TEST_CASE_METHOD(FEndpointFixture, "LocalMessageEndpoint dispatches accepted messages", "[Messaging][MessageEndpoint]")
{
    SECTION("Given command, query and event bindings")
    {
        REQUIRE(Endpoint.Bind<FTestCommand>(HandlerA));
        REQUIRE(Endpoint.Bind<FTestQuery>(HandlerB));
        REQUIRE(Endpoint.Bind<FTestEvent>(HandlerC));

        SECTION("When a command is received")
        {
            REQUIRE(Receive(FTestCommand{42}));
            CHECK(HandlerA.Calls == 1);
            CHECK(HandlerA.Value == 42);
            CHECK(HandlerB.Calls == 0);
            CHECK(HandlerC.Calls == 0);
        }

        SECTION("When a query is received")
        {
            REQUIRE(Receive(FTestQuery{42}));
            CHECK(HandlerA.Calls == 0);
            CHECK(HandlerB.Calls == 1);
            CHECK(HandlerB.Value == 42);
            CHECK(HandlerC.Calls == 0);

            const auto& Header = HandlerB.Header;

            CHECK(Header.Id == 123);
            CHECK(Header.CorrelationId == MessageIds::Invalid);
            CHECK(Header.TypeId == MessageTypeIdOf<FTestQuery>);
            CHECK(Header.Kind == EMessageKind::Query);
            CHECK(Header.Source == SourceId);
            CHECK(Header.Destination == EndpointId);
        }

        SECTION("When an event is received")
        {
            REQUIRE(Receive(FTestEvent{42}));
            CHECK(HandlerA.Calls == 0);
            CHECK(HandlerB.Calls == 0);
            CHECK(HandlerC.Calls == 1);
            CHECK(HandlerC.Value == 42);
        }
    }

    SECTION("Given a member function binding")
    {
        REQUIRE((Endpoint.Bind<FTestCommand, &FTestHandler::OnCommand>(HandlerA)));

        REQUIRE(Receive(FTestCommand{42}));
        CHECK(HandlerA.Calls == 1);
        CHECK(HandlerA.Value == 42);

        REQUIRE((Endpoint.Unbind<FTestCommand, &FTestHandler::OnCommand>(HandlerA)));
        CHECK_FALSE(Endpoint.HasBinding<FTestCommand>());
    }

    SECTION("Given multiple event handlers")
    {
        std::array<int, 3> Order{};
        size_t Index = 0;

        auto A = [&](const FTestEvent&, const FMessageEnvelopeHeader&) { Order.at(Index++) = 1; };
        auto B = [&](const FTestEvent&, const FMessageEnvelopeHeader&) { Order.at(Index++) = 2; };
        auto C = [&](const FTestEvent&, const FMessageEnvelopeHeader&) { Order.at(Index++) = 3; };

        REQUIRE(Endpoint.Bind<FTestEvent>(A));
        REQUIRE(Endpoint.Bind<FTestEvent>(B));
        REQUIRE(Endpoint.Bind<FTestEvent>(C));

        SECTION("When an event is received")
        {
            REQUIRE(Receive(FTestEvent{}));
            CHECK(Index == 3);
            CHECK((Order == std::array{1, 2, 3}));
        }

        SECTION("When the middle handler is removed")
        {
            REQUIRE(Endpoint.Unbind<FTestEvent>(B));
            REQUIRE(Receive(FTestEvent{}));
            CHECK(Index == 2);
            CHECK((Order == std::array{1, 3, 0}));
        }

        Endpoint.ClearBindings();
    }

    CHECK_FALSE(Allocator.HasActiveAllocations());
}

TEST_CASE_METHOD(FEndpointFixture, "LocalMessageEndpoint validates incoming messages", "[Messaging][MessageEndpoint]")
{
    SECTION("Given an endpoint without bindings")
    {
        CHECK_FALSE(Endpoint.Accepts(MessageTypeIdOf<FTestEvent>));
        CHECK_FALSE(Receive(FTestCommand{}));
        CHECK_FALSE(Receive(FTestQuery{}));
        CHECK_FALSE(Receive(FTestEvent{}));
    }

    SECTION("Given command and event bindings")
    {
        REQUIRE(Endpoint.Bind<FTestEvent>(HandlerB));

        SECTION("When event subscriptions are checked")
        {
            CHECK(Endpoint.Accepts(MessageTypeIdOf<FTestEvent>));
            CHECK_FALSE(Endpoint.Accepts(MessageTypeIdOf<FTestCommand>));
            CHECK_FALSE(Endpoint.Accepts(MessageTypeIdOf<FTestQuery>));
            CHECK_FALSE(Endpoint.Accepts(MessageTypeIds::Invalid));
        }

        SECTION("When an invalid envelope is received")
        { CheckError(Endpoint.Receive(FMessageEnvelope{}), EErrorCode::InvalidArgument); }

        SECTION("When a command targets another endpoint")
        { CHECK_FALSE(Receive(FTestCommand{}, SourceId)); }

        SECTION("When a command has no destination")
        { CHECK_FALSE(Receive(FTestCommand{}, MessageEndpointIds::Invalid)); }

        SECTION("When an event has a destination")
        { CHECK_FALSE(Receive(FTestEvent{}, EndpointId)); }

        SECTION("When a message has no matching handler")
        { CHECK_FALSE(Receive(FTestQuery{})); }

        CHECK(HandlerA.Calls == 0);
        CHECK(HandlerB.Calls == 0);
    }

    CHECK_FALSE(Allocator.HasActiveAllocations());
}

TEST_CASE_METHOD(FEndpointFixture, "LocalMessageEndpoint manages response bindings", "[Messaging][MessageEndpoint]")
{
    auto Result = Endpoint.BindResponse<FTestResponse>(HandlerA);
    REQUIRE(Result);

    const auto Binding = Result.GetValue();

    CHECK(Binding.IsValid());
    CHECK(Binding.EndpointId == EndpointId);
    CHECK(Endpoint.HasBinding<FTestResponse>());
    CHECK(Endpoint.GetPendingRequestCount() == 0);
    CHECK(Endpoint.Accepts(MessageTypeIdOf<FTestResponse>));

    SECTION("When the same response handler is registered again")
    { CheckError(Endpoint.BindResponse<FTestResponse>(HandlerA), EErrorCode::AlreadyExists); }

    SECTION("When another response handler is registered")
    {
        auto Other = Endpoint.BindResponse<FTestResponse>(HandlerB);
        REQUIRE(Other);
        CHECK(Other.GetValue().Id != Binding.Id);
        CHECK(Endpoint.GetBindingCount() == 2);
    }

    SECTION("When a response binding is removed")
    {
        REQUIRE(Endpoint.UnbindResponse(Binding));
        CHECK_FALSE(Endpoint.HasBinding<FTestResponse>());
        CheckError(Endpoint.UnbindResponse(Binding), EErrorCode::NotFound);

        auto Rebound = Endpoint.BindResponse<FTestResponse>(HandlerA);
        REQUIRE(Rebound);
        CHECK(Rebound.GetValue().Id != Binding.Id);
    }

    SECTION("When an invalid response binding is removed")
    { CheckError(Endpoint.UnbindResponse(TResponseBinding<FTestResponse>{}), EErrorCode::InvalidArgument); }

    SECTION("When a response binding belongs to another endpoint")
    {
        auto Foreign = Binding;
        Foreign.EndpointId = SourceId;

        CheckError(Endpoint.UnbindResponse(Foreign), EErrorCode::InvalidArgument);
        CHECK(Endpoint.GetBindingCount() == 1);
    }

    SECTION("When an unsolicited response is received")
    {
        REQUIRE(Endpoint.Receive(CreateEnvelope(FTestResponse{42}, EndpointId, 456)));
        CHECK(HandlerA.Calls == 0);
        CHECK(Endpoint.GetPendingRequestCount() == 0);
    }

    SECTION("When an unknown request is cancelled")
    {
        CheckError(Endpoint.CancelRequest(123), EErrorCode::NotFound);
        CheckError(Endpoint.CancelRequest(MessageIds::Invalid), EErrorCode::InvalidArgument);
    }

    SECTION("When all response bindings are removed")
    {
        CHECK(Endpoint.UnbindAll<FTestResponse>() == 1);
        CHECK_FALSE(Endpoint.HasBinding<FTestResponse>());
    }

    CHECK_FALSE(Allocator.HasActiveAllocations());
}

TEST_CASE_METHOD(FEndpointFixture, "LocalMessageEndpoint does not allocate message storage during dispatch", "[Messaging][MessageEndpoint][Memory]")
{
    SECTION("When binding operations are performed")
    {
        const auto Before = Allocator.GetStats();

        REQUIRE(Endpoint.Bind<FTestCommand>(HandlerA));
        REQUIRE(Endpoint.Bind<FTestEvent>(HandlerB));
        REQUIRE(Endpoint.BindResponse<FTestResponse>(HandlerC));
        REQUIRE(Endpoint.Unbind<FTestCommand>(HandlerA));

        Endpoint.ClearBindings();

        const auto After = Allocator.GetStats();

        CHECK(After->TotalAllocations == Before->TotalAllocations);
        CHECK(After->AllocationCount == Before->AllocationCount);
        CHECK(After->UsedBytes == Before->UsedBytes);
    }

    SECTION("Given an existing command envelope")
    {
        REQUIRE(Endpoint.Bind<FTestCommand>(HandlerA));

        const auto Envelope = CreateEnvelope(FTestCommand{42});
        const auto References = Envelope.GetReferenceCount();
        const auto Before = Allocator.GetStats();

        FaultAllocator.SetFailAllocations(true);

        REQUIRE(Endpoint.Receive(Envelope));

        const auto After = Allocator.GetStats();

        CHECK(HandlerA.Calls == 1);
        CHECK(Envelope.GetReferenceCount() == References);
        CHECK(After->TotalAllocations == Before->TotalAllocations);
        CHECK(After->AllocationCount == Before->AllocationCount);
        CHECK(After->FailedAllocations == Before->FailedAllocations);
        CHECK(After->UsedBytes == Before->UsedBytes);

        FaultAllocator.SetFailAllocations(false);
    }

    CHECK_FALSE(Allocator.HasActiveAllocations());
}
