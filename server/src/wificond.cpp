/*
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */

#include <signal.h>
#include <cassert>

#include "wificond_event_callback.h"
#include "wificond_someip_server.h"
#include "wificond.h"

#include <pthread.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <errno.h>
#include <unistd.h>
#include <sys/prctl.h>
#include <poll.h>
#include <sys/types.h>
#include <stdio.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <malloc.h>
#include <termios.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <signal.h>
#include <linux/if_ether.h>
#include <linux/if.h>
#include <netlink/genl/ctrl.h>
#include <netlink/genl/genl.h>
#include <netlink/genl/family.h>
#include <netlink/socket.h>
#include <netlink/attr.h>
#include <linux/nl80211.h>
#include <linux/socket.h>
#include <linux/types.h>
#include <inttypes.h>
#include <sys/stat.h>
#include <rpc/util/properties.h>
#include <rpc/util/log_common.h>

//#define SOMEIP_ENUMRATION

#define WIFICOND_SYNC_SOCK_PORT       647
#define WIFICOND_ASYNC_SOCK_PORT     648
//#define TX_THREAD
#define RX_THREAD
#define APP_NAME "wificond"


struct nl80211_state {
    struct nl_sock *nl_sock;
    struct genl_family * nl80211_family_ptr;
    struct nl_cache * nl_cache;
	unsigned int client_pid;
    unsigned int nl80211_id;
    unsigned int nl80211_seq;
    unsigned int nl80211_ack_need;
    struct nl_cb *s_cb;
    bool nlInitialized;
};




typedef struct
{
    struct nl80211_state nlstate;
}nl_handle_t;
static nl_handle_t sync_netlink = {0};
static nl_handle_t async_netlink = {0};
static bool wificond_running = true;


static void sendMsgtoRxThread(nl_handle_t *nl_handle, uint8_t *payload, int32_t payloadLength);


static void nl80211_cleanup(struct nl80211_state *state)
{
    nl_socket_free(state->nl_sock);
    nl_cb_put (state->s_cb);
    if (state->nl_cache){
        nl_cache_free(state->nl_cache);
    }
    if (state->nl80211_id){
        genl_family_put(state->nl80211_family_ptr);
    }
    state->nlInitialized = false;
}

