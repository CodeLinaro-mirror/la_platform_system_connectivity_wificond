/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include <iostream>
#include <thread>
#include <util/log_cmn.h>

#include <util/someip_api.h>
#include <util/someip_common_def.h>

#include "wificond_someip_server.h"
#include "wificond_message_handler.h"
#include "wificond_event_callback.h"
#include "interceptor_service_someip_def.h"

static char WIFICOND_SERVICE_NAME[] = INTERCEPTOR_SERVICE_APP_NAME;

static void WifiCondInitSomeIPRegisterInfo(SomeipRegisterInfo* info)
{
    info->context.app_name = WIFICOND_SERVICE_NAME;
    info->context.service_id = WIFI_COND_SERVICE_ID;
    info->context.service_instance_id = INTERCEPTOR_INSTANCE_ID;

    info->context.eventgroup_id = INTERCEPTOR_EVENTGROUP_ID;
    info->context.event_id_number = INTERCEPTOR_EVENT_COUNT;
    info->context.event_id = wifiCondEventArray;

    info->dataCallback = &WifiCondProcessSomeIPRequestMessage; 
}

bool WifiCondSomeIPServerInit()
{
    SomeipRegisterInfo registerInfo;
    WifiCondInitSomeIPRegisterInfo(&registerInfo);
	
    ALOGI("WifiCond someip service init...");

    uint8_t retryCount = 0;
    while (true) {
        retryCount++;
	if (someip_init(&registerInfo)) {
			ALOGI("WifiCond someip service app init successful");
            break;
        }

        if (retryCount > 20) {
			ALOGE("WifiCond Someip service init fail");
            return -1;
        }

        usleep(1000);
    }

    return true;
}

void WifiCondSomeIPServerDeinit()
{
	ALOGI("WifiCond someip service deinit...");

    someip_deinit();
}

bool WifiCondSomeIPServerStart()
{
	ALOGI("WifiCond someip service main loop start...");
    return someip_open();
}

void WifiCondSomeIPServerStop()
{
	ALOGI("WiFicond someip service main loop stop...");
    someip_deinit();
}
