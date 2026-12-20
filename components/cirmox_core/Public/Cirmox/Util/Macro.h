// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#define CIRMOX_CONFIG_CONST(Type, Name, Value, Condition)                                                                                                      \
    inline constexpr Type Name = (Value);                                                                                                                      \
    static_assert((Condition), "Invalid config: " #Name)

#define CIRMOX_CONFIG_RANGE(Type, Name, Value, Min, Max) CIRMOX_CONFIG_CONST(Type, Name, Value, (Value) >= (Min) && (Value) <= (Max))
