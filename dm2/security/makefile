MODULE_NAME = dm2sec
COMPILER = g++

PREFIX ?= /usr/local
BINDIR     := $(PREFIX)/bin
COMPLETIONS_DIR = /usr/share/bash-completion/completions

# C_PLUSのバージョン設定, PROTOBUF関連の設定
include ../common.mk

#DEBUGS = -g
CFLAGS    = -MMD -MP -Wall -O3 -Wextra -Winit-self -Wno-missing-field-initializers -Wno-unused-parameter -Wno-shift-count-overflow `pkg-config --cflags libpqxx`

LDFLAGS   = -L../proto/is/lib -L../proto/api/lib -L../proto/api/lib -L../commonLib/lib -L../secLib/lib -L../tupleLib/lib -L../csLib/lib $(PROTOBUF_LDFLAGS) 
INCLUDE   = -I../proto/api/include -I../proto/is/include -I./include -I../csLib/include -I../commonLib/include/dm2SocketInterface -I../secLib/include -I../tupleLib/include -I/usr/local/include $(PROTOBUF_CFLAGS)
LIBS      = -lprotobuf -lxerces-c -ldmclient -ltuple -ldm2proto_is -ldm2proto_api -ldm2SocketInterface -ldm2util -ldm2security -lcrypto -lssl -lz -lzstd -lgeos_c -llog4cxx -lpthread -lpqxx -lpq $(PROTOBUF_LIBS) 
TARGET    = ./bin/$(MODULE_NAME)
SRCDIR    = ./source

BIN_DIR = bin
OBJ_DIR = obj
ifeq "$(strip $(OBJ_DIR))" ""
  OBJ_DIR  = .
endif

ifeq "$(strip $(SRCDIR))" ""
  SRCDIR  = .
endif

COM_SRCS   = $(wildcard $(SRCDIR)/*.cpp)
NODE_SRCS = NodeMain.cpp
AA_SRCS = AAMain.cpp
EA_SRCS = EAMain.cpp

#OBJECTS   = $(addprefix $(OBJ_DIR)/, $(notdir $(SOURCES:.cpp=.o)))
COM_OBJS   = $(addprefix $(OBJ_DIR)/, $(notdir $(COM_SRCS:.cpp=.o)))
NODE_OBJS = $(addprefix $(OBJ_DIR)/, $(NODE_SRCS:.cpp=.o)) 
AA_OBJS = $(addprefix $(OBJ_DIR)/, $(AA_SRCS:.cpp=.o))
EA_OBJS = $(addprefix $(OBJ_DIR)/, $(EA_SRCS:.cpp=.o))
DEPENDS   = $(COM_OBJS:.o=.d) $(NODE_OBJS:.o=.d) 


.PHONY: all clean install uninstall bin

all: bin dm2sec_node dm2sec_AA dm2sec_EA

dm2sec_node: $(NODE_OBJS) $(COM_OBJS)
	$(COMPILER) $(CFLAGS) -o $(BIN_DIR)/$@ $^ $(LDFLAGS) $(LIBS)

dm2sec_AA: $(AA_OBJS) $(COM_OBJS)
	$(COMPILER) $(CFLAGS) -o $(BIN_DIR)/$@ $^ $(LDFLAGS) $(LIBS)

dm2sec_EA: $(EA_OBJS) $(COM_OBJS)
	$(COMPILER) $(CFLAGS) -o $(BIN_DIR)/$@ $^ $(LDFLAGS) $(LIBS)

$(OBJ_DIR)/%.o: source/%.cpp
	$(COMPILER) $(CFLAGS) $(INCLUDE) -o $@ -c $< 

$(OBJ_DIR)/NodeMain.o: source/Node/NodeMain.cpp 
	$(COMPILER) $(CFLAGS) $(INCLUDE) -o $@ -c $<

$(OBJ_DIR)/AAMain.o: source/AA/AAMain.cpp 
	$(COMPILER) $(CFLAGS) $(INCLUDE) -o $@ -c $<

$(OBJ_DIR)/EAMain.o: source/EA/EAMain.cpp 
	$(COMPILER) $(CFLAGS) $(INCLUDE) -o $@ -c $<

bin:
	install -d bin obj

install:
	install -d $(BINDIR)
	rm -f $(BINDIR)/$(MODULE_NAME)
	cp bin/$(MODULE_NAME) $(BINDIR)/
	@if [ "$(PREFIX)" = "/usr" ] || [ "$(PREFIX)" = "/usr/local" ]; then \
		cp completion/$(MODULE_NAME) $(COMPLETIONS_DIR)/; \
	fi

uninstall:
	rm -f $(BINDIR)/$(MODULE_NAME) /$(MODULE_NAME)
	@if [ "$(PREFIX)" = "/usr" ] || [ "$(PREFIX)" = "/usr/local" ]; then \
		rm -f $(COMPLETIONS_DIR)/$(MODULE_NAME); \
	fi

clean:
	-rm -f $(COM_OBJS) $(NODE_OBJS) $(DEPENDS) 

-include $(DEPENDS)
