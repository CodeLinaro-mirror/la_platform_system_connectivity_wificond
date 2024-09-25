/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */
#include <rpc/util/log_common.h>

#include <rpc/util/common_util.h>
#include <interceptor_msg.h>
#include <interceptor_msg_common.h>
#include <netlink_msg_info.h>

#include "wificond_message_handler.h"
#include "interceptor_service_someip_def.h"
#include "wificond.h"

#include <functional>
#include <map>

#define WIFICOND_PRINT_CFM_STATUS(function, status) \
    do { \
		ALOGD("Wificond Someip Service: %s: result %s.", \
			__func__, toString((status).code).c_str()); \
    } while (0)

static int32_t WifiCondGetInstanceId(uint8_t* data, size_t offset)
{
    return (int32_t)(data[offset] | data[offset + 1] << 8 | data[offset + 2] << 16 | data[offset + 3] << 24);
}

template <typename Param>
static void ScopedAStatus2Param(const ndk::ScopedAStatus& status, Param& param)
{
    param.status = (int32_t)status.code;
    param.info = status.description;
}

/**
 * Start wificond request method function hanlder.
 */
static bool WificondSerializeStatus(const ndk::ScopedAStatus& status, std::vector<uint8_t>& outData)
{
    return NlinterceptorSerializeHalStatus((int32_t)status.code, status.description, outData);
}


static bool WifiCondMsgHandlerCreateSocket(uint8_t* data, size_t length, std::vector<uint8_t>& outData)
{
	static uint32_t sync = 0;
	int port_id;
    CreateSocketReqParam param;
    if (!InterceptorParseCreateSocketReq(data, length, param)) {
        ALOGE("Wifi Cond parse create socket request fail.");
		ndk::ScopedAStatus status(ndk::WifiStatusCode::ERROR_INVALID_ARGS);
	return WificondSerializeStatus(status, outData);
    }

	if (sync%2 == 0){
	    port_id = someip_wificond_create_socket(param.nlFamily, param.clientNlPid, param.clientName.c_str(), 0);
	}else if (sync%2 == 1){
		port_id = someip_wificond_create_socket(param.nlFamily, param.clientNlPid, param.clientName.c_str(), 1);
	}
	sync++;
	ndk::ScopedAStatus status(ndk::WifiStatusCode::SUCCESS); 
	InterceptedSocket InterceptorS;
	InterceptorS.nlFamily = param.nlFamily;
	InterceptorS.portId = port_id;
	HalStatusParam InterceptorP;
    InterceptorP.status = (int32_t)status.code;
    InterceptorP.info = status.description;

    WIFICOND_PRINT_CFM_STATUS(__func__, status);
    return InterceptorSerializeCreateSocketCfm(InterceptorP, InterceptorS, outData);


}

static bool WifiCondMsgHandlerCloseSocket(uint8_t* data, size_t length, std::vector<uint8_t>& outData)
{
	InterceptedSocket handle;
	if (!InterceptorParseCloseSocketReq(data, length, handle)) {
        ALOGE("Wifi Cond parse delete socket request fail.");
		ndk::ScopedAStatus status(ndk::WifiStatusCode::ERROR_INVALID_ARGS);
		return WificondSerializeStatus(status, outData);
	}

	someip_wificond_close_socket(handle.nlFamily, handle.portId);
	ndk::ScopedAStatus status(ndk::WifiStatusCode::SUCCESS); 

	WIFICOND_PRINT_CFM_STATUS(__func__, status);

	return WificondSerializeStatus(status, outData);

}

static bool WifiCondMsgHandlerSubcribeGroup(uint8_t* data, size_t length, std::vector<uint8_t>& outData)
{
	SubscribeGroupReqParam param;
	if (!InterceptorParseSubscribeGroupReq(data, length, param)) {
        ALOGE("Wifi Cond parse subscribe group request fail.");
		ndk::ScopedAStatus status(ndk::WifiStatusCode::ERROR_INVALID_ARGS);
		return WificondSerializeStatus(status, outData);
	}

	someip_wificond_subscribe_group(param.handle.nlFamily, param.handle.portId, param.nlGroup);

	ndk::ScopedAStatus status(ndk::WifiStatusCode::SUCCESS); 
	WIFICOND_PRINT_CFM_STATUS(__func__, status);

	return WificondSerializeStatus(status, outData);
}

