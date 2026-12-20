// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Util/Macro.h>
#include <cstddef>

#ifndef CIRMOX_SERIALIZATION_MAX_TYPES
#define CIRMOX_SERIALIZATION_MAX_TYPES 32
#endif

#ifndef CIRMOX_SERIALIZATION_MAX_FORMATS
#define CIRMOX_SERIALIZATION_MAX_FORMATS 4
#endif

namespace Cirmox::Config
{
    CIRMOX_CONFIG_RANGE(size_t, SerializationMaxTypes, CIRMOX_SERIALIZATION_MAX_TYPES, 1, 1024);
    CIRMOX_CONFIG_RANGE(size_t, SerializationMaxFormats, CIRMOX_SERIALIZATION_MAX_FORMATS, 1, 255);
}
