# Spike 1 — UWP shell + log sidecar + embedded Corretto 25 JIT

**Status: code written and inspected; compiles only via the Linux cross-build
(uwp-crossbuild + openappx) on GitHub Actions; NOT run on console.** Everything
below must be verified on a physical Xbox Series S/X in Developer Mode.
Nothing here has passed any pass criterion yet.

Cross-build pipeline: [uwp-crossbuild](https://github.com/gianlucamazza/uwp-crossbuild)
(clang-cl + Windows SDK under Wine — **console-verified toolchain**, its
hello-uwp example has run on a Series S) compiles the native app;
[openappx](https://github.com/gianlucamazza/openappx) packs and signs the MSIX.
No Windows machine exists anywhere in the loop.

## What this spike proves (or disproves), in isolation

1. A UWP app with `expandedResources` + `codeGeneration` launches on Dev Mode,
   activates fast (no ~250 ms watchdog kill), and its logs are observable.
2. **W^X / JIT legality**: `VirtualAllocFromApp` (RW) → write x64 code →
   `VirtualProtectFromApp` (EXEC) → call it. This is the exact pattern HotSpot
   itself needs; if this probe fails on hardware, the whole plan stops here.
3. Corretto 25 `jvm.dll` loads via `LoadPackagedLibrary()` **from inside the
   MSIX**, `JNI_CreateJavaVM` succeeds in-process, and a Java workload runs.
4. The workload (`spike.JitTest`) forces **C2 (tier-4) JIT compilation** of a
   hot method — verified via `-Xlog:jit+compilation` into `LocalState\jit.log`,
   not just by "it didn't crash".
5. Java can write to `LocalState` from inside the AppContainer
   (`spike1-result.txt`), including the reported available memory/processors —
   the Game Mode memory measurement the reference set flags as an open question.

## Layout

```
spike1/
  app.idl                 the one runtimeclass (scuwpp.App); -> scuwpp.winmd
  AppxManifest.xml        expandedResources + codeGeneration + privateNetworkClientServer
  pch.h, App.h/.cpp       XAML-less C++/WinRT app; wWinMain -> Application::Start;
                          work runs on a background thread AFTER activation
  module.cpp              cppwinrt factory aggregator (answers EntryPoint)
  Logger.h/.cpp           log sidecar: LocalState\scuwpp.log + ODS + TCP 9001
  JvmHost.h/.cpp          W^X probe + JNI_CreateJavaVM bootstrap
  jni/                    jni.h + jni_md.h (from the Corretto 25 Windows JDK,
                          GPLv2+CE; the DLLs stay Corretto's own)
  java/spike/JitTest.java C2 workload (java.base only)
  scripts/setup-toolchain.sh  wine + clang-cl + xwin + SDK tools + openappx
  scripts/build-linux.sh      javac -> native build -> layout -> openappx pack+sign
```

The package layout inside the MSIX:

```
SCUWPP.exe                compiled by clang-cl (/appcontainer, subsystem 6.02)
scuwpp.winmd              activation metadata for EntryPoint="scuwpp.App"
AppxManifest.xml, Assets/
app/spike/JitTest.class   compiled by any JDK 25; the .class is portable
jre/                      Corretto 25 Windows runtime (bin/ lib/ conf/ of the
                          JDK, minus jmods/include/src). Corretto bundles
                          msvcp140/vcruntime140 in bin/, which is exactly what
                          jvm.dll needs inside the AppContainer.
```

## Build — no Windows PC needed

CI does it: push to any branch touching `spike1/**` runs
`.github/workflows/spike1-build.yml` on `ubuntu-latest` — toolchain install
(wine, clang-cl/lld, xwin SDK splat, SDK tools under Wine, openappx), then
`build-linux.sh` (javac via Temurin 25, native cross-compile with an extra
`--link-arg ws2_32.lib` for the log listener, Corretto fetch, pack + sign with
the committed dev cert). The signed MSIX + `SCUWPP-dev.cer` land on:
- **build artifacts** (zipped) and
- **draft Release `spike1`** (plain files — download from a phone browser).

Locally on any Linux box with 32-bit support:
`scripts/setup-toolchain.sh && scripts/build-linux.sh <repo> <out>`.

## Deploy + test — phone only, no PC

One-time console prep:
1. Dev Home → *User settings* → **Device Portal: enable** (note IP + HTTPS port).
2. Dev Home → Settings → **"Treat UWP apps as games by default" ON**
   (raises the RAM governor ceiling).
3. On the phone (same Wi-Fi): open the GitHub Release `spike1`, download
   `SCUWPP-dev.cer` and `SCUWPP-Spike1.msix`.

Then, in the phone browser:
1. `https://<console-ip>:<port>` — accept the self-signed TLS warning.
2. **Certificates → Add** → `SCUWPP-dev.cer` (once; the committed cert means
   every CI build stays trusted).
3. **Apps → Upload** → `SCUWPP-Spike1.msix` → launch **SCUWPP Spike 1**.
4. Blank screen ~10–60 s (JVM boot + workload); the app stays open — close it
   with the Nexus button when `scuwpp.log` says the spike is done.

If you have any machine on the LAN with `openappx`/`curl`, the loop is
scriptable end-to-end from Linux:
`openappx deploy --device https://<ip>:<port> --user <name> --package SCUWPP-Spike1.msix`
(and `--install-cert certs/SCUWPP-dev.cer` for the one-time step).

Getting the results back:
- **Device Portal → File Explorer → LocalAppData → ...SCUWPPSpike1... →
  LocalState** → download `scuwpp.log`, `jit.log`, `spike1-result.txt`.
- Live log streaming: `telnet <ip> 9001` / `nc <ip> 9001` from any LAN machine.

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
whether the app stayed up. If nothing appears in LocalState, run once with the
debugger attached **and report that it was debugger-attached** — behavior
differs (activation-watchdog, see scummvm-uwp DISCOVERIES).

## Known risks / notes

- `VirtualProtectFromApp(EXEC)` behavior on Series hardware is **explicitly
  untested in the reference set** — this spike exists to answer that.
- The cross-toolchain is console-proven for its hello-uwp example (Xbox Series
  S, observed running), but this app (winsock listener, LoadPackagedLibrary of
  a JVM, W^X flips) is a new load for it. First CI-passing MSIX is still
  **(2) built on Linux CI, not console-verified**.
- Corretto's `jvm.dll` needs `msvcp140`/`vcruntime140` — bundled by Corretto in
  `bin/`, shipped inside the package.
- TCP-9001 is an inbound listener; no `CheckNetIsolation` loopback exemption
  needed (that is only for outbound-to-localhost).
