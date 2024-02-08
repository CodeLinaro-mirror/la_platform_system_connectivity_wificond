/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */


#pragma once

#include <stdio.h>
#include <unistd.h>

#include <interceptor_message_def.h>

#define INTERCEPTOR_INSTANCE_ID                                                      ((uint16_t) 0x2220)

#define INTERCEPTOR_EVENTGROUP_ID                                                    ((uint16_t) 0xBBB0)

#define INTERCEPTOR_SERVICE_APP_NAME                                                 "nlinterceptor_service"	
#define INTERCEPTOR_SEND_NLMSG_REQ                                                  (NlinterceptorMsg)(INTERCEPTOR_REQ_BASE + 0x0004)

#ifdef INTERCEPTOR_REQ_COUNT
#undef INTERCEPTOR_REQ_COUNT
#define INTERCEPTOR_REQ_COUNT                                                       5
#endif

#define INTERCEPTOR_IND_BASE                                                        ((NlinterceptorMsg)(0x8000))

#define INTERCEPTOR_ON_RECEIVE_RESPONSE_IND                                         (NlinterceptorMsg)(INTERCEPTOR_IND_BASE  + 0x0000)
#define INTERCEPTOR_ON_RECEIVE_SUBCRIBLE_IND                                        (NlinterceptorMsg)(INTERCEPTOR_IND_BASE  + 0x0001)

#define INTERCEPTOR_EVENT_COUNT                                                     2

