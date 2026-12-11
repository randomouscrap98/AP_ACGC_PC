# Native Linux build: every problem we hit, and why (2026-10-14)

Covers the work in outer commits 80b81e6..275f776. Every compiler error and warning quoted below was
re-checked on 2026-10-14 in `~/linroot` (debian:12, i686-linux-gnu-gcc 12, glibc 2.36). Each workaround was
removed one at a time and real files recompiled; the recipe is at the end. Anything not checked is marked
**(not verified)**.

Index:

| # | Problem | Kind | Fix lives in |
|---|---------|------|--------------|
| 1 | Which glibc / how much to link statically | packaging | `Dockerfile.linux`, CMake |
| 2 | `_GNU_SOURCE` for `dladdr` / `dl_iterate_phdr` / `process_vm_readv` | compile error | `pc_linux_compat.h` |
| 3 | `errno` macro vs `OSContPad.errno` | compile error | `pc_linux_compat.h` |
| 4 | MSL `ctype.h` uses glibc's include guard | compile error | `pc_linux_compat.h` |
| 5 | `bcmp`/`bcopy` signatures | compile error | `pc_linux_compat.h` |
| 6 | C23 `fsqrt` vs libc64's `fsqrt` | compile error | `pc_linux_compat.h` |
| 7 | `_mem.h` vs glibc `noexcept` (C++) | compile error (latent) | `pc_linux_compat.h` |
| 8 | `FLT_MAX` redefined | warning | `pc_linux_compat.h` |
| 9 | `-Wformat-truncation` only on glibc | warning | CMake flag |
| 10 | AP client `.so` would use the game's `operator new` | runtime crash | `apclient/CMakeLists.txt` |
| 11 | Main arena only 16-byte aligned | boot crash | `pc_os.c` `OSInit` |
| 12 | Game clock wraps every 455 s | runtime bug | `pc_os.c` `osGetTime` |
| 13 | 64-bit struct members 4-aligned, so saves are incompatible | save crash | `types.h`, `dolphin/types.h` |
| 14 | Crash handler was Windows-only (SEH) | port work | `pc_crash.c` |
| 15 | Window icon / Wayland app id | port work | `pc_window_icon.c`, `pc_main.c`, script |
| 16 | Sandbox: no podman, no GLX, input, resets | Claude tooling | `ignore/` scripts, tooling.md |

Items 11-13 also have short entries in [`port_bugs.md`](../../docs/port_bugs.md). Item 12's possible link to the "flying actors" report is in
[`linux_flying_actors.md`](20261014_linux-flying-actors.md) (it was ruled out).

---

## Background: why Linux broke things Windows didn't

The Windows build uses mingw-w64. Its C headers (msvcrt/UCRT flavoured) happen not to clash with the decomp's headers,
and the MS ABI happens to lay out structs like the GameCube's PowerPC ABI does. The decomp's own headers
(`include/`, MSL_C, libultra, libc64) were written for MWCC and only patched for PC as far as mingw needed. glibc has
more extensions, different include guards and C23 additions, and the i386 SysV ABI differs from both the MS and PPC
ABIs. Almost every issue below comes from one of those three differences.

The rule was no decomp (`src/`, `include/`) edits. So every header clash is solved in one force-included header,
`pc/include/pc_linux_compat.h`, added only for the Linux target with `-include` (`pc/CMakeLists.txt`). It includes the
glibc headers first, sometimes with a temporary rename, so that the decomp's later declarations either match, are
skipped, or no longer collide. The only decomp change is #13, which the save layout made unavoidable.

---

## 1. Toolchain and packaging decisions

- **Debian 12 base, glibc 2.36 floor.** glibc can't be linked statically here: SDL `dlopen`s X11, Wayland, GL and
  the audio libraries at runtime, and those need the system's dynamic glibc. A binary only runs on a glibc at least as
  new as the one it was built against, so the build image sets the floor. Debian 12 gives 2.36 (Ubuntu 24.04,
  Fedora 37+). Checked: the newest symbol versions in the exe + `.so` are `GLIBC_2.35` and `GLIBC_2.36`.
