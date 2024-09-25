/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include <rpc/util/log_common.h>
#include <rpc/util/someip_server.h>

#include "wificond_someip_server.h"
#include "wificond_message_handler.h"
#include "wificond_event_callback.h"
#include "interceptor_service_someip_def.h"

using qti::hal::rpc::SomeipContext;
using qti::hal::rpc::SomeipCallback;
using qti::hal::rpc::SomeipServer;

std::shared_ptr<SomeipServer> wificond_someip_server;

bool WifiCondSomeIPServerInit()
{
    ALOGI("WifiCond someip service main loop init...");
    SomeipCallback cb(nullptr,
                      WifiCondProcessSomeIPRequestMessage);
    wificond_someip_server->setup(cb);
	
    SomeipContext context(WIFI_COND_SERVICE_ID, INTERCEPTOR_INSTANCE_ID,
        INTERCEPTOR_EVENTGROUP_ID, WifiCondEvent);
    wificond_someip_server = std::make_shared<SomeipServer>(INTERCEPTOR_SERVICE_APP_NAME, context);
    if (!wificond_someip_server)
        return false;
	return true;

}

void WifiCondSomeIPServerDeinit()
{

}

bool WifiCondSomeIPServerStart()
{
    if (!wificond_someip_server)
        return false;
    ALOGI("WifiCond someip service main loop start...");
	return wificond_someip_server->start();

}

void WifiCondSomeIPServerStop()
{
	ALOGI("WifiCond someip service main loop stop...");
    if (wificond_someip_server)
        wificond_someip_server->stop();
    wificond_someip_server = nullptr;
}

bool WifiCondSomeIPSendEvent(uint16_t message_type, std::vector<uint8_t> &data)
{
    if (!wificond_someip_server)
        return false;
    return wificond_someip_server->sendEvent(message_type, data);
}

bool WifiCondSomeIPSendMessage(std::shared_ptr<SomeipMessage> message)
{
    if (!wificond_someip_server)
        return false;
    return wificond_someip_server->sendMessage(message);
}

