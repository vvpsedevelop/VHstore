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
LIBS := -lSceLibcInternal -lGoldHEN_Hook -lSceNet -lSceNetCtl -lScePosix -lkernel -lkernel_sys -lSceSysmodule -lc++ -lc++abi -lm -lc
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x -e _init --eh-frame-hdr -L$(TOOLCHAIN)/lib -L$(GH_SDK) $(LIBS)

ENGINE_NAMES := bencode metainfo peer_wire piece_manager session tracker shim
ENGINE_OBJECTS := $(addprefix $(BUILD_DIR)/engine/,$(addsuffix .o,$(ENGINE_NAMES)))
CPP_OBJECTS := $(ENGINE_OBJECTS) $(BUILD_DIR)/worker.o
C_OBJECT := $(BUILD_DIR)/main.o

.PHONY: all clean
all: $(TARGET)

$(BUILD_DIR)/main.o: main.c
	mkdir -p $(BUILD_DIR) $(OUTPUT_DIR)
	clang $(CFLAGS) -o $@ $<

$(BUILD_DIR)/worker.o: worker.cpp
	mkdir -p $(BUILD_DIR)
	clang++ $(CXXFLAGS) -o $@ $<

$(BUILD_DIR)/engine/%.o: $(ENGINE)/src/%.cpp
	mkdir -p $(dir $@)
	clang++ $(CXXFLAGS) -o $@ $<

$(TARGET): $(C_OBJECT) $(CPP_OBJECTS)
	mkdir -p $(OUTPUT_DIR)
	ld.lld $(GH_SDK)/build/crtprx.o $(C_OBJECT) $(CPP_OBJECTS) -o $(TARGET_ELF) $(LDFLAGS)
	$(TOOLCHAIN)/bin/linux/create-fself -in=$(TARGET_ELF) -out=$(TARGET).oelf --lib=$(TARGET) --paid 0x3800000000000011

clean:
	rm -rf $(BUILD_DIR) $(OUTPUT_DIR)