- **32-bit (i686).** The game casts pointers to `u32` all over (JSystem), so a 64-bit build is not an option.
  Players need 32-bit GL/X11/audio libraries, which is why `docs/setup_en.md` lists the packages per distro.
  You can't mix 32- and 64-bit libraries in one process.
- **Static SDL2 2.30.10 and OpenSSL 3.5.8, built from source in the image.** That means no dependency on the
  player's SDL/OpenSSL versions. SDL still `dlopen`s its backends, so the image installs the i386 `-dev` packages
  only so SDL's configure turns those backends on; nothing from them is linked. OpenSSL is pinned to 3.5 LTS because
  websocketpp/asio aren't verified against OpenSSL 4. Its tarball is sha256-checked.
- **CMake had no branch for a static-only SDL.** Added `elseif(TARGET SDL2::SDL2-static)`.
- **No `libGL` link.** glad loads every GL function through `SDL_GL_GetProcAddress`, so linking `OpenGL::GL` was
  dead weight. It also tied the exe to libGL instead of letting SDL pick GLX or EGL.
- **`-static-libgcc -static-libstdc++`** on both the exe and the `.so`, so no dependency on the player's
  libstdc++ version. Checked: `NEEDED` lists only `libap_client.so`, `libm`, `libc` and `ld-linux`.
- **`RUNPATH $ORIGIN`.** The exe finds `libap_client.so` next to itself, never the absolute build path
  (`BUILD_WITH_INSTALL_RPATH`). Windows does this implicitly.
- **`PKG_CONFIG_LIBDIR` restricted to i386** (`build_linux.sh`), so a 64-bit `.pc` file from the build machine
  can never be picked up.
- **zlib from Debian's `libz.a:i386`**, linked statically into the `.so` (`ZLIB_USE_STATIC_LIBS`). That archive is
  not PIC; see #10 for why it still links cleanly.

## 2. `_GNU_SOURCE`

`pc_main.c` uses `dladdr`/`Dl_info` to find the exe's folder. The Linux crash handler uses `dl_iterate_phdr`,
`process_vm_readv` and `gettid`. glibc only declares these with `_GNU_SOURCE`. g++ always defines it, but gcc
doesn't. Without it:

```
pc_main.c:420:9: error: unknown type name 'Dl_info'
pc_main.c:421:13: warning: implicit declaration of function 'dladdr'
pc_crash.c:169:10: warning: implicit declaration of function 'process_vm_readv'
pc_crash.c:190:26: error: invalid use of undefined type 'struct dl_phdr_info'
```

Defining it globally is what exposes the C23 `fsqrt` in #6, so the two are linked.

## 3. `errno`: struct member vs macro

libultra's `OSContPad`/`OSContStatus` have a member named `errno`. In glibc, `errno` is a macro,
`(*__errno_location ())`. The PC patch in `include/libultra/osContPad.h` does `#undef errno`, declares the structs,
then `#include <errno.h>` to "restore" the macro.

The restore is the problem. If nothing included `<errno.h>` before `osContPad.h`, that include is the first one, so
it defines the macro. Every later `pad->errno` in game code (`src/padmgr.c`) then becomes
`pad->(*__errno_location ())`:

```
padmgr.c:128:30: error: expected identifier before '(' token
```

Fix: the compat header includes `<errno.h>` first. Its include guard then makes the "restore" a no-op, so `errno`
stays undefined after `osContPad.h`. That matches mingw, where some earlier header already pulled `errno.h` in.

Side effect: PC code that needs the real errno after `osContPad.h` has to write `*__errno_location()`.
`pc_crash.c` does, with a comment.

## 4. MSL `ctype.h` includes nothing

