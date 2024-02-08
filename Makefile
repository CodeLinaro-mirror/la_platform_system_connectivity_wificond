# WiFi Cond SomeIP Service Configuration
CONFIG_DEBUG:=y

BINARY=wificond-someip-service

CUR_DIR = $(shell pwd)
WIFI_SERVICE_INC_AIDL_DIR = $(CUR_DIR)/aidl/include
SOMEIP_SERVER_SRC_DIR = $(CUR_DIR)/server/src
SOMEIP_SERVER_INC_DIR = $(CUR_DIR)/server/include
SOMEIP_SERVER_DEF_INC_DIR = $(CUR_DIR)/include

SOMEIP_SERVER_SRCS = \
    $(SOMEIP_SERVER_SRC_DIR)/wificond_message_handler.cpp \
    $(SOMEIP_SERVER_SRC_DIR)/wificond_event_callback.cpp \
    $(SOMEIP_SERVER_SRC_DIR)/wificond_someip_server.cpp 

WIFI_SERVICE_SRCS = \
        $(SOMEIP_SERVER_SRC_DIR)/wificond.cpp


CXXSRCS = $(SOMEIP_SERVER_SRCS) $(WIFI_SERVICE_SRCS)
CXXOBJECTS := $(CXXSRCS:.cpp=.o)

CXXFLAGS += -c -std=c++17 -fPIC
CPPFLAGS += -Wno-unused-function -Wno-ignored-attributes
ifeq ($(CONFIG_DEBUG), y)
CPPFLAGS += -DENABLE_DEBUG -DENABLE_LOG
endif
CPPFLAGS += -I$(SOMEIP_SERVER_INC_DIR)  -I$(SOMEIP_SERVER_DEF_INC_DIR) -I$(WIFI_SERVICE_INC_AIDL_DIR)
LDFLAGS += -lstdc++
LDFLAGS += -lbase -lutils -lcutils
LDFLAGS += -lqti_someip_util -lqti_rpc_common_util
LDFLAGS += -lqti-wifi-nlmsgInfo-message -lqti-net-nlinterceptor-message
LDFLAGS += -lnl-3 -lnl-genl-3 -lpthread
#-Wl,-Bstatic -lqti_rpc_common_util
#CPPFLAGS += -Wall -Werror

$(BINARY): $(CXXOBJECTS)
	$(CC) $^ -o $@ $(LDFLAGS)

clean:
	rm -rf *.o *.so

$(CXXOBJECTS): %.o: %.cpp
	$(CXX) $< -o $@  $(CXXFLAGS) $(CPPFLAGS)

