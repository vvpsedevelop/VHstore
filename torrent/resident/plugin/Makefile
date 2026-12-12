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
OUTPUT_DIR := $(CURDIR)/../../../../output/resident
TARGET := $(OUTPUT_DIR)/vh_torrent_service$(BUILD_TYPE).prx
TARGET_ELF := $(OUTPUT_DIR)/vh_torrent_service$(BUILD_TYPE).elf
SOURCE := main.c

LIBS := -lSceLibcInternal -lGoldHEN_Hook -lkernel -lSceSysmodule
CFLAGS := $(DEBUG_FLAGS) $(LOG_TYPE) --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -Wall -Wextra -O2 -c -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -I$(GH_SDK)/include
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x -e _init --eh-frame-hdr -L$(TOOLCHAIN)/lib -L$(GH_SDK) $(LIBS)

.PHONY: all clean
all: $(TARGET)

$(TARGET): $(SOURCE)
	mkdir -p $(OUTPUT_DIR) $(BUILD_DIR)
	clang $(CFLAGS) -o $(BUILD_DIR)/main.o $(SOURCE)
	ld.lld $(GH_SDK)/build/crtprx.o $(BUILD_DIR)/main.o -o $(TARGET_ELF) $(LDFLAGS)
	$(TOOLCHAIN)/bin/linux/create-fself -in=$(TARGET_ELF) -out=$(TARGET).oelf --lib=$(TARGET) --paid 0x3800000000000011

clean:
	rm -rf $(BUILD_DIR) $(OUTPUT_DIR)
