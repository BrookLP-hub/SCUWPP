# SCUWPP Progress Log — for Gemini

**Date:** 2026-12-29
**Project:** Porting *Severed Chains* (Legend of Dragoon) to Xbox Series X|S Dev Mode (UWP x64)
**Repo:** https://github.com/BrookLP-hub/SCUWPP (public fork, PR #1)
**Branch:** `vibe/spike1-uwp-jvm-04187f`

---

## TL;DR

**Spike 1 is built and partially console-verified.** The UWP shell launches on
physical Xbox Series S Dev Mode, the log sidecar works, and the **W^X/JIT probe
PASSED on hardware** — meaning HotSpot C2 JIT compilation is legally possible
inside the Xbox AppContainer. The remaining blocker is loading `jvm.dll`
(desktop CRT dependencies). A diagnostic build is in CI now to pinpoint the
exact failure.

---

## What is SCUWPP?

**S**evered **C**hains **U**WP **P**ort — a clean-room project to run the
*Severed Chains* engine (a disassembled/rewritten Java engine for The Legend of
Dragoon, NOT an emulator) on Xbox Series X|S Developer Mode.

The engine is Java 25 + LWJGL (OpenGL) + OpenAL, with runtime disc-image
extraction from user-supplied ISOs/BINs. The port strategy is an in-process JNI
host: a thin UWP C++/WinRT shell that embeds a Corretto 25 JVM via
`JNI_CreateJavaVM`, then gradually replaces LWJGL's SDL/OpenGL/OpenAL backend
with UWP-compatible equivalents (Mesa GL-on-D3D12, WASAPI audio, Xbox controller
input).

## Spike plan (isolation before integration)

| Spike | Goal | Status |
|-------|------|--------|
| **1** | UWP shell + log sidecar + W^X probe + embedded JVM | **Built, partially console-verified** |
| 2 | Window layer + Mesa GL-on-D3D12 + Xbox controller | Not started |
| 3 | OpenAL Soft audio via WASAPI | Not started |
| 4 | Integrate Severed Chains engine | Not started |

---

## Spike 1 results — console run #1 (physical Xbox Series S)

### What PASSED on hardware

```
15:49:53.074 [app] wWinMain - Application::Start next
15:49:53.328 === SCUWPP Spike 1 start ===
15:49:53.332 [mem] dwMemoryLoad(%) = 0x00000000 (0)
15:49:53.334 [mem] ullTotalPhys(MB) = 0x00001400 (5120)     ← Game Mode 5GB cap confirmed
15:49:53.336 [mem] ullAvailPhys(MB) = 0x000013EC (5100)
15:49:53.338 [wx] running code-generation / W^X probe
15:49:53.339 [wx] VirtualAllocFromApp(RW) 4096 bytes
15:49:53.343 [wx] page = 0x8F2C0000 (2402025472)
15:49:53.346 [wx] VirtualProtectFromApp RW -> EXEC
15:49:53.349 [wx] executed generated code, result=0x1337 (OK)   ← W^X flip WORKS
15:49:53.351 [wx] freed
15:49:53.353 [wx] probe result: PASS                              ← JIT LEGALITY CONFIRMED
15:49:53.356 [fs] package root: S:\Program Files\WindowsApps\BrookLP-hub.SCUWPPSpike1_...
15:49:53.358 [fs] localState: Q:\Users\UserMgr0\AppData\Local\Packages\...\LocalState
15:49:53.359 [jvm] LoadPackagedLibrary(jre\bin\server\jvm.dll)
15:49:53.361 [jvm] LoadPackagedLibrary FAILED gle=126 line=87     ← BLOCKER
15:49:53.363 === SCUWPP Spike 1 end: wx=PASS java=FAIL ===
```

### Why the W^X pass matters

`VirtualAllocFromApp(RW)` → write x64 code → `VirtualProtectFromApp(EXEC)` →
execute → result `0x1337`. This is the **exact pattern HotSpot C2 uses** for
JIT compilation. The reference set (xbox-uwp-lab, Tiramisu docs) explicitly
flagged this as **untested on Series hardware**. It works. The single biggest
risk to the entire project is retired.

### The blocker: `LoadPackagedLibrary` fails with error 126

`jvm.dll` (Corretto 25, stock desktop build) imports:

