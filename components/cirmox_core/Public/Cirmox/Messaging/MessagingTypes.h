// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <concepts>
#include <cstdint>
#include <type_traits>

#include <Cirmox/Util/DataObject.h>

namespace Cirmox
{
    using MessageTypeId = DataObjectTypeId;
    using MessageId = uint32_t;
    using MessageEndpointId = uint32_t;
    using MessageBindingId = uint32_t;

    namespace MessageTypeIds = DataObjectTypeIds;

    namespace MessageIds
    {
        inline constexpr MessageId Invalid = 0;
    }

    namespace MessageEndpointIds
    {
        inline constexpr MessageEndpointId Invalid = 0;
    }

    namespace MessageBindingIds
    {
        inline constexpr MessageBindingId Invalid = 0;
    }

    enum class EMessageKind : uint8_t
    {
        Invalid = 0,
        Command,
        Query,
        Event,
        Response
    };

    template <typename T>
    struct MessageTraits;

    template <typename T>
    concept CMessage = CDataObject<T> && requires
    {
        requires std::same_as<decltype(MessageTraits<std::remove_cvref_t<T>>::Kind), const EMessageKind>;

        typename std::integral_constant<EMessageKind, MessageTraits<std::remove_cvref_t<T>>::Kind>;

        typename MessageTraits<std::remove_cvref_t<T>>::ResponseType;

        requires(MessageTraits<std::remove_cvref_t<T>>::Kind == EMessageKind::Command || MessageTraits<std::remove_cvref_t<T>>::Kind == EMessageKind::Query ||
                 MessageTraits<std::remove_cvref_t<T>>::Kind == EMessageKind::Event || MessageTraits<std::remove_cvref_t<T>>::Kind == EMessageKind::Response);
    };

    template <CMessage T>
    inline constexpr MessageTypeId MessageTypeIdOf = DataObjectTypeIdOf<T>;

    template <CMessage T>
    inline constexpr EMessageKind MessageKindOf = MessageTraits<std::remove_cvref_t<T>>::Kind;

    template <CMessage T>
    using MessageResponseTypeOf = typename MessageTraits<std::remove_cvref_t<T>>::ResponseType;

    template <CMessage T>
    inline constexpr bool MessageHasResponse = !std::same_as<MessageResponseTypeOf<T>, void>;

    template <typename T>
    concept CResponse = CMessage<T> && MessageKindOf<T> == EMessageKind::Response && !MessageHasResponse<T>;

    template <typename T = void>
    using TMessageResponseType = T;

    template <CResponse T>
    struct TResponseBinding
    {
        MessageEndpointId EndpointId = MessageEndpointIds::Invalid;
        MessageBindingId Id = MessageBindingIds::Invalid;

        [[nodiscard]] bool IsValid() const noexcept { return EndpointId != MessageEndpointIds::Invalid && Id != MessageBindingIds::Invalid; }
    };

    template <typename T>
    concept CCommand = CMessage<T> && MessageKindOf<T> == EMessageKind::Command && (!MessageHasResponse<T> || CResponse<MessageResponseTypeOf<T>>);

    template <typename T>
    concept COneWayCommand = CCommand<T> && !MessageHasResponse<T>;

    template <typename T>
    concept CQuery = CMessage<T> && MessageKindOf<T> == EMessageKind::Query && CResponse<MessageResponseTypeOf<T>>;

    template <typename T>
    concept CRequest = (CCommand<T> || CQuery<T>) && MessageHasResponse<T>;

    template <typename T>
    concept CEvent = CMessage<T> && MessageKindOf<T> == EMessageKind::Event && !MessageHasResponse<T>;

    template <typename T>
    concept CValidMessage = CCommand<T> || CQuery<T> || CEvent<T> || CResponse<T>;

    template <typename T>
    concept CIncomingMessage = CCommand<T> || CQuery<T> || CEvent<T>;
}

#define CIRMOX_DECLARE_MESSAGE_INTERNAL(Type, Id, MessageKind, Response)                                                                                       \
    CIRMOX_DECLARE_DATA_OBJECT(Type, Id)                                                                                                                       \
                                                                                                                                                               \
    template <>                                                                                                                                                \
    struct Cirmox::MessageTraits<Type>                                                                                                                         \
    {                                                                                                                                                          \
        static constexpr Cirmox::EMessageKind Kind = MessageKind;                                                                                              \
        using ResponseType = Response;                                                                                                                         \
    };

#define CIRMOX_DECLARE_COMMAND(Type, Id, ...)                                                                                                                  \
    CIRMOX_DECLARE_MESSAGE_INTERNAL(Type, Id, Cirmox::EMessageKind::Command, Cirmox::TMessageResponseType<__VA_ARGS__>)

#define CIRMOX_DECLARE_QUERY(Type, Id, Response) CIRMOX_DECLARE_MESSAGE_INTERNAL(Type, Id, Cirmox::EMessageKind::Query, Response)

#define CIRMOX_DECLARE_EVENT(Type, Id) CIRMOX_DECLARE_MESSAGE_INTERNAL(Type, Id, Cirmox::EMessageKind::Event, void)

#define CIRMOX_DECLARE_RESPONSE(Type, Id) CIRMOX_DECLARE_MESSAGE_INTERNAL(Type, Id, Cirmox::EMessageKind::Response, void)
