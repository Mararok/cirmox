// SPDX-FileCopyrightText: Copyright The Cirmox Project Contributors
// SPDX-License-Identifier: Apache-2.0

#pragma once

#include <Cirmox/Util/Macro.h>
#include <cstddef>


#ifndef CIRMOX_MESSAGING_DEFAULT_MAX_ENDPOINTS
#define CIRMOX_MESSAGING_DEFAULT_MAX_ENDPOINTS 16
#endif

#ifndef CIRMOX_MESSAGING_DEFAULT_MAX_BINDINGS
#define CIRMOX_MESSAGING_DEFAULT_MAX_BINDINGS 32
#endif

#ifndef CIRMOX_MESSAGING_DEFAULT_MAX_PENDING_REQUESTS
#define CIRMOX_MESSAGING_DEFAULT_MAX_PENDING_REQUESTS 16
#endif

namespace Cirmox::Config
{
    CIRMOX_CONFIG_RANGE(size_t, MessagingDefaultMaxBindings, CIRMOX_MESSAGING_DEFAULT_MAX_BINDINGS, 1, 1024);
    CIRMOX_CONFIG_RANGE(size_t, MessagingDefaultMaxEndpoints, CIRMOX_MESSAGING_DEFAULT_MAX_ENDPOINTS, 1, 1024);
    CIRMOX_CONFIG_RANGE(size_t, MessagingDefaultMaxPendingRequests, CIRMOX_MESSAGING_DEFAULT_MAX_PENDING_REQUESTS, 1, 1024);


}
