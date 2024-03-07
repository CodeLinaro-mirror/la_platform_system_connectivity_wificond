CONFIG_INTERCEPTOR := n

LIBRARY=libqti_wifi_nlmsgInfo_message.so.0

CUR_DIR = $(shell pwd)
SRC_DIR = $(CUR_DIR)/src
INC_DIR = $(CUR_DIR)/include

CXXFLAGS += -c -std=c++17 -fPIC
CPPFLAGS += -Wall -Werror -Wno-unused-function -Wno-ignored-attributes
CPPFLAGS += -I$(INC_DIR) 
LDFLAGS += -lstdc++
LDFLAGS += -lqti_rpc_common_util -lqti_wifi_nlmsgInfo_proto
LDFLAGS += -shared -Wl,-soname,$(LIBRARY)

ifeq ($(CONFIG_INTERCEPTOR), y)
SRCS := \
    $(SRC_DIR)/netlink_msg_info.cpp
endif
CXXOBJECTS := $(SRCS:.cpp=.o)

$(LIBRARY): $(CXXOBJECTS)
	$(CC) $^ -o $@ $(LDFLAGS)

$(MESSAGEOBJECTS): %.o: %.cpp
	$(CXX) $< -o $@  $(CXXFLAGS) $(CPPFLAGS)

clean:
	rm -rf *.o *.so*