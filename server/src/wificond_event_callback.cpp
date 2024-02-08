/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include <util/log_cmn.h>

#include <util/common_util.h>
#include <util/someip_api.h>
#include <interceptor_msg.h>
#include <interceptor_msg_common.h>
#include <netlink_msg_info.h>

#include "wificond_event_callback.h"
#include "interceptor_service_someip_def.h"

uint16_t wifiCondEventArray[INTERCEPTOR_EVENT_COUNT] = {
    INTERCEPTOR_ON_RECEIVE_RESPONSE_IND,
	INTERCEPTOR_ON_RECEIVE_SUBCRIBLE_IND,
};


static ndk::ScopedAStatus WifiCondSendEvent(uint16_t eventId, std::vector<uint8_t>& data)
{
    if (!someip_send_event(eventId, data.data(), data.size())) {
	    ALOGD("WifiCond Failed to send event ID: %d", eventId);
	return ndk::ScopedAStatus::fail(ndk::WifiStatusCode::ERROR_BUSY);
    }

    return ndk::ScopedAStatus::ok();
}

bool ReportNl80211EventInd(uint32_t NlFamily, uint32_t pid, uint8_t* data, size_t length)
{
	NlmsgInfo nlmsgInfo;
	nlmsgInfo.nlmsg.assign(data, data + length);
	nlmsgInfo.nlFamily = NlFamily;
	nlmsgInfo.pid = pid;
	std::vector<uint8_t> payload;
	ndk::ScopedAStatus Status;
	if (SerializeNlmsgInfo(nlmsgInfo, payload)) {
		 Status = WifiCondSendEvent(INTERCEPTOR_ON_RECEIVE_RESPONSE_IND, payload);
	}
	return Status.isOk();
}

bool ReportNl80211SubscribeInd(uint32_t NlFamily, uint32_t pid, uint8_t* data, size_t length)
{
	NlmsgInfo nlmsgInfo;
	nlmsgInfo.nlmsg.assign(data, data + length);
	nlmsgInfo.nlFamily = NlFamily;
	nlmsgInfo.pid = pid;
	std::vector<uint8_t> payload;
	ndk::ScopedAStatus Status;
	if (SerializeNlmsgInfo(nlmsgInfo, payload)) {
		 Status = WifiCondSendEvent(INTERCEPTOR_ON_RECEIVE_SUBCRIBLE_IND, payload);
	}
	return Status.isOk();
}

