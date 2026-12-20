// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <concepts>
#include <functional>
#include <type_traits>

#include <Cirmox/Messaging/MessageEnvelope.h>
#include <Cirmox/Messaging/MessagingTypes.h>

namespace Cirmox
{
    template <typename T>
    concept CHandlerObject = std::is_object_v<T> && !std::is_const_v<T> && !std::is_volatile_v<T>;

    template <typename THandler, typename T>
    concept CMessageHandler =
        CValidMessage<T> && CHandlerObject<THandler> && requires(THandler& Handler, const T& Message, const FMessageEnvelopeHeader& Header)
        {
            { std::invoke(Handler, Message, Header) } -> std::same_as<void>;
        };

    template <typename TObject, typename T, auto Method>
    concept CMessageMethod = CValidMessage<T> && CHandlerObject<TObject> && std::is_member_function_pointer_v<decltype(Method)> &&
        requires(TObject& Object, const T& Message, const FMessageEnvelopeHeader& Header)
        {
            { std::invoke(Method, Object, Message, Header) } -> std::same_as<void>;
        };
}