static bool WifiCondMsgHandlerUnsubcribeGroup(uint8_t* data, size_t length, std::vector<uint8_t>& outData)
{
	UnsubscribeGroupReqParam param;
	if (!InterceptorParseUnsubscribeGroupReq(data, length, param)) {
        ALOGE("Wifi Cond parse unsubscribe group request fail.");
		ndk::ScopedAStatus status(ndk::WifiStatusCode::ERROR_INVALID_ARGS);
		return WificondSerializeStatus(status, outData);
	}

	someip_wificond_unsubscribe_group(param.handle.nlFamily, param.handle.portId, param.nlGroup);

	ndk::ScopedAStatus status(ndk::WifiStatusCode::SUCCESS); 
	WIFICOND_PRINT_CFM_STATUS(__func__, status);

	return WificondSerializeStatus(status, outData);
}




static bool WifiCondMsgHandlerSendNl80211Cmd(uint8_t* data, size_t length, std::vector<uint8_t>& outData)
{
	NlmsgInfo  msgInfo;
	if (!DeserializeNlmsgInfo(data, length, msgInfo)) {
        ALOGE("Wifi Cond Send NL80211 cmd fail.");
		ndk::ScopedAStatus status(ndk::WifiStatusCode::ERROR_INVALID_ARGS);
		return WificondSerializeStatus(status, outData);
	}
	string nlmsg;
	Vector2String(msgInfo.nlmsg, nlmsg);
	
	someip_wificond_send_nl80211_cmd(msgInfo.nlFamily, msgInfo.pid, (uint8_t *)nlmsg.c_str(), nlmsg.size());

	return false;
}

typedef std::function< bool (uint8_t*, size_t, std::vector<uint8_t>& ) > MessageHandler;
static std::map<uint16_t, MessageHandler> msgHandlerMap = {
    /* IWifi exported method handlers */
    {INTERCEPTOR_CREATE_SOCKET_REQ, &WifiCondMsgHandlerCreateSocket},
    {INTERCEPTOR_CLOSE_SOCKET_REQ, &WifiCondMsgHandlerCloseSocket},
    {INTERCEPTOR_SUBSCRIBE_GROUP_REQ, &WifiCondMsgHandlerSubcribeGroup},
    {INTERCEPTOR_UNSUBSCRIBE_GROUP_REQ, &WifiCondMsgHandlerUnsubcribeGroup},
    {INTERCEPTOR_SEND_NLMSG_REQ, &WifiCondMsgHandlerSendNl80211Cmd},

};

static inline MessageHandler WifiCondGetMessageHandler(uint16_t methodId)
{
    auto item = msgHandlerMap.find(methodId);
    if (item != msgHandlerMap.end())
        return item->second;

    return nullptr;
}
#define ENABLE_DATA_DUMP

#ifdef ENABLE_DATA_DUMP
static void WifiCondDumpData(const char* description, uint16_t id, uint8_t *data, size_t length)
{
    ALOGV("Wifi Cond Dump: %s: id: 0x%x length: 0x%x", description, id, length);

    if (!data) return;
	DumpBuff(DEBUG_VERBOS,data, length);
    ALOGV("Dump Data Completed");
}
#endif

void WifiCondProcessSomeIPRequestMessage(const std::shared_ptr<SomeipMessage> &msg)
{
    uint16_t methodId = msg->getMethodId();

    ALOGD("Recv Someip Request message with method_id 0x%04X", methodId);

#ifdef ENABLE_DATA_DUMP
    WifiCondDumpData("SomeIP Request", methodId, msg->getData(), msg->getLength());
#endif

    MessageHandler handler = WifiCondGetMessageHandler(methodId);
    if (!handler) {
        ALOGE("Unspported SomeIP request method id 0x%x", methodId);
	return;
    }

    std::vector<uint8_t> response_data;
    bool ret = handler(msg->getData(), msg->getLength(), response_data);
    if (!ret) {
		if (methodId == INTERCEPTOR_SEND_NLMSG_REQ)
		{
			ALOGV("Pending, don't send back SomeIP Respone.");
			return;
		}
		else
    	{
			ALOGE("Process SomeIP Request fail, method_id: 0x%x", methodId);
			return;
		}
    }

#ifdef ENABLE_DATA_DUMP
    WifiCondDumpData("SomeIP Response", methodId, response_data.data(), response_data.size());
#endif  

    std::shared_ptr<SomeipMessage> response = std::make_shared<SomeipMessage>(msg->createResponse(response_data));
    ret = WifiCondSomeIPSendMessage(response);
    if (!ret)
        ALOGE("Send SomeIP Response fail.");
}