`include/MSL_C/ctype.h` guards itself with `#ifndef _CTYPE_H`, the same guard glibc uses. On PC it does
`#define _CTYPE_H` and then `#include <ctype.h>` to get the system one. glibc's `ctype.h` sees `_CTYPE_H` already
defined and expands to nothing, so nothing from ctype is declared. mingw's guard is `_INC_CTYPE`, so mingw never
hit this.

```
JKRFileLoader.cpp:127:27: error: '_tolower' was not declared in this scope
```

Fix: include glibc's `<ctype.h>` first. MSL's header is then also guarded out, but everything is already declared.

## 5. `bcmp` / `bcopy` signatures

`include/libultra/libultra.h` declares the N64 versions: `int bcmp(void*, void*, u32)` and
`void bcopy(void*, void*, size_t)`. glibc's `<strings.h>` declares them with `const` pointers. Also, `u32` is
`unsigned long` and `size_t` is `unsigned int` on i386, which are different types in C. mingw has no `bcmp`/`bcopy`,
hence the PC definitions in `pc_stubs.c` / `pc_misc.c`.

```
libultra.h:25:5: error: conflicting types for 'bcmp'; have 'int(void *, void *, u32)'
libultra.h:26:6: error: conflicting types for 'bcopy'; have 'void(void *, void *, size_t)'
```

Fix: include `<strings.h>` with `bcmp`/`bcopy` temporarily `#define`d to `pc_glibc_*`. glibc's declarations get
harmless names, and the only `bcmp`/`bcopy` the compiler sees are libultra's. At link time, the definitions in
`pc_stubs.c` / `pc_misc.c` take precedence over glibc's (an exe symbol wins over a shared-library one); they do the
same thing.

## 6. `fsqrt`: C23 narrowing function vs libc64