| Dependency | AppContainer status |
|---|---|
| `VCRUNTIME140.dll` | **Blocked** — desktop CRT, not on allowed list |
| `VCRUNTIME140_1.dll` | **Blocked** — desktop CRT |
| `POWRPROF.dll` | **Likely blocked** — power management |
| `USER32.dll` | **Likely restricted** |
| `KERNEL32.dll` | Raw import — needs apiset rerouting (uwp-crossbuild n°18) |
| `api-ms-win-crt-*.dll` | UCRT apisets — may be OK |
| `WS2_32.dll` | OK with `privateNetworkClientServer` |
| `ADVAPI32.dll`, `VERSION.dll`, `WINMM.dll` | Unknown |

Error 126 (ERROR_MOD_NOT_FOUND) means either the file path is wrong or a
dependency can't be resolved. The diagnostic build distinguishes these.

---

## Build pipeline journey

### Phase 1: Linux cross-build (abandoned after 4 attempts)

Tried `uwp-crossbuild` (clang-cl + Windows SDK under Wine) on `ubuntu-latest`:

1. **Windows runner first** → PS 5.1 `Expand-Archive` bug
2. **wine32:i386 + multiarch** → SDK installer routed to separate `~/.wine32` prefix, exit 120
3. **Wine 10 new-WoW64** (no wine32) → same exit 120, `setupapi:do_file_copyW Unsupported style(s) 0x10`
4. **Pin Wine 11.14 from WineHQ** → wrong key URL, then `wine-devel` package naming issue

**Root cause:** Ubuntu 26.04 ships Wine 10.0 whose new-WoW64 setupapi cannot
run the Windows SDK web installer (`sdksetup.exe /layout`). This is a Wine
limitation, not a project bug.

### Phase 2: Native Windows CI (current, working)

Switched to `runs-on: windows-latest` with MSVC + Windows SDK preinstalled.
Zero Wine. Six iterative fixes from actual CI errors:

1. **Double CI runs** — `push` + `pull_request` both triggered; concurrency
   group used `github.ref` (differs per event). Fixed: dropped PR trigger,
   grouped on `github.head_ref || github.ref_name`.
2. **cppwinrt "no App.g.h"** — was generating `scuwpp.App.g.h`
   (fully-qualified name). Fixed check + `#include`.
3. **NuGet cppwinrt version mismatch** — SDK 10.0.26100 headers want
   `2.0.250303.5`, not on NuGet (closest: `.1`). Use SDK's own cppwinrt.exe.
4. **`CreateFileW` not declared** — desktop-only → `CreateFile2`.
5. **`VirtualFreeFromApp` not declared** — doesn't exist → `VirtualFree`.
6. **`module.g.cpp` can't find `scuwpp.App.h`** — added forwarding header.

**Result:** CI green, MSIX (143 MB) + cert on draft Release `spike1`.

---

## Current state (as of this log)

- **CI:** Diagnostic build (`89ea590` + `dfe610b`) running — adds file
  existence checks, directory listing, dual load attempt (relative + absolute
  path), and bundles CRT DLLs at package root + `jre/bin/server/`.
- **Next console run will tell us:** whether the failure is file-not-found vs
  dependency-not-found, and whether bundled desktop CRT DLLs can load at
  runtime via `LoadPackagedLibrary` (different rules from static imports at
  process startup).

## Possible paths forward for the JVM blocker

1. **Bundled CRT DLLs work at runtime** → minimal changes needed, proceed to Spike 2
2. **CRT DLLs blocked even at runtime** → need to either:
   a. Patch `jvm.dll` imports (VCRUNTIME140.dll → VCRUNTIME140_APP.dll, stub POWRPROF/USER32)
   b. Build OpenJDK from source targeting UWP (complex)
   c. Use a pre-patched JVM if one exists
3. **File path issue** → simple fix, JVM loads, proceed

## Key facts established

- Xbox Dev Mode Game Mode RAM cap: **5120 MB** (confirmed via `GlobalMemoryStatusEx`)
- W^X / JIT: **works** (`VirtualProtectFromApp` RW→EXEC flip confirmed)
- App activation without debugger: **works** (no watchdog kill)
- Log sidecar (LocalState file + TCP 9001): **works**
- Package paths: `S:\Program Files\WindowsApps\...` (install), `Q:\Users\UserMgr0\...\LocalState` (writable)

## Constraints honored

- No game assets committed (no ISOs/BINs/ROMs)
- No code from `veroxsity/JavaUWP` (restrictive custom license) — clean-room only
- All work on personal fork, no upstream PRs/issues
- Honest verification labels: (1) inspected, (2) CI-built, (3) console-verified

---

*Generated by Vibe (Mistral AI async engineering agent). Raw logs and source at
https://github.com/BrookLP-hub/SCUWPP.*
