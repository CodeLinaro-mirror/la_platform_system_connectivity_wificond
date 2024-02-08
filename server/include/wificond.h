/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */
#ifndef WIFICOND_H
#define WIFICOND_H

int someip_wificond_create_socket(int32_t nlFamily, int32_t clientNlPid, const char *clientName, bool socketType);
void someip_wificond_close_socket(int32_t nlFamily, int32_t interceptorNlPid);
void someip_wificond_subscribe_group(int32_t nlFamily, int32_t interceptorNlPid, int32_t nlGroup);
void someip_wificond_unsubscribe_group(int32_t nlFamily, int32_t interceptorNlPid, int32_t nlGroup);
int someip_wificond_send_nl80211_cmd(int32_t nlFamily, int32_t interceptorNlPid, uint8_t *payload, int32_t payloadLength);
#endif /* WIFICOND_H */
