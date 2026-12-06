TITLE       := VHstore
VERSION     := 0.10
TITLE_ID    := VHST00001
CONTENT_ID  := IV0000-VHST00001_00-VHSTORE000000001

TOOLCHAIN   := $(OO_PS4_TOOLCHAIN)
PKG         := $(TOOLCHAIN)/bin/linux
CC          := clang
LD          := ld.lld
CFLAGS      := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -c -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include
LDFLAGS     := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib -lc -lkernel -lc++ -lSceUserService -lSceVideoOut -lSceAudioOut -lScePad -lSceSysmodule -lSceFreeType -lSDL2 $(TOOLCHAIN)/lib/crt1.o

SRC         := src/main.c
OBJ         := build/main.o

all: $(CONTENT_ID).pkg

build:
	mkdir -p build sce_sys/about

$(OBJ): $(SRC) | build
	$(CC) $(CFLAGS) -o $@ $<

eboot.bin: $(OBJ)
	$(LD) $^ -o build/vhstore.elf $(LDFLAGS)
	$(PKG)/create-fself -in=build/vhstore.elf -out=build/vhstore.oelf --eboot eboot.bin --paid 0x3800000000000011

sce_sys/param.sfo: Makefile
	$(PKG)/PkgTool.Core sfo_new $@
	$(PKG)/PkgTool.Core sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(PKG)/PkgTool.Core sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(PKG)/PkgTool.Core sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(PKG)/PkgTool.Core sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(PKG)/PkgTool.Core sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(PKG)/PkgTool.Core sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(PKG)/PkgTool.Core sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

ASSETS := $(shell find assets -type f 2>/dev/null | sort)

pkg.gp4: eboot.bin sce_sys/param.sfo sce_sys/icon0.png sce_sys/about/right.sprx $(ASSETS)
	$(PKG)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "$^"

$(CONTENT_ID).pkg: pkg.gp4
	$(PKG)/PkgTool.Core pkg_build $< .

clean:
	rm -rf build eboot.bin pkg.gp4 sce_sys/param.sfo *.pkg

.PHONY: all clean