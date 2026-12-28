# Spike 1 — UWP shell + log sidecar + embedded Corretto 25 JIT

**Status: code written and inspected; build attempted only on GitHub Actions
CI (MSVC/windows-latest); NOT run on console.** Everything below must be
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

## Build — no Windows PC needed (GitHub Actions)

The maintainer has no Windows box: CI does the building. Push to any branch
touching `spike1/**` and `.github/workflows/spike1-build.yml` runs the whole
pipeline on `windows-latest` (MSVC + Windows SDK included), signs with the
committed dev cert (`certs/SCUWPP-dev.pfx`, password `dev`, subject
`CN=SCUWPP Dev` — matches the manifest `Publisher`), and attaches the MSIX to
a draft GitHub Release named **`spike1`**. Release assets are plain files, so
they can be downloaded straight from a phone browser or the Xbox's Edge.

(If you do have a Windows box: `powershell -ExecutionPolicy Bypass -File
scripts\package.ps1` from an x64 Native Tools prompt does the same thing.)

## Deploy + test — phone (or Xbox Edge) only, no PC

One-time console prep:
1. Dev Home → *User settings* → **Device Portal: enable** (note the shown IP
   and HTTPS port, e.g. `10.0.0.42:11443`).
2. Dev Home → Settings → **"Treat UWP apps as games by default" ON** (raises
   the RAM governor ceiling).
3. On the phone (same Wi-Fi), open the GitHub Release `spike1` and download
   `SCUWPP-dev.cer` and `SCUWPP-Spike1.msix`.

Then, in the phone browser:
1. Go to `https://<console-ip>:11443`, accept the TLS warning
   (the console uses a self-signed cert — on iPhone Safari use
   "visit website"; on Android Chrome, "proceed anyway").
2. **Certificates → Add** → upload `SCUWPP-dev.cer`.
3. **Apps → Upload** (or *Add/Install*) → pick `SCUWPP-Spike1.msix` → wait for
   install to finish → launch **SCUWPP Spike 1**.
4. Expect a blank screen ~10–60 s (JVM boot + workload), then the app exits
   by itself.

Getting the results back (same Device Portal in the phone browser):
- **File Explorer → LocalAppData → the SCUWPPSpike1 package → LocalState** →
  download `scuwpp.log`, `jit.log`, `spike1-result.txt`.
- Live log streaming on TCP 9001 is available if you happen to have any
  machine with `telnet`/`nc` on the LAN; the Device Portal file browser is
  the phone-only path.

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
