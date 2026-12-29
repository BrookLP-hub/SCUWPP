# SCUWPP — UWP shell, embedded JVM, engine and native platform spikes

## Current milestone: Spike 2 + Spike 3

- **Spike 2, physical-Xbox-verified:** release `spike1-24154df` / package
  `0.1.38.0` passed `SCUWPP-ENGINE-PASS` on a physical Series S with Corretto
  `25.0.5.1.2`. The real headless bootstrap loaded the built-in mods and used
  the no-op renderer. This makes no gameplay, desktop-GL, audio, or commercial
  disc-extraction claim. See [the console evidence](../docs/console/2026-12-29-autoloop-24154df/README.md).
- **Disc reader, Linux- and Xbox-verified for formats only:** six synthetic
  raw MODE1/MODE2, ISO, and CUE+BIN checks passed in both environments. User
  images in `LocalState\isos` are logged read-only; `userReaders=0` means no
  commercial image was present. Full extraction remains pending.
- **Spike 3, physical-Xbox input changes verified:** D3D presented 1363 frames;
  stick movement and a B-button transition were logged and `INPUT=PASS` was
  written. D3D `PASS` still does not prove that visual output was seen. The
  user may have pressed B (`0x00000008`), after which logging stopped before
  the 80-second probe's END marker; this is not claimed as a crash or a
  complete native-probe run.

After a Spike 3 console run, send `scuwpp.log`, `engine.log`, `jit.log`,
`spike1-result.txt`, `scuwpp-engine-result.txt`, `scuwpp-disc-result.txt`, and
`scuwpp-native-result.txt` from `LocalState`, plus a screenshot and whether
controller input changed the color. The expected runtime directories are
`LocalState\isos` (user-supplied ISO/BIN/CUE images only), `files`, `patches`,
`mods`, `saves`, and `lang`; no game assets are included in Git or the MSIX.

## Spike 1 — console-verified foundation

**Status: fully console-verified on a physical Xbox Series S in Dev Mode with
package `0.1.28.0` (release `spike1-22161db`).** All six pass criteria below
passed, including packaged CRT/`jvm.dll` loading, `JNI_CreateJavaVM`, the Java
workload, tier-4/C2 compilation, and Java writes to `LocalState`. The explicit
CRT preloads resolved the earlier error 126. Raw hardware evidence is preserved
under [docs/console/2026-12-29](docs/console/2026-12-29/).

Build pipeline: GitHub Actions `windows-latest` runner with MSVC (`cl.exe` /
`link.exe`) and the Windows SDK preinstalled. `midlrt` compiles the `.idl`,
`cppwinrt` generates the projection, `cl.exe /APPCONTAINER` builds the app,
`makeappx` packs and `signtool` signs. No Wine, no Linux cross-build, no
Windows PC needed.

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
  NativeProbe.h/.cpp      D3D11 SwapChainPanel + Xbox gamepad probe
  jni/                    jni.h + jni_md.h (from the Corretto 25 Windows JDK,
                          GPLv2+CE; the DLLs stay Corretto's own)
  java/spike/JitTest.java C2 workload (java.base only)
  scripts/build-windows.ps1  javac -> Corretto fetch -> midlrt -> cppwinrt ->
                             cl.exe /APPCONTAINER -> makeappx -> signtool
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
`.github/workflows/spike1-build.yml` on `windows-latest` — MSVC environment
(`ilammy/msvc-dev-cmd`), then `build-windows.ps1` (javac via Temurin 25,
Corretto fetch, `midlrt` + `cppwinrt` + `cl.exe /APPCONTAINER /MT`, `makeappx`
pack, `signtool` sign with the dev cert). CI passes `GITHUB_RUN_NUMBER` as
`PackageBuild`, producing package version `0.1.<run-number>.0` so each MSIX can
upgrade the previous console build instead of colliding with version
`0.1.0.0`. The signed MSIX + `SCUWPP-dev.cer` land on:
- **build artifacts** (zipped) and
- **draft Release `spike1`** (plain files — download from a phone browser).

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
   with the Nexus button when `scuwpp.log` says the spike is done. During an
   unattended 80-second native probe, do not press **B**: `GamepadButtons.B`
   may trigger Back/Suspend/Exit and prevent the final END marker. Stick and
   button changes are logged; a screenshot is still needed to verify visuals.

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

Console evidence from package `0.1.28.0`: **#1–#6 passed on physical hardware**.
See [scuwpp.log](docs/console/2026-12-29/scuwpp.log),
[jit.log](docs/console/2026-12-29/jit.log), and
[spike1-result.txt](docs/console/2026-12-29/spike1-result.txt). Later builds
must collect their own logs before being marked console-verified.

## What to send back after a console run

`scuwpp.log`, `jit.log`, `spike1-result.txt` (all three from `LocalState`), plus
whether the app stayed up. If nothing appears in LocalState, run once with the
debugger attached **and report that it was debugger-attached** — behavior
differs (activation-watchdog, see scummvm-uwp DISCOVERIES).

## Known risks / notes

- `VirtualProtectFromApp(EXEC)` and a complete HotSpot tier-4/C2 workload both
  passed on physical Series S hardware with package `0.1.28.0`.
- Built with native MSVC on `windows-latest` (not the uwp-crossbuild Linux
  toolchain). `/MT` static CRT avoids the `Microsoft.VCLibs` framework
  dependency on the console.
- Inspection of the released `jvm.dll` shows imports of `VCRUNTIME140.dll` and
  `VCRUNTIME140_1.dll`. The diagnostic explicitly preloads those packaged DLLs
  (and `msvcp140.dll`) and logs each relative/absolute load result.
- TCP-9001 is an inbound listener; no `CheckNetIsolation` loopback exemption
  needed (that is only for outbound-to-localhost).
