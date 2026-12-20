// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <cstddef>

#include <Cirmox/Util/Macro.h>

#ifndef CIRMOX_PROTOBUF_SERIALIZATION_MAX_TYPES
#define CIRMOX_PROTOBUF_SERIALIZATION_MAX_TYPES 32
#endif

#ifndef CIRMOX_PROTOBUF_STACK_BUFFER_SIZE
#define CIRMOX_PROTOBUF_STACK_BUFFER_SIZE 256
#endif

namespace Cirmox::Protobuf::Config
{
    CIRMOX_CONFIG_RANGE(size_t, ProtobufSerializationMaxTypes, CIRMOX_PROTOBUF_SERIALIZATION_MAX_TYPES, 1, 1024);
    CIRMOX_CONFIG_RANGE(size_t, ProtobufStackBufferSize, CIRMOX_PROTOBUF_STACK_BUFFER_SIZE, 1, 2 * 1024);
}
