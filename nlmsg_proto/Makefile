LIBRARY=libqti_wifi_nlmsgInfo_proto.so.0

CUR_DIR = $(shell pwd)
SRC_DIR = $(CUR_DIR)/gen

CXXFLAGS += -c -std=c++17 -fPIC
CPPFLAGS += -Wall -Werror -Wno-unused-function -Wno-ignored-attributes
CPPFLAGS += -I$(SRC_DIR)
LDFLAGS += -lstdc++ -lprotobuf-lite
#LDFLAGS += -static #protobuf-lite is still not static library.
LDFLAGS += -shared -Wl,-soname,$(LIBRARY)

PBCCSRCS := $(wildcard $(SRC_DIR)/*.pb.cc)
PBCCOBJECTS := $(PBCCSRCS:.pb.cc=.o)

$(LIBRARY): $(PBCCOBJECTS)
	$(CC) $^ -o $@ $(LDFLAGS)

clean:
	rm -rf *.o *.so*

$(PBCCOBJECTS): %.o: %.pb.cc
	$(CXX) $< -o $@  $(CXXFLAGS) $(CPPFLAGS)