static int ack_handler(struct nl_msg *msg, void *arg)
{
    int *ret = (int *)arg;
    *ret = 0;
	ALOGD("ack_handler seq 0x%x ack_need %d", sync_netlink.nlstate.nl80211_seq, sync_netlink.nlstate.nl80211_ack_need);
	if (sync_netlink.nlstate.nl80211_ack_need){
		DumpBuff(DEBUG_VERBOS,(uint8_t*)nlmsg_hdr(msg), nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
#ifdef RX_THREAD
		sendMsgtoRxThread(&sync_netlink, (uint8_t*)nlmsg_hdr(msg), nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
#else
		ReportNl80211EventInd(AF_NETLINK, sync_netlink.nlstate.client_pid,(uint8_t*)nlmsg_hdr(msg), nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
#endif
	}
	return NL_SKIP;
}

static int finish_handler(struct nl_msg *msg, void *arg)
{
    int *ret = (int *)arg;
    *ret = 0;
	ALOGD("finish_handler seq 0x%x", sync_netlink.nlstate.nl80211_seq);
	DumpBuff(DEBUG_VERBOS,(uint8_t*)nlmsg_hdr(msg), nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
#ifdef RX_THREAD
	sendMsgtoRxThread(&sync_netlink, (uint8_t*)nlmsg_hdr(msg), nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
#else
	ReportNl80211EventInd(AF_NETLINK, sync_netlink.nlstate.client_pid,(uint8_t*)nlmsg_hdr(msg), nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
#endif
    return NL_SKIP;
}

static int error_handler(struct sockaddr_nl *nla, struct nlmsgerr *err, void *arg)
{
    int *ret = (int *)arg;
    *ret = err->error;
	ALOGE("error_handler %d", *ret);
    return NL_SKIP;
}


static int no_seq_check(struct nl_msg *msg, void *arg)
{
	ALOGV("no_seq_check");
    return NL_OK;
}

static int parse_response_handler(struct nl_msg *msg, void *arg)
{
	ALOGD("parse_response_handler seq 0x%x, len %d", sync_netlink.nlstate.nl80211_seq, nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
	DumpBuff(DEBUG_VERBOS,(uint8_t*)nlmsg_hdr(msg), nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
#ifdef RX_THREAD
	sendMsgtoRxThread(&sync_netlink, (uint8_t*)nlmsg_hdr(msg), nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
#else
	ReportNl80211EventInd(AF_NETLINK, sync_netlink.nlstate.client_pid,(uint8_t*)nlmsg_hdr(msg), nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
#endif
    return NL_SKIP;
}

static int parse_event_handler(struct nl_msg *msg, void *arg)
{
	ALOGD("parse_event_handler client_pid 0x%x, len %d", async_netlink.nlstate.client_pid, nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
	DumpBuff(DEBUG_VERBOS,(uint8_t*)nlmsg_hdr(msg), nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
#ifdef RX_THREAD
	sendMsgtoRxThread(&async_netlink, (uint8_t*)nlmsg_hdr(msg), nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
#else
	ReportNl80211SubscribeInd(AF_NETLINK, async_netlink.nlstate.client_pid,(uint8_t*)nlmsg_hdr(msg), nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
#endif
    return NL_SKIP;
}

int someip_add_nl80211_membership(struct nl_sock *sock, int group_id)
{
    if (group_id >= 0){
        return nl_socket_add_membership(sock, group_id);
    }
	return -1;
}

int someip_drop_nl80211_membership(struct nl_sock *sock, int group_id)
{
    if (group_id >= 0){
        return nl_socket_drop_membership(sock, group_id);
    }
	return -1;
}


static int nl80211_init(struct nl80211_state *state)
{
    int err;

    if (state->nlInitialized){
        ALOGI("NL Soclet Already initialized");
        return 0;
    }

    //memset(state, 0, sizeof(struct nl80211_state));

    state->nlInitialized = false;
    state->s_cb = nl_cb_alloc(NL_CB_DEFAULT);
    if (!state->s_cb){
        ALOGE("Failed to allocate memory");
        err = -1;
        goto out_handle_destroy;
    }

    state->nl_sock = nl_socket_alloc_cb(state->s_cb);
    if (!state->nl_sock){
        ALOGE("Failed to allocate netlink socket.");
        err = -1;
        goto out_handle_destroy;
    }
    nl_socket_set_local_port(state->nl_sock, state->client_pid);

    if (genl_connect(state->nl_sock)){
        ALOGE("Failed to connect to generic netlink.");
        err = -1;
        goto out_handle_destroy;
    }

    if (genl_ctrl_alloc_cache(state->nl_sock, &(state->nl_cache))){
        ALOGE("Error in Allocating Cache");
        err = -1;
        goto out_handle_destroy;
    }
    state->nl80211_family_ptr = genl_ctrl_search_by_name(state->nl_cache,"nl80211");

    if(!state->nl80211_family_ptr){
        ALOGE("Failed to get n180211 family.");
        err = -1;
        goto out_handle_destroy;
    }

    state->nl80211_id = genl_family_get_id(state->nl80211_family_ptr);

    if (state->nl80211_id == 0){
        ALOGE("nl80211 not found.");
        err = -1;
        goto out_handle_destroy;
    }
	
	nl_cb_set(state->s_cb, NL_CB_SEQ_CHECK, NL_CB_CUSTOM,
		  no_seq_check, NULL);
	nl_cb_set(state->s_cb, NL_CB_VALID, NL_CB_CUSTOM,
		  parse_event_handler, NULL);


    state->nlInitialized = true;

    ALOGD("NL80211 Init Done.");
    return 0;

out_handle_destroy:
    nl80211_cleanup(state);
    return err;
}

static int SendMsgUsingNL80211(nl_handle_t *nl_handle, uint8_t *payload, uint32_t payloadLength)
{
		struct nl_msg * msg;
		struct genlmsghdr *msg_hdr;
		struct nlattr *attr_ifindex, *attr_ifname;
		uint8_t *p_attr_ifindex;
		char ifname[IFNAMSIZ] = {0};
		struct nl_cb * cb;
		int err = 0;
		int nl_flags = 0;
		uint32_t 		local_idx; /*local net index*/
		uint16_t		nlmsg_type; /* Message content */
		uint16_t		nlmsg_flags;	/* Additional flags */
		uint32_t		nlmsg_seq;	/* Sequence number */
		uint32_t		nlmsg_pid;	/* Sending process port ID */
		uint32_t		nlattr_ifindex;	/* NL80211_ATTR_IFINDEX*/

		msg = nlmsg_alloc();
		if (!msg){
			ALOGE("failed to allocate netlink message");
			return -1;
		}

		cb = nl_cb_alloc(NL_CB_DEFAULT);
		if (!cb){
			ALOGE("failed to allocate netlink callbacks");
			err = -1;
			goto out_free_msg;
		}

		if (payloadLength < (NLMSG_HDRLEN + GENL_HDRLEN)){
			ALOGE("wrong payloadLength %d", payloadLength);
			err = -1;
			goto out_free_msg;
		}
		nlmsg_type =  payload[4] | (payload[5] << 8);
		nlmsg_flags = payload[6] | (payload[7] << 8);
		nl_handle->nlstate.nl80211_ack_need = nlmsg_flags & NLM_F_ACK;
		nlmsg_seq =   payload[8] | (payload[9] << 8) | (payload[10] << 16) | (payload[11] << 24);
		nlmsg_pid =   payload[12] | (payload[13] << 8) | (payload[14] << 16) | (payload[15] << 24);

		nl_handle->nlstate.nl80211_seq = nlmsg_seq;
		ALOGD("nlmsg_type 0x%x, nlmsg_flags 0x%x, nlmsg_seq 0x%x, nlmsg_pid 0x%x", nlmsg_type, nlmsg_flags, nlmsg_seq, nlmsg_pid);

		genlmsg_put(msg, nlmsg_pid, nlmsg_seq, nlmsg_type, 0,
			nlmsg_flags, payload[NLMSG_HDRLEN], payload[NLMSG_HDRLEN + 1]);
		nlmsg_append(msg, payload + NLMSG_HDRLEN + GENL_HDRLEN, payloadLength - NLMSG_HDRLEN- GENL_HDRLEN, 0);

		/*hack NL80211_ATTR_IFINDEX*/
		msg_hdr = (struct genlmsghdr *)nlmsg_data(nlmsg_hdr(msg));
		attr_ifname = nla_find(genlmsg_attrdata(msg_hdr, 0),
			  genlmsg_attrlen(msg_hdr, 0), NL80211_ATTR_IFNAME);
		attr_ifindex = nla_find(genlmsg_attrdata(msg_hdr, 0),
			  genlmsg_attrlen(msg_hdr, 0), NL80211_ATTR_IFINDEX);
		if (attr_ifname && attr_ifindex){
			nla_strlcpy(ifname, attr_ifname, IFNAMSIZ);
			ALOGV("ifname %s\n", ifname);
			local_idx = if_nametoindex(ifname);
			ALOGV("local idx is %d\n", local_idx);
			nlattr_ifindex = nla_get_u32(attr_ifindex);
			ALOGV("remote idx is %d\n", nlattr_ifindex);
			if (nlattr_ifindex != local_idx)
			{
				ALOGD("replace by local idx %d, ifname %s\n", local_idx, ifname);
				p_attr_ifindex = (uint8_t *)attr_ifindex;
				p_attr_ifindex[4] = local_idx & 0xff;
				p_attr_ifindex[5] = (local_idx & 0xff00) >> 8;
				p_attr_ifindex[6] = (local_idx & 0xff0000) >> 16;
				p_attr_ifindex[7] = (local_idx & 0xff000000) >> 24;
			}
		}else if (!attr_ifname && attr_ifindex && (msg_hdr->cmd == NL80211_CMD_GET_WIPHY)){
			ALOGV("no attr_ifname\n");
			local_idx = if_nametoindex("wlan0");
			ALOGV("local idx is %d\n", local_idx);
			nlattr_ifindex = nla_get_u32(attr_ifindex);
			ALOGV("remote idx is %d\n", nlattr_ifindex);
			if (nlattr_ifindex != local_idx)
			{
				ALOGD("replace by local idx %d, ifname %s\n", local_idx, "wlan0");
				p_attr_ifindex = (uint8_t *)attr_ifindex;
				p_attr_ifindex[4] = local_idx & 0xff;
				p_attr_ifindex[5] = (local_idx & 0xff00) >> 8;
				p_attr_ifindex[6] = (local_idx & 0xff0000) >> 16;
				p_attr_ifindex[7] = (local_idx & 0xff000000) >> 24;
				nla_put_string(msg, NL80211_ATTR_IFNAME, "wlan0");
			}
		}
		ALOGD("SendMsgUsingNL80211 client_pid 0x%x, len %d", nl_handle->nlstate.client_pid, nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);
		DumpBuff(DEBUG_VERBOS,(uint8_t*)nlmsg_hdr(msg), nlmsg_datalen(nlmsg_hdr(msg)) + NLMSG_HDRLEN);

		err = nl_send_auto_complete(nl_handle->nlstate.nl_sock, msg);
		if (err < 0){
			goto out;
		}

		err = 1;

		nl_cb_err(cb, NL_CB_CUSTOM, error_handler, &err);
		nl_cb_set(cb, NL_CB_FINISH, NL_CB_CUSTOM, finish_handler, &err);
		nl_cb_set(cb, NL_CB_ACK, NL_CB_CUSTOM, ack_handler, &err);
		nl_cb_set(cb, NL_CB_SEQ_CHECK, NL_CB_CUSTOM,no_seq_check, NULL);
		nl_cb_set(cb, NL_CB_VALID, NL_CB_CUSTOM, parse_response_handler,NULL);

		while (err > 0){
			nl_recvmsgs(nl_handle->nlstate.nl_sock, cb);
		}
	out:
		nl_cb_put(cb);
	out_free_msg:
		nlmsg_free(msg);
		return err;

}

static int msgTxQid = 0;
static int msgRxQid = 0;
static pthread_t msgTxpid = 0;
static pthread_t msgRxpid = 0;

#define MAX_MSG_DATA_LEN                         (3000)
#define MSG_TYPE_SOMEIP                          (1)

struct message_t{
    long type;
    nl_handle_t *nl_handle;
    uint16_t data_size;
    uint8_t data[MAX_MSG_DATA_LEN];
};

#ifdef TX_THREAD
static void *txWorkerThread(void *arg)
{
    int msq_id = *(int*)arg;
    while (wificond_running){
        message_t msg;
        int err;
        nl_handle_t *nl_handle;
        uint8_t *data = NULL;
        size_t length = 0;

        err = msgrcv(msq_id, &msg, sizeof(message_t)-sizeof(long), MSG_TYPE_SOMEIP, 0);
        if(err == -1){
            usleep(2000);
            continue;
        }
        nl_handle = msg.nl_handle;
        data = msg.data;
        length = msg.data_size;
		//printf("txWorkerThread\n");
		//hexdump(data, length);
		SendMsgUsingNL80211(nl_handle, data, length);

        nl_handle = NULL;
        data = NULL;
        length = 0;
        //usleep(2000);
    }
	pthread_exit(0);
	return NULL;
}

static void sendMsgtoTxThread(nl_handle_t *nl_handle, uint8_t *payload, int32_t payloadLength)
{
    message_t msg = {0};
    int err;
    msg.type = MSG_TYPE_SOMEIP;
    msg.nl_handle = nl_handle;
    memcpy(msg.data, payload, payloadLength);
    msg.data_size = payloadLength;
	//printf("sendMsgtoTxThread\n");
	//hexdump(&msg, sizeof(msg));
    err = msgsnd(msgTxQid, &msg, sizeof(message_t)-sizeof(long), 0);
}

static int createTxThread(void)
{
	key_t msg_key = -1;
	int err = 0;
	msg_key = ftok("/vendor/wifi/txmsg/", 'b');
	if(msg_key<0){
		return false;
	}
	msgTxQid = msgget(msg_key, IPC_CREAT|0666);
	if(msgTxQid<0){
		return false;
	}

	err = pthread_create(&msgTxpid, NULL, txWorkerThread, &msgTxQid);
	if (err){
		return false;
	}
	ALOGI("createTxThread done\n");
	return true;
}

#endif

#ifdef RX_THREAD
static void *rxWorkerThread(void *arg)
{
    int msq_id = *(int*)arg;
    while (wificond_running){
        message_t msg;
        int err;
        nl_handle_t *nl_handle;
        uint8_t *data = NULL;
        size_t length = 0;

        err = msgrcv(msq_id, &msg, sizeof(message_t)-sizeof(long), MSG_TYPE_SOMEIP, 0);
        if(err == -1){
            usleep(2000);
            continue;
        }
		//printf("rxWorkerThread\n");
        nl_handle = msg.nl_handle;
        data = msg.data;
        length = msg.data_size;
		//hexdump(data, length);
		if (nl_handle == &sync_netlink){
			ALOGD("rxWorkerThread ReportNl80211EventInd length %d",length);
			ReportNl80211EventInd(AF_NETLINK, nl_handle->nlstate.client_pid,data,length);
		}else if (nl_handle == &async_netlink){
			ALOGD("rxWorkerThread ReportNl80211SubscribeInd length %d",length);
			ReportNl80211SubscribeInd(AF_NETLINK, nl_handle->nlstate.client_pid,data,length);
		}

        nl_handle = NULL;
        data = NULL;
        length = 0;
        //usleep(2000);
    }
	pthread_exit(0);
	return NULL;

}

static void sendMsgtoRxThread(nl_handle_t *nl_handle, uint8_t *payload, int32_t payloadLength)
{
    message_t msg = {0};
    int err;
    msg.type = MSG_TYPE_SOMEIP;
    msg.nl_handle = nl_handle;
	if (payloadLength > MAX_MSG_DATA_LEN){
		ALOGE("sendMsgtoRxThread failed, payloadLength(0x%x) is too big", payloadLength);
		return;
	}
    memcpy(msg.data, payload, payloadLength);
    msg.data_size = payloadLength;

    err = msgsnd(msgRxQid, &msg, sizeof(message_t)-sizeof(long), 0);
}

static int createRxThread(void)
{
	key_t msg_key = -1;
	int err = 0;
	msg_key = ftok("/vendor/wifi/rxmsg/", 'b');
	if(msg_key<0){
		return false;
	}
	msgRxQid = msgget(msg_key, IPC_CREAT|0666);
	if(msgRxQid<0){
		return false;
	}

	err = pthread_create(&msgRxpid, NULL, rxWorkerThread, &msgRxQid);
	if (err){
		return false;
	}
	ALOGI("createRxThread Done");
	return true;
}

#endif

static pthread_t eventThread = 0;
static bool eventThreadcreated = false;
static pthread_t testThread = 0;

static void *Nl80211EventLoop(void *arg)
{
    nl_handle_t *nl_handle = (nl_handle_t *)arg;
	ALOGD("create Nl80211EventLoop");
	eventThreadcreated = true;
	while (wificond_running){
		nl_recvmsgs(nl_handle->nlstate.nl_sock, nl_handle->nlstate.s_cb);
		//usleep(2000);
	}
	pthread_exit(0);
	return NULL;
}

static int createNl80211EventLoopThread(void)
{
	return pthread_create(&eventThread, NULL, Nl80211EventLoop, &async_netlink);
}


int someip_wificond_create_socket(int32_t nlFamily, int32_t clientNlPid, const char *clientName, bool socketType)
{
	unsigned int client_id;
	ALOGD("someip_wificond_create_socket nlFamily %d, clientNlPid 0x%x, clientName %s, socketType %d", 
		     nlFamily, clientNlPid, clientName, socketType);
	if (!strcmp(clientName, "Wificond") && (nlFamily == AF_NETLINK)){
		if (!socketType){
			if (!sync_netlink.nlstate.nlInitialized){
				memset(&sync_netlink, 0, sizeof(sync_netlink));
				sync_netlink.nlstate.client_pid = ((uint32_t)getpid() & 0x3FFFFFU) | (WIFICOND_SYNC_SOCK_PORT << 22);
				nl80211_init(&sync_netlink.nlstate);
				client_id = nl_socket_get_local_port(sync_netlink.nlstate.nl_sock);
				ALOGD("someip_wificond_create_socket sync_netlink.client_pid 0x%x", client_id);
				return client_id;
			}else{
				return sync_netlink.nlstate.client_pid;
			}
		}else{
			if (!async_netlink.nlstate.nlInitialized){
				memset(&async_netlink, 0, sizeof(async_netlink));
				async_netlink.nlstate.client_pid = ((uint32_t)getpid() & 0x3FFFFFU) | (WIFICOND_ASYNC_SOCK_PORT << 22);
				nl80211_init(&async_netlink.nlstate);
				client_id = nl_socket_get_local_port(async_netlink.nlstate.nl_sock);
				ALOGD("someip_wificond_create_socket async_netlink.client_pid 0x%x", client_id);
				return client_id;
			}else{
				return async_netlink.nlstate.client_pid;
			}
		}
	}
	return -1;
}

void someip_wificond_close_socket(int32_t nlFamily, int32_t interceptorNlPid)
{
	if (interceptorNlPid == sync_netlink.nlstate.client_pid)
		nl80211_cleanup(&sync_netlink.nlstate);
	else if(interceptorNlPid == async_netlink.nlstate.client_pid )
		nl80211_cleanup(&async_netlink.nlstate);
}

void someip_wificond_subscribe_group(int32_t nlFamily, int32_t interceptorNlPid, int32_t nlGroup)
{
	ALOGD("someip_wificond_subscribe_group nlFamily %d, interceptorNlPid 0x%x, nlGroup %d",
		     nlFamily, interceptorNlPid, nlGroup);
	static int i = 0;
	if ((nlFamily == AF_NETLINK) && (interceptorNlPid == sync_netlink.nlstate.client_pid)) {
		someip_add_nl80211_membership(sync_netlink.nlstate.nl_sock, nlGroup);
	}else if((nlFamily == AF_NETLINK) && (interceptorNlPid == async_netlink.nlstate.client_pid)) {
		someip_add_nl80211_membership(async_netlink.nlstate.nl_sock, nlGroup);
	}else{
		return;
	}
	i++;
	if ((i%3 == 0) && (!eventThreadcreated)){
		createNl80211EventLoopThread();
	}
	return;
}

void someip_wificond_unsubscribe_group(int32_t nlFamily, int32_t interceptorNlPid, int32_t nlGroup)
{
	if ((nlFamily == AF_NETLINK) && (interceptorNlPid == sync_netlink.nlstate.client_pid)) {
		someip_drop_nl80211_membership(sync_netlink.nlstate.nl_sock, nlGroup);
	}else if((nlFamily == AF_NETLINK) && (interceptorNlPid == async_netlink.nlstate.client_pid)) {
		someip_drop_nl80211_membership(async_netlink.nlstate.nl_sock, nlGroup);
	}
}

int someip_wificond_send_nl80211_cmd(int32_t nlFamily, int32_t interceptorNlPid, uint8_t *payload, int32_t payloadLength)
{
	ALOGD("someip_wificond_send_nl80211_cmd PID 0x%x",interceptorNlPid);
	if ((nlFamily == AF_NETLINK) && (interceptorNlPid == sync_netlink.nlstate.client_pid)) 
	{
#ifdef TX_THREAD
		sendMsgtoTxThread(&sync_netlink, payload, payloadLength);
#else
		SendMsgUsingNL80211(&sync_netlink, payload, payloadLength);
#endif
	}else if((nlFamily == AF_NETLINK) && (interceptorNlPid == async_netlink.nlstate.client_pid)) {
#ifdef TX_THREAD
		sendMsgtoTxThread(&async_netlink, payload, payloadLength);
#else
		SendMsgUsingNL80211(&async_netlink, payload, payloadLength);
#endif
	}
	return 0;
}

static void someip_nl_get_multicast_id(void)
{
	/* payload from linux*/
	/*uint8_t multicast_payload[32] = {0x20,0x00,0x00,0x00,0x10,0x00,0x00,0x00,
									 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
								     0x03,0x00,0x00,0x00,0x0c,0x00,0x02,0x00,
								 	 0x6e,0x6c,0x38,0x30,0x32,0x31,0x31,0x00};*/
	/* payload from android*/
	uint8_t multicast_payload[32] = {0x20,0x00,0x00,0x00,0x10,0x00,0x01,0x00,
									0x01,0x00,0x00,0x00,0xcf,0x53,0x00,0x00,
									0x03,0x01,0x00,0x00,0x0c,0x00,0x02,0x00,
									0x6e,0x6c,0x38,0x30,0x32,0x31,0x31,0x00};

	someip_wificond_send_nl80211_cmd(AF_NETLINK,sync_netlink.nlstate.client_pid, multicast_payload, 32);
}


static void *WifiCondInstanceTest(void *arg)
{

	sleep(2);
	ALOGD("WifiCondInstanceTest start\n");

	someip_wificond_create_socket(AF_NETLINK, 10567, "Wificond", 0);
	someip_wificond_create_socket(AF_NETLINK, 10568, "Wificond", 1);
	someip_nl_get_multicast_id();
	someip_wificond_subscribe_group(AF_NETLINK, async_netlink.nlstate.client_pid, 7);
	someip_wificond_subscribe_group(AF_NETLINK, async_netlink.nlstate.client_pid, 6);
	someip_wificond_subscribe_group(AF_NETLINK, async_netlink.nlstate.client_pid, 8);

	sleep(2);
	ALOGD("WifiCondInstanceTest check_wiphy_payload\n");

	uint8_t check_wiphy_payload[20] = {0x14,0x00,0x00,0x00,0x17,0x00,0x01,0x00,
									 0x01,0x00,0x00,0x00,0x8c,0x5c,0x00,0x00,
									 0x5f,0x01,0x00,0x00};

	someip_wificond_send_nl80211_cmd(AF_NETLINK,sync_netlink.nlstate.client_pid, check_wiphy_payload, 20);
	sleep(2);
	ALOGD("WifiCondInstanceTest get_wiphy_payload2\n");

	uint8_t get_wiphy_payload[40] = {0x28,0x00,0x00,0x00,0x17,0x00,0x01,0x03,
									 0x02,0x00,0x00,0x00,0x8c,0x5c,0x00,0x00,
									 0x01,0x01,0x00,0x00,0x08,0x00,0x03,0x00,
									 0x03,0x00,0x00,0x00,0x0a,0x00,0x04,0x00,
									 0x77,0x6c,0x61,0x6e,0x30,0x00,0x00,0x00};

	someip_wificond_send_nl80211_cmd(AF_NETLINK,sync_netlink.nlstate.client_pid, get_wiphy_payload, 40);
	sleep(2);
	ALOGD("WifiCondInstanceTest get_wiphy_payload3\n");
	uint8_t get_wiphy_payload2[28] = {0x1c,0x00,0x00,0x00,0x17,0x00,0x01,0x03, //0x21,0x00,0x01,0x03,
									 0x04,0x00,0x00,0x00,0x8c,0x5c,0x00,0x00,
									 0x01,0x01,0x00,0x00,0x08,0x00,0x03,0x00,
									 0x10,0x00,0x00,0x00};

	someip_wificond_send_nl80211_cmd(AF_NETLINK,sync_netlink.nlstate.client_pid, get_wiphy_payload2, 28);


	for (int i = 0; i< 3; i++){
	ALOGD("WifiCondInstanceTest scan test %d\n", i+1);
	sleep(2);
	ALOGD("WifiCondInstanceTest send scan\n");
	uint8_t scan_payload[68] = {0x44,0x00,0x00,0x00,0x17,0x00,0x05,0x00,
								0x03,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
								0x21,0x00,0x00,0x00,0x08,0x00,0x03,0x00,
								0x03,0x00,0x00,0x00,0x0c,0x00,0x2c,0x00,
								0x08,0x00,0x01,0x00,0x99,0x16,0x00,0x00,
								0x08,0x00,0x2d,0x00,0x04,0x00,0x01,0x00,
								0x08,0x00,0x9e,0x00,0x02,0x00,0x00,0x00,
								0x0a,0x00,0x06,0x00,0x00,0x03,0x7f,0x35,
								0x81,0x42,0x00,0x00};

	someip_wificond_send_nl80211_cmd(AF_NETLINK,sync_netlink.nlstate.client_pid, scan_payload, 52);
	sleep(2);
	ALOGD("WifiCondInstanceTest get scan\n");
	uint8_t get_scan_result[28] = { 0x1c,0x00,0x00,0x00,0x17,0x00,0x01,0x03,
									0x04,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
									0x20,0x00,0x00,0x00,0x08,0x00,0x03,0x00,
									0x03,0x00,0x00,0x00};

	someip_wificond_send_nl80211_cmd(AF_NETLINK,sync_netlink.nlstate.client_pid, get_scan_result, 28);
	}
	return NULL;
}


static void WifiCondInstanceInit()
{
#ifdef SOMEIP_ENUMRATION
	someip_wificond_create_socket(AF_NETLINK, 10567, "Wificond", 0);
	someip_wificond_create_socket(AF_NETLINK, 10568, "Wificond", 1);
	someip_nl_get_multicast_id();
	someip_wificond_subscribe_group(AF_NETLINK, async_netlink.nlstate.client_pid, 6);
	someip_wificond_subscribe_group(AF_NETLINK, async_netlink.nlstate.client_pid, 5);
	someip_wificond_subscribe_group(AF_NETLINK, async_netlink.nlstate.client_pid, 7);
#endif

#ifdef TX_THREAD
	createTxThread();
#endif

#ifdef RX_THREAD
	createRxThread();
#endif
	//createNl80211EventLoopThread();

	//pthread_create(&testThread, NULL, WifiCondInstanceTest, NULL);
}

void WifiCondInstanceDeinit()
{
#ifdef SOMEIP_ENUMRATION
	someip_wificond_close_socket(AF_NETLINK, sync_netlink.nlstate.client_pid);
	someip_wificond_close_socket(AF_NETLINK, async_netlink.nlstate.client_pid);
	someip_wificond_unsubscribe_group(AF_NETLINK, async_netlink.nlstate.client_pid, 6);
	someip_wificond_unsubscribe_group(AF_NETLINK, async_netlink.nlstate.client_pid, 5);
	someip_wificond_unsubscribe_group(AF_NETLINK, async_netlink.nlstate.client_pid, 7);
#endif
	wificond_running = false;
	if (msgTxpid)
		pthread_join(msgTxpid, NULL);
	if (msgRxpid)
		pthread_join(msgRxpid, NULL);
	if (eventThread)
		pthread_join(eventThread, NULL);
}

void on_exit(int signal)
{
    WifiCondSomeIPServerStop();
    WifiCondSomeIPServerDeinit();
    WifiCondInstanceDeinit();
    DeinitLog();
    property_exit();
    exit(0);
}


int main(int /*argc*/, char** argv) {
    signal(SIGPIPE, SIG_IGN);

    property_init();
    InitLogExt(APP_NAME, 10);
    signal(SIGINT, on_exit);

    ALOGI("WifiCond is booting up...");

    /* Wifi Hal interface class instance init */
    WifiCondInstanceInit();
    /* Wifi hal someip service init */
    if (!WifiCondSomeIPServerInit())
        goto fail;

    /* Start SomeIP Main Loop */
    WifiCondSomeIPServerStart();

    ALOGI("WifiCond is terminating...");

    WifiCondSomeIPServerStop();

fail:
    WifiCondSomeIPServerDeinit();

    WifiCondInstanceDeinit();

    DeinitLog();
    property_exit();

    return 0;
}