C23 added "narrowing" math functions; `fsqrt(double)` returns a `float`. glibc 2.36 declares them when `_GNU_SOURCE`
is on (#2). The decomp's `include/libc64/math64.h` declares its own `f32 fsqrt(f32)`. Checked with a two-line file:
no error without `_GNU_SOURCE`, conflict with it.

```
math64.h:31:5: error: conflicting types for 'fsqrt'; have 'f32(f32)' {aka 'float(float)'}
```

Fix: same rename trick around `<math.h>`.

## 7. `_mem.h` vs glibc's `noexcept` (C++ only, currently latent)

`include/_mem.h` declares `memcpy`/`memset`/`memcmp` without an exception spec. In C++, glibc declares them
`noexcept`. GCC rejects a later declaration that adds `noexcept` to an earlier one:

```
string.h:43:14: error: declaration of 'void* memcpy(void*, const void*, size_t) noexcept' has a different exception specifier
```

This only happens when `_mem.h` comes first (reproduced with a minimal file). The other order (glibc first, then
`_mem.h`) compiles, because GCC lets a later redeclaration drop the exception spec of a system-header function.
The compat header therefore includes `<string.h>` first.

Correction found while writing this: in the current tree the line is redundant. All 9 C++ files that include
`_mem.h` compile without it, because in C++ the `<math.h>` include just above pulls in `<string.h>` through
libstdc++ (it appears at line ~108 of every `.d` file, well before `_mem.h`). It's still the right thing to keep,
because it doesn't depend on that libstdc++ detail.

## 8. `FLT_MAX` redefined (warning)

On Linux, `SDL_stdinc.h` includes `<float.h>`; on mingw it doesn't. `include/sys_math.h` then defines `FLT_MAX`
itself (`3.4028235e+38f`, a different token sequence from gcc's `__FLT_MAX__`):

```
sys_math.h:31: warning: "FLT_MAX" redefined
```

Same value, but the build must be warning-free. Fix: include `<float.h>` up front and `#undef FLT_MAX`, so
`sys_math.h`'s definition stands everywhere (as on mingw).

## 9. `-Wformat-truncation` only on Linux

GCC's `-Wall` includes `-Wformat-truncation=1`, which flags `snprintf` calls that could truncate. Under glibc,
GCC treats `snprintf` as a builtin and analyses it. mingw's `stdio.h` makes `snprintf` an inline wrapper around
`__mingw_vsnprintf`, so GCC never analyses it. That's why Windows never warned (from reading mingw's `stdio.h`;
**not tested separately**). The warnings are about intentional truncation into fixed buffers, for example:

```
pc_dirs.c:41:30: warning: '/card_a' directive output may be truncated writing 7 bytes into a region of size between 1 and 1024
```

Today there are 2 (`pc_dirs.c`); the history log says 5 at the time. The user chose `-Wno-format-truncation` for
the Linux target only.

## 10. AP client `.so` would allocate from JKRHeap

This is the reason the AP client is a separate DLL at all: the game replaces the global `operator new` with JKRHeap,
which doesn't work before `main()`, and the client's C++ (apclientpp, asio, static constructors) allocates early.
On Windows the DLL simply has its own statically linked libstdc++, and PE imports are explicit, so nothing leaks.

ELF works differently. Every exported symbol is interposable, and the exe is searched first. Checked by relinking
the `.so` without the flags:

- `libap_client.so` exports its own static libstdc++'s `_Znwj` (operator new), `_ZdlPv` (delete), and so on.
- The exe's linker sees a shared library that references or defines `_Znwj`, so it exports the exe's definition,
  the game's JKRHeap one. Checked: the relinked exe has `T _Znwj` in its dynamic symbols; the real one has none.
- At runtime the loader binds the `.so`'s `new` calls to the exe's copy. That means AP client allocations land in
  JKRHeap, including from static constructors before JKRHeap exists.

Fix (`apclient/CMakeLists.txt`): `-Wl,--exclude-libs,ALL` makes every symbol that comes from a static archive
(libstdc++, libgcc, OpenSSL, zlib) local to the `.so`. `-Wl,-Bsymbolic` binds the `.so`'s own references to its own
definitions first. Together they give the same isolation as the Windows DLL.

Side benefit: without the flags, the link also warns `creating DT_TEXTREL in a shared object`, because Debian's
`libz.a` isn't PIC and its exported `deflate` would need runtime relocation in `.text`. With `--exclude-libs` the
symbol is local and resolved at link time; the real `.so` has no `TEXTREL`.

## 11. Boot crash: arena only 16-byte aligned

Symptom: segfault at boot in `JKRHeap::alloc` from `JFWSystem::init`, because `systemHeap` was NULL.

`OSInit` (`pc_os.c`) `malloc`s the 24 MB "main memory". glibc on i386 serves that from `mmap` and returns
page + 0x10. Checked: three 24 MB mallocs in a row all gave `...010`, which is 16 mod 32. mingw's malloc happened to
return a 32-aligned block.

Why 16 bytes matter: `JW_Init` sizes the system heap as the whole arena minus 0xD0. That only fits if
`JKRHeap::initArena`'s `OSRoundUp32B` rounding loses nothing, which is true on GameCube RAM because it's 32-aligned.
With a 16-aligned start the root heap comes out a few bytes short, `JKRExpHeap::create` returns NULL, and the first
allocation crashes.

Fix: allocate 31 extra bytes and round the pointer up to 32. The arena is never freed, so the raw pointer can be
dropped.

## 12. Game clock wraps every 455 s

`osGetTime` turned SDL's performance counter into GameCube timer ticks (40.5 MHz) as
`(now - start) * GC_TIMER_CLOCK / freq`, in u64. The multiply overflows once `d * 40.5e6 > 2^64`:

- Linux: SDL's counter is `clock_gettime` in ns (1 GHz), so it wraps after 2^64 / 40.5e6 / 1e9 = **455 s**.
- Windows: QueryPerformanceCounter is 10 MHz, so it wraps after **12.65 h**. It was only ever seen on Linux, but it
  was a latent Windows bug too.

At the wrap the elapsed time snaps from ~455 s back to ~0. Python check: the old formula says 455.0 s at 455 s and
0.5 s at 456 s. So the in-game clock jumps back ~7.6 min, and there's one frame with a bogus dt (clamped to 4).

Fix: `(d / freq) * clock + (d % freq) * clock / freq`. This is exact, and doesn't overflow for centuries. Checked
against big-int math from 0 s to 30 days. Probe runs found it was not the cause of the flying actors.

## 13. Save layout: 64-bit struct members 4-aligned

Symptom: a Windows save crashed the Linux build on load, before "who are you?".

Cause: the i386 SysV ABI aligns `long long` and `double` to 4 inside structs; the MS ABI and PPC align them to 8.
Checked with i686-linux-gnu-gcc: `struct { int; long long; }` has the member at offset 4 and size 12; with
`aligned(8)` it's offset 8, size 16. The game has `s64`/`f64` members, for example `Anmmem_c` loses 4 bytes of tail
padding (0x134 vs 0x138). As a result `Animal_c` is 0x96c vs 0x988 and `Save_t` is 0x24100 vs 0x242a0, so
everything after `animals` is shifted. Saves are raw `Save_t` dumps, so Windows and Linux saves were mutually
unreadable. They would also differ from GameCube layout.

Fix: `PC_ALIGN8` (`__attribute__((aligned(8)))`) on the `s64`/`u64`/`f64` typedefs in `include/dolphin/types.h` and
`include/types.h`, only when `TARGET_PC && __linux__`, so MWCC and mingw see no change. This is the one decomp
header edit. A typedef attribute only affects the game's own types, so system headers are untouched. The other
option, `-malign-double`, would change every `double`/`long long` in glibc and SDL structs too and break the ABI.

Verified: a mingw probe built with Linux struct rules printed the shifted sizes without the fix and the Windows
sizes with it; real i686 gcc with the fix gives the Windows sizes. The user loaded a Windows save on Linux.

Not yet checked: other places where raw structs cross the Linux/Windows boundary, for example any file other
than `Save_t` written as a struct dump (**not verified**).

## 14. Crash handler (`pc_crash.c`)

The handler was Windows SEH. It was split into shared report code (header, stack scan, game state, modules,
AP log) plus two OS-specific halves. The Linux half:

- `sigaction` for SIGSEGV/BUS/ILL/FPE/ABRT with `SA_SIGINFO | SA_ONSTACK`, plus a 64 KB `sigaltstack`. Without the
  alternate stack, a stack overflow would crash again inside the handler.
- Registers come from `ucontext_t.uc_mcontext.gregs` (`REG_EIP` etc.).
- Memory reads during the stack scan use `process_vm_readv` on our own pid. A bad address then returns an error
  instead of faulting. This replaces Windows' `ReadProcessMemory`.
- The module list comes from `dl_iterate_phdr` (span of `PT_LOAD` segments). The exe shows up with an empty name.
  The exe is PIE, so report offsets are vaddrs for `addr2line`.
- Output goes through `write()` on a raw fd, using `vsnprintf` with no float formats, to stay close to
  async-signal-safe. Then an SDL message box, then the default action is re-raised, so the exit status and core
  dump still happen.

The Windows report was checked unchanged in Wine; the Linux one was checked with `--crash-test`.

## 15. Window icon and Wayland

- On Windows the icon comes from the exe's resources. ELF has no resources, so `pc_window_icon.c` (Linux only)
  loads `icon.png` next to the exe with stb_image (vendored v2.30, pinned SHA, licence copied) and calls
  `SDL_SetWindowIcon`. That covers X11.
- Wayland ignores client-set icons; the compositor looks up a `.desktop` file whose name matches the app id. SDL2
  takes the app id from `SDL_VIDEO_X11_WMCLASS`, so `pc_main.c` sets it to `AnimalCrossingAP` (default would be the
  exe name). `install-desktop-entry.sh` writes `~/.local/share/applications/AnimalCrossingAP.desktop` with
  `StartupWMClass` to match, quoting paths so folders with spaces work. `--remove` deletes the file.
- Verified on Xvfb: `WM_CLASS` and a 128x128 `_NET_WM_ICON`. **Not verified:** a real Wayland compositor.

## 16. Testing troubles in Claude's sandbox

These don't affect players, but they cost time.

- **No podman**, so `Dockerfile.linux` can't run directly. At first `ignore/claude/scripts/linroot_setup.sh` pulled `debian:12-slim`
  from Docker Hub and a script replayed the Dockerfile's ARG/ENV/RUN lines in it. Since 2026-10-14 the user exports
  the real image to `ignore/linroot` instead (`export_rootfs.sh --linux`), and the script only adds test packages. apt needed
  `APT::Sandbox::User "root"`, because a user namespace can't switch to `_apt`. Risk: the replay is not the real
  podman build, which the user has to confirm.
- **`~/linroot` was wiped by sandbox resets** (now `ignore/linroot`, on the host). Once I wrongly told the user I couldn't build Linux; the rootfs had just
  been wiped. CLAUDE.local.md now says to recreate it (~5 min, no user step).
- **No GLX in the sandbox Xvfb** (no server DRI driver), so runs need `SDL_VIDEO_X11_FORCE_EGL=1` with llvmpipe.
  The real GLX path and real GPU drivers are untested.
- **Input:** `xdotool keydown/keyup` with ~0.25 s holds, because the game polls per frame. `windowfocus` moves focus
  off SDL's window, and `--window` uses XSendEvent, which SDL ignores.
- **Stopping:** `timeout` only kills the chroot wrapper, so the game must be killed by pid. A crashed game sits in
  its error box, and re-copying the binary fails with "Text file busy" until it's removed.
- **Build dir move** (`pc/build32` to `pc/build/windows32`): the old `CMakeCache.txt` had to be deleted by hand,
  because `--clean` runs configure first and configure fails on a moved cache.

---

## Still open / unverified (see archive/v3_plan.md)

- Real hardware: GPU drivers/GLX, Wayland icon, audio (pulse/alsa/pipewire), receiving AP items.
- The podman image itself (`build_podman.sh --linux`). The sandbox only replays its steps.
- `setup_en.md` package names for Arch/Fedora/Ubuntu 24.04 (only Debian's were checked).
- Flying actors ([`linux_flying_actors.md`](20261014_linux-flying-actors.md)).
- `pc/lib` licences not copied to `bin/licenses` (only stb's is, since the icon work).

## Reproducing the checks

Rootfs: `ignore/claude/scripts/export_rootfs.sh --linux` (host), then `ignore/claude/scripts/linroot_setup.sh`. Baseline build:
`CB_ROOT=$PWD/ignore/linroot CB_OUT=$HOME/ac_build_linux ./ignore/claude/scripts/chroot_build.sh /bin/sh -c 'cd /build && ./build_linux.sh'`.

Header clashes: for each block of `pc_linux_compat.h`, write a copy without it. Take `C_FLAGS`/`CXX_FLAGS`,
`C_DEFINES` and `C_INCLUDES` from `/out/CMakeFiles/ac_pc.dir/flags.make`, swap the `-include` for the copy, and
compile `src/padmgr.c` (errno, bcmp, fsqrt), `src/static/JSystem/JKernel/JKRFileLoader.cpp` (ctype),
`pc/src/pc_main.c` and `pc/src/pc_crash.c` with their `-Wall -Wextra ...` options (`_GNU_SOURCE`, `FLT_MAX`).
For `_mem.h`, use a minimal `.cpp` that includes `_mem.h` and then `<string.h>`.

`.so` binding: re-run `apclient/CMakeFiles/ap_client.dir/link.txt` without the two flags into another folder, relink
the exe against it (`CMakeFiles/ac_pc.dir/link.txt`), and run `nm -D` on both for `_Znwj`.

---
_Migrated from the legacy notes repository (research/linux_build.md; first committed 2026-11-19). Original content preserved; links and paths adapted to this records layout._
