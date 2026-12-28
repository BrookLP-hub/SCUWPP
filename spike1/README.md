# Spike 1 — UWP shell + log sidecar + embedded Corretto 25 JIT

**Status: code written and inspected, NOT built, NOT run on console.** Everything
below must be built on a Windows box with MSVC + Windows SDK 10.0.26100 and
verified on a physical Xbox Series S/X in Developer Mode. Nothing here has
passed any pass criterion yet.

## What this spike proves (or disproves), in isolation

1. A MSVC `/APPCONTAINER` UWP app with `expandedResources` + `codeGeneration`
   launches on Dev Mode, activates fast (no ~250 ms watchdog kill), and its
   logs are observable.
2. **W^X / JIT legality**: `VirtualAllocFromApp` (RW) → write x64 code →
   `VirtualProtectFromApp` (EXEC) → call it. This is the exact pattern HotSpot
   itself needs; if this probe fails on hardware, the whole plan stops here.
3. Corretto 25 `jvm.dll` loads via `LoadPackagedLibrary()` **from inside the
   MSIX**, `JNI_CreateJavaVM` succeeds in-process, and a Java workload runs.
4. The workload (`spike.JitTest`) forces **C2 (tier-4) JIT compilation** of a
   hot method — verified via `-Xlog:jit+compilation` into `LocalState\jit.log`,
   not just by "it didn't crash".
5. Java can write to `LocalState` from inside the AppContainer
   (`spike1-result.txt`), including the reported available memory/processors,
   which gives us the Game Mode memory measurement the reference set flags as
   an open question.

## Layout

```
spike1/
  Package.appxmanifest      expandedResources + codeGeneration + privateNetworkClientServer
  src/App.cpp                IFrameworkView shell; activation first, work after
  src/Logger.{h,cpp}         log sidecar: LocalState\scuwpp.log + ODS + TCP 9001
  src/JvmHost.{h,cpp}        W^X probe + JNI_CreateJavaVM bootstrap
  java/spike/JitTest.java    C2 workload (java.base only)
  scripts/build.cmd          cl /ZW /APPCONTAINER, link windowsapp.lib
  scripts/package.ps1        Corretto fetch -> jlink (java.base) -> makeappx -> sign
  scripts/deploy-xbox.ps1    Device Portal REST sideload
```

## Build (Windows box, x64 Native Tools prompt)

```powershell
cd spike1
powershell -ExecutionPolicy Bypass -File scripts\package.ps1
```

One command does everything: downloads Corretto 25 (JDK zip, not bundled in
this repo), compiles native + Java, `jlink`s a `java.base`-only runtime
(~50 MB — real `lod-game` needs many more modules, see Phase 4), generates the
placeholder logo set (exact sizes, or makeappx fails with APPX1619), packs and
signs `build\SCUWPP-Spike1.msix`.

## Deploy + test (console, manual)

1. One-time: install `build\SCUWPP-dev.cer` via Device Portal → Certificates;
   enable *Treat UWP apps as games by default* in Dev Home.
2. `powershell -File scripts\deploy-xbox.ps1 -XboxIp <ip> -XboxPort <port>`
3. Device Portal → Apps → **SCUWPP Spike 1** → launch.
4. Watch live: `telnet <ip> 9001` (the log sidecar listener).
5. Expect a blank screen for ~10–60 s (JVM boot + workload), then the app
   exits by itself.

## Pass criteria checklist

| # | Evidence | Where |
|---|---|---|
| 1 | App activated, no watchdog kill (works without debugger attached) | app runs visibly |
| 2 | Full boot trace | `LocalState\scuwpp.log` |
| 3 | `[wx] probe result: PASS` | `scuwpp.log` |
| 4 | `[jvm] JitTest.main returned cleanly` | `scuwpp.log` |
| 5 | tier-4/C2 entries for `hashLoop` | `LocalState\jit.log` |
| 6 | env dump incl. `maxMemory`/`availableProcessors` | `LocalState\spike1-result.txt` |

## What to send back after a console run

`scuwpp.log`, `jit.log`, `spike1-result.txt` (all three from `LocalState`), plus
whether the app exited on its own or hung. If nothing appears in LocalState,
run once with the debugger attached **and report that it was debugger-attached**
— behavior differs (see `scummvm-uwp/docs/DISCOVERIES.md` on the activation
watchdog).

## Known risks / notes

- `VirtualProtectFromApp(EXEC)` behavior on Series hardware is **explicitly
  untested in the whole reference set** — this spike's purpose.
- If the console kills the process during activation, suspect the watchdog
  first: `CoreApplication::Run` → `Run()` does the work only *after* activation.
- Corretto's `jvm.dll` depends on `msvcp140/vcruntime140` — packaged next to
  the exe; AppContainer cannot rely on machine-wide installs.
- The TCP-9001 listener needs no loopback exemption (inbound LAN is fine);
  an outbound-localhost case would need `CheckNetIsolation` (not used here).
- `codeGeneration` may be silently stronger/weaker on console than desktop —
  the W^X probe is deliberately the first thing the app logs after memory.
