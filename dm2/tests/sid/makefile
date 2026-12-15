COMMON := ../../commonLib
LIB := $(COMMON)/lib/libdm2SocketInterface.so
HEADER := $(COMMON)/include/dm2SocketInterface

sid_change_test: sid_change_test.cpp $(HEADER)/StationIdChange.h $(LIB)
	$(CXX) -std=c++11 -Wall -Wextra -I$(HEADER) $< -L$(COMMON)/lib \
		-Wl,-rpath,'$$ORIGIN/../../commonLib/lib' -ldm2SocketInterface -llog4cxx -L../../secLib/lib -ldm2security -lssl -lcrypto -o $@
