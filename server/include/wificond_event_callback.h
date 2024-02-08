/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */


#ifndef WIFICOND_EVENT_CALLBACK_H
#define WIFICOND_EVENT_CALLBACK_H

#include <aidl/android/hardware/net/nlinterceptor/IInterceptor.h>

#define INTERCEPTOR_EVENT_COUNT    2
extern uint16_t wifiCondEventArray[INTERCEPTOR_EVENT_COUNT];

namespace aidl {
namespace android {
namespace hardware {
namespace net {
namespace nlinterceptor {


class WifiCondEventCallback : public IInterceptor {
public:
    WifiCondEventCallback() {}
    ~WifiCondEventCallback() {}
};

}  // namespace nlinterceptor
}  // namespace net
}  // namespace hardware
}  // namespace android
}  // namespace aidl

bool ReportNl80211EventInd(uint32_t NlFamily, uint32_t pid, uint8_t* data, size_t length);
bool ReportNl80211SubscribeInd(uint32_t NlFamily, uint32_t pid, uint8_t* data, size_t length);


#endif /* WIFICOND_EVENT_CALLBACK_H */
