DEBUG_FLAGS = -D__FINAL__=1
LOG_TYPE = -D__USE_PRINTF__
BUILD_TYPE = _final

ifeq ($(DEBUG),1)
  DEBUG_FLAGS = -D__FINAL__=0
  BUILD_TYPE = _debug
endif

TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
GH_SDK := $(GOLDHEN_SDK)
BUILD_DIR := $(CURDIR)/build
OUTPUT_DIR := $(CURDIR)/../../../output/resident
TARGET := $(OUTPUT_DIR)/vh_torrent_service$(BUILD_TYPE).prx
TARGET_ELF := $(OUTPUT_DIR)/vh_torrent_service$(BUILD_TYPE).elf
ENGINE := $(CURDIR)/../engine

COMMON := $(DEBUG_FLAGS) $(LOG_TYPE) --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -Wall -Wextra -D_GNU_SOURCE -D_BSD_SOURCE -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -I$(TOOLCHAIN)/include/c++/v1 -I$(GH_SDK)/include -I$(ENGINE)/include
CFLAGS := $(COMMON) -c
CXXFLAGS := $(COMMON) -std=c++17 -pthread -c
LIBS := -lSceLibcInternal -lGoldHEN_Hook -lkernel -lSceSysmodule -lc++ -lc++abi -lm -lc
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x -e _init --eh-frame-hdr -L$(TOOLCHAIN)/lib -L$(GH_SDK) $(LIBS)

CPP_SOURCES := $(ENGINE)/src/bencode.cpp $(ENGINE)/src/metainfo.cpp $(ENGINE)/src/peer_wire.cpp $(ENGINE)/src/piece_manager.cpp $(ENGINE)/src/session.cpp $(ENGINE)/src/tracker.cpp $(ENGINE)/src/shim.cpp worker.cpp
CPP_OBJECTS := $(patsubst $(CURDIR)/%.cpp,$(BUILD_DIR)/%.o,$(CPP_SOURCES))
C_OBJECT := $(BUILD_DIR)/main.o

.PHONY: all clean
all: $(TARGET)

$(BUILD_DIR)/main.o: main.c
	mkdir -p $(BUILD_DIR) $(OUTPUT_DIR)
	clang $(CFLAGS) -o $@ $<

$(BUILD_DIR)/%.o: $(CURDIR)/%.cpp
	mkdir -p $(dir $@)
	clang++ $(CXXFLAGS) -o $@ $<

$(BUILD_DIR)/../engine/src/%.o: $(ENGINE)/src/%.cpp
	mkdir -p $(dir $@)
	clang++ $(CXXFLAGS) -o $@ $<

$(TARGET): $(C_OBJECT) $(CPP_OBJECTS)
	mkdir -p $(OUTPUT_DIR)
	ld.lld $(GH_SDK)/build/crtprx.o $(C_OBJECT) $(CPP_OBJECTS) -o $(TARGET_ELF) $(LDFLAGS)
	$(TOOLCHAIN)/bin/linux/create-fself -in=$(TARGET_ELF) -out=$(TARGET).oelf --lib=$(TARGET) --paid 0x3800000000000011

clean:
	rm -rf $(BUILD_DIR) $(OUTPUT_DIR)
