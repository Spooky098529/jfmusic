# jfmusic

A Jellyfin music player for Windows Vista and later (64-bit), with a 32-bit build for Windows XP SP3.

## Building

The exe is cross-compiled on Linux with clang, lld-link and llvm-rc against Microsoft's CRT
and Windows SDK, which you download with [xwin](https://github.com/Jake-Shadle/xwin).
Running xwin accepts Microsoft's license.

```sh
xwin --accept-license --arch x86_64 splat --use-winsysroot-style --preserve-ms-arch-notation --output xwin-sdk
make                          # or: make WINSYSROOT=/path/to/xwin-sdk
make check                    # list imports
```

You can put `WINSYSROOT = /path/to/xwin-sdk` in a `config.mk` (git-ignored) instead of
passing it each time. `make check` lists the exe's imports so you can confirm they all exist
on Vista.

For the 32-bit XP build (`jfmusic-xp.exe`), download the x86 SDK too:

```sh
xwin --accept-license --arch x86 splat --use-winsysroot-style --preserve-ms-arch-notation --output xwin-sdk-x86
make xp                       # or: make xp WINSYSROOT_X86=/path/to/xwin-sdk-x86
make check-xp                 # check that XP has everything it imports
```

That one needs a CPU with SSE2. For a Pentium III or Athlon XP, `make xp-sse` builds
`jfmusic-xp-sse.exe`, which only needs SSE.
