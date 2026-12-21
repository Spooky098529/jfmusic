# Cross-compiles jfmusic.exe (64-bit, Windows Vista+) and, with `make xp`,
# jfmusic-xp.exe (32-bit, Windows XP SP3+) on Linux with clang + lld-link, using
# the MSVC CRT and Windows SDK downloaded by xwin (see README).
#
# The CRT is linked statically (/MT) because Vista and 7 have no Universal CRT,
# and the PE is marked subsystem 6.00 (Vista). `make check` lists the imports so
# nothing newer than Vista sneaks in.
#
# Set WINSYSROOT to your xwin splat directory, on the command line or in a
# (git-ignored) config.mk:   WINSYSROOT = /path/to/xwin-sdk
# The XP build needs an x86 splat, in WINSYSROOT_X86.

-include config.mk
WINSYSROOT ?= xwin-sdk
WINSYSROOT_X86 ?= xwin-sdk-x86

SDKVER  = $(shell ls "$(WINSYSROOT)/Windows Kits/10/Include" 2>/dev/null | tail -n 1)
SDKINC  = $(WINSYSROOT)/Windows Kits/10/Include/$(SDKVER)

CC      = clang
CFLAGS  = --target=x86_64-pc-windows-msvc -Xmicrosoft-windows-sys-root $(WINSYSROOT) \
          -fms-runtime-lib=static -O2 -Wall -Wextra \
          -D_WIN32_WINNT=0x0600 -DWINVER=0x0600 -DUNICODE -D_UNICODE -D_CRT_SECURE_NO_WARNINGS
LDFLAGS = -fuse-ld=lld --target=x86_64-pc-windows-msvc -Xmicrosoft-windows-sys-root $(WINSYSROOT) \
          -fms-runtime-lib=static -Xlinker /subsystem:windows,6.00 -Wl,/opt:ref
LIBS    = -lwinhttp -lcomctl32 -luxtheme -luser32 -lgdi32 -lshell32 -lcrypt32 -lkernel32
RC      = llvm-rc

OBJS    = build/main.o build/api.o build/json.o build/settings.o build/player.o build/ma_impl.o build/app.res

jfmusic.exe: sdkcheck $(OBJS)
	$(CC) $(LDFLAGS) -o $@ $(OBJS) $(LIBS)

build/%.o: src/%.c src/jf.h src/ma_cfg.h | build
	$(CC) $(CFLAGS) -c -o $@ $<

# miniaudio is third-party; don't drown our warnings in its.
build/ma_impl.o: src/ma_impl.c src/ma_cfg.h vendor/miniaudio.h | build
	$(CC) $(CFLAGS) -w -c -o $@ $<

build/app.res: src/app.rc src/resource.h src/app.manifest src/app.ico | build
	$(RC) /nologo /I src /I "$(SDKINC)/um" /I "$(SDKINC)/shared" /FO $@ src/app.rc

# ---- 32-bit XP build ----
XPSDKVER  = $(shell ls "$(WINSYSROOT_X86)/Windows Kits/10/Include" 2>/dev/null | tail -n 1)
XPSDKINC  = $(WINSYSROOT_X86)/Windows Kits/10/Include/$(XPSDKVER)
XPTARGET  = --target=i686-pc-windows-msvc -Xmicrosoft-windows-sys-root $(WINSYSROOT_X86) \
            -fms-runtime-lib=static
XPCFLAGS  = $(XPTARGET) -O2 -Wall -Wextra \
            -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -DUNICODE -D_UNICODE -D_CRT_SECURE_NO_WARNINGS
XPLDFLAGS = -fuse-ld=lld $(XPTARGET) -Xlinker /subsystem:windows,5.01 -Wl,/opt:ref
XPOBJS    = $(patsubst build/%,build/xp/%,$(OBJS))

xp: jfmusic-xp.exe

jfmusic-xp.exe: sdkcheck-xp $(XPOBJS)
	$(CC) $(XPLDFLAGS) -o $@ $(XPOBJS) $(LIBS)

build/xp/%.o: src/%.c src/jf.h src/ma_cfg.h | build/xp
	$(CC) $(XPCFLAGS) -c -o $@ $<

build/xp/ma_impl.o: src/ma_impl.c src/ma_cfg.h vendor/miniaudio.h | build/xp
	$(CC) $(XPCFLAGS) -w -c -o $@ $<

build/xp/app.res: src/app.rc src/resource.h src/app-xp.manifest src/app.ico | build/xp
	$(RC) /nologo /D JF_XP /I src /I "$(XPSDKINC)/um" /I "$(XPSDKINC)/shared" /FO $@ src/app.rc

build build/xp:
	mkdir -p $@

sdkcheck-xp:
	@test -d "$(WINSYSROOT_X86)/VC" || { echo "WINSYSROOT_X86=$(WINSYSROOT_X86) is not an xwin splat (see README)"; exit 1; }

sdkcheck:
	@test -d "$(WINSYSROOT)/VC" || { echo "WINSYSROOT=$(WINSYSROOT) is not an xwin splat (see README)"; exit 1; }

check: jfmusic.exe
	llvm-readobj --coff-imports jfmusic.exe | grep -E 'Name:|Symbol:'

check-xp: jfmusic-xp.exe
	llvm-readobj --coff-imports jfmusic-xp.exe | grep -E 'Name:|Symbol:'

clean:
	rm -rf build jfmusic.exe jfmusic.pdb jfmusic-xp.exe jfmusic-xp.pdb

.PHONY: xp check check-xp clean sdkcheck sdkcheck-xp
