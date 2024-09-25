/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#ifndef WIFICOND_MESSAGE_HANDLER_H
#define WIFICOND_MESSAGE_HANDLER_H

#include <rpc/util/someip_util.h>

using qti::hal::rpc::SomeipMessage;

void WifiCondProcessSomeIPRequestMessage(const std::shared_ptr<SomeipMessage> &msg);

bool WifiCondSomeIPSendMessage(std::shared_ptr<SomeipMessage> message);


#endif /* WIFICOND_MESSAGE_HANDLER_H */
