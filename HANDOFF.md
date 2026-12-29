# SCUWPP — Exhaustive Handoff

**Date:** 2026-12-29
**Project:** Port *Severed Chains* (Legend of Dragoon) to Xbox Series X|S Dev Mode (UWP x64)
**Status:** Spike 1 fully console-verified on physical Xbox Series S Dev Mode hardware, both manually with `0.1.28.0` and end to end through the Homedroid autoloop with `0.1.29.0`. Embedded Corretto 25, JNI, Java workload, and tier-4/C2 JIT all pass. Spike 2 is next.

## Current update — 2026-12-29

- Console-verified release: `spike1-22161db`, package `0.1.28.0`.
- Explicit packaged CRT preloads resolved the previous `jvm.dll` error 126.
- Hardware evidence: [scuwpp.log](spike1/docs/console/2026-12-29/scuwpp.log), [jit.log](spike1/docs/console/2026-12-29/jit.log), [spike1-result.txt](spike1/docs/console/2026-12-29/spike1-result.txt).
- Final markers: `jvm.dll loaded OK`, `JitTest.main returned cleanly`, tier-4 `spike.JitTest::hashLoop`, and `=== SCUWPP Spike 1 end: wx=PASS java=PASS ===`.
- Autoloop end-to-end verified with `spike1-ecae739`, package `0.1.29.0`: automatic release download, MSIX installation (`Code: 0`), app launch, and retrieval of all three logs into `/storage/emulated/0/XboxLogs/2026-12-29T00-59-34-223Z/`.
- Automated-run evidence: [scuwpp.log](docs/console/2026-12-29-autoloop/scuwpp.log), [jit.log](docs/console/2026-12-29-autoloop/jit.log), [spike1-result.txt](docs/console/2026-12-29-autoloop/spike1-result.txt). Autoloop PRs: Vibe-Brook-Public #48 and #49.
- Next engine step: Spike 2 (window layer, GL-on-D3D12, Xbox controller).

The earlier failure analysis and next-step sections below are preserved as history from 2026-12-28; they are not the current status.

---

## 1. Project Overview

**SCUWPP** = **S**evered **C**hains **U**WP **P**ort. A clean-room project to run the
*Severed Chains* engine (a disassembled/rewritten Java engine for The Legend of
Dragoon, NOT an emulator) on Xbox Series X|S Developer Mode.

- **Engine:** Java 25 + LWJGL (OpenGL) + OpenAL, runtime disc-image extraction
  from user-supplied ISOs/BINs
- **Port strategy:** In-process JNI host — a thin UWP C++/WinRT shell that embeds
  a Corretto 25 JVM via `JNI_CreateJavaVM`, then gradually replaces LWJGL's
  SDL/OpenGL/OpenAL backend with UWP-compatible equivalents
- **Target:** Xbox Series X|S Dev Mode (UWP, x64), Game Mode (5120 MB RAM cap)

### Repositories

| Repo | Purpose | Session access |
|------|---------|---------------|
| `BrookLP-hub/SCUWPP` | Main port code, CI build, releases | YES (preselected) |
| `BrookLP-hub/Vibe-Brook-Public` | Homedroid sc-console (Xbox deployment automation) | NO — needs to be added |

### Spike plan

| Spike | Goal | Status |
|-------|------|--------|
| **1** | UWP shell + log sidecar + W^X probe + embedded JVM | **Fully console-verified with `0.1.28.0`** |
| 2 | Window layer + Mesa GL-on-D3D12 + Xbox controller | Not started |
| 3 | OpenAL Soft audio via WASAPI | Not started |
| 4 | Integrate Severed Chains engine | Not started |

---

## 2. Console Test Results (physical Xbox Series S, 2026-12-28)

### PASSED on hardware

```
[app] wWinMain - Application::Start next          ← App activates, no watchdog kill
[mem] ullTotalPhys(MB) = 0x00001400 (5120)        ← Game Mode 5GB cap CONFIRMED
[mem] ullAvailPhys(MB) = 0x000013EC (5100)
[wx] VirtualAllocFromApp(RW) 4096 bytes
[wx] VirtualProtectFromApp RW -> EXEC
[wx] executed generated code, result=0x1337 (OK)  ← W^X flip WORKS
[wx] probe result: PASS                            ← JIT LEGALITY CONFIRMED
[fs] package root: S:\Program Files\WindowsApps\BrookLP-hub.SCUWPPSpike1_0.1.0.0_x64__khq91b3d51dba
[fs] localState: Q:\Users\UserMgr0\AppData\Local\Packages\BrookLP-hub.SCUWPPSpike1_khq91b3d51dba\LocalState
```

**Why the W^X pass matters:** `VirtualAllocFromApp(RW)` → write x64 code →
`VirtualProtectFromApp(EXEC)` → execute. This is the **exact pattern HotSpot C2
uses** for JIT compilation. The reference set (xbox-uwp-lab, Tiramisu docs)
explicitly flagged this as **untested on Series hardware**. It works. The single
biggest risk to the entire project is retired.

### FAILED: JVM load

```
[jvm] LoadPackagedLibrary(jre\bin\server\jvm.dll)
[jvm] LoadPackagedLibrary FAILED gle=126 line=87   ← ERROR_MOD_NOT_FOUND
=== SCUWPP Spike 1 end: wx=PASS java=FAIL ===
```

**Root cause analysis:** `jvm.dll` (Corretto 25, stock desktop build) imports:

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

Error 126 = either file-not-found or dependency-not-found. A diagnostic build
(`89ea590`) was created to distinguish these, but its CI run was interrupted by
the SCUWPP_PFX secret issue (now fixed in `dfe610b`).

### Possible paths forward for the JVM blocker

1. **Bundled CRT DLLs work at runtime** → minimal changes, proceed to Spike 2
   (the diagnostic build bundles CRT DLLs at package root + `jre/bin/server/`)
2. **CRT DLLs blocked even at runtime** → need to either:
   a. Patch `jvm.dll` imports (VCRUNTIME140.dll → VCRUNTIME140_APP.dll, stub POWRPROF/USER32)
   b. Build OpenJDK from source targeting UWP (complex)
   c. Use a pre-patched JVM if one exists
3. **File path issue** → simple fix, JVM loads, proceed

---

## 3. Build Pipeline

### Current: Native Windows CI (working)

- **Runner:** `windows-latest` (MSVC + Windows SDK preinstalled)
- **Workflow:** `.github/workflows/spike1-build.yml`
- **Build script:** `spike1/scripts/build-windows.ps1`
- **Flow:** javac → Corretto fetch → midlrt → cppwinrt → cl.exe /APPCONTAINER /MT → makeappx → signtool
- **CRT:** `/MT` static CRT (avoids VCLibs framework dependency on console)
- **Releases:** Each push creates `spike1-<shortsha>` (non-draft, autoloop-visible) + updates `spike1` (draft, manual downloads)

### Abandoned: Linux cross-build (uwp-crossbuild + Wine)

4 attempts failed. Root cause: Ubuntu 26.04 ships Wine 10.0 whose new-WoW64
setupapi cannot run the Windows SDK web installer (`sdksetup.exe /layout` dies
with `setupapi:do_file_copyW Unsupported style(s) 0x10`, exit 120). See
`EXPERIMENT_LOG.md` for full details.

### Key CI fixes applied (each from actual compiler/linker errors)

1. **Double CI runs** — dropped `pull_request` trigger, fixed concurrency group
2. **cppwinrt header name** — generates `scuwpp.App.g.h` (fully-qualified), not `App.g.h`
3. **NuGet cppwinrt version** — SDK 10.0.26100 headers want `2.0.250303.5`, not on NuGet; use SDK's own cppwinrt.exe
4. **`CreateFileW` → `CreateFile2`** — desktop-only API under `WINAPI_FAMILY_APP`
5. **`VirtualFreeFromApp` → `VirtualFree`** — "FromApp" variant doesn't exist
6. **`scuwpp.App.h` forwarding header** — generated `module.g.cpp` includes fully-qualified name
7. **SCUWPP_PFX secret** — graceful fallback when base64 is invalid

---

## 4. Homedroid Infrastructure

### What is Homedroid

An Android phone (Xiaomi 2107113SG, Android 14) acting as a home server:
- **IP:** 192.168.1.103 (local), Tailscale hostname `homedroid`, Cloudflare Tunnel
- **Dashboard:** port 8800, **SSH:** port 8022, **Web:** port 8080
- **Connector:** `connector_homedroid_c730` (Mistral session connector)

### sc-console service (port 8191)

Node.js server running on the Homedroid that automates Xbox deployment:
- **Xbox Pusher:** WDP client (Device Portal at `https://<xbox-ip>:11443`, Basic Auth + CSRF)
  - List apps, browse files, push files, install MSIX, launch/kill apps, read logs
- **Tiramisu Autoloop:** Watches `BrookLP-hub/Tiramisu` releases, auto-deploys MSIX builds
- **SCUWPP Autoloop (NEW):** Watches `BrookLP-hub/SCUWPP` releases, auto-deploys MSIX builds

### Homedroid connector tools (available in session)

| Tool | Purpose |
|------|---------|
| `get_status` | Phone battery, memory, storage, CPU, network |
| `list_deployments` | Git deployments with state, branch, commit |
| `list_services` | Supervisor services with state |
| `list_modules` | Installed modules/apps |
| `list_files` | Browse phone filesystem |
| `read_text_file` | Read text files (max 256KB) |
| `get_service_logs` | Read service logs |
| `redeploy` | Pull and rebuild a deployment |
| `restart_service` | Restart a service |
| `wake_on_lan` | WoL |
| `network_info` | Network interfaces, Tailscale, Tunnel |

### Current deployments on Homedroid

| ID | Name | Repo | Branch | Port | State |
|----|------|------|--------|------|-------|
| `hoerbuxh` | hoerbuxh | Vibe-Brook-Public | main | 8190 | running |
| `sc-console` | sc-console | Vibe-Brook-Public | main | 8191 | running |
| `sc-mcp` | sc-mcp | Vibe-Brook-Public | vibe/sc-mcp-sidecar-f94dc1 | 8193 | running |

---

## 5. SCUWPP Autoloop Integration (built, not yet deployed)

### What was created

A new `scuwpp-autoloop.js` module for the sc-console, independent from the
existing Tiramisu autoloop. The patch is saved at **`scuwpp-autoloop.patch`**
in this repo (533 lines).

### What it does

1. Watches `BrookLP-hub/SCUWPP` releases with `spike1-<shortsha>` tags
2. Downloads `SCUWPP-Spike1.msix` + `SCUWPP-dev.cer` from GitHub
3. Installs via Xbox Device Portal (reuses `xbox.js` WDP client)
4. Launches app (workload runs automatically, no game-server needed)
5. Waits 90s, kills app, pulls `scuwpp.log`/`jit.log`/`spike1-result.txt` from LocalState
6. Sends Telegram summary with W^X probe + JVM result

### API endpoints added to server.js

```
GET  /api/scuwpp/status     — autoloop state
POST /api/scuwpp/run        — trigger a deployment round
POST /api/scuwpp/settings   — change settings (enabled, repo, runSeconds, etc.)
```

### Configuration

- **Disabled by default** (`enabled=false`) — opt-in after Xbox creds configured
- **Auto-stops** after 3 consecutive failures
- **State file:** `scuwpp-autoloop.json` in the persist directory
- **Package family:** `BrookLP-hub.SCUWPPSpike1_khq91b3d51dba`

### Test results

77/77 tests pass (70 existing + 7 new in `test/scuwpp-autoloop.test.js`).

### How to apply the patch

```bash
# On any machine with access to Vibe-Brook-Public:
cd /path/to/Vibe-Brook-Public
git apply scuwpp-autoloop.patch   # from this repo
npm test                           # verify 77/77 pass
git push origin main
```

Then trigger a Homedroid redeploy of the `sc-console` deployment (via dashboard
or the `redeploy` connector tool with id `sc-console`).

### After redeploy: enable and trigger

```bash
# Enable the SCUWPP autoloop
curl -X POST http://<homedroid>:8191/api/scuwpp/settings \
  -H 'Content-Type: application/json' \
  -d '{"enabled": true}'

# Trigger a deployment round
curl -X POST http://<homedroid>:8191/api/scuwpp/run

# Check status
curl http://<homedroid>:8191/api/scuwpp/status
```

---

## 6. SCUWPP Repo — File Map

```
SCUWPP/
├── .github/workflows/spike1-build.yml    # CI: windows-latest, MSVC, versioned releases
├── spike1/
│   ├── App.cpp / App.h                   # C++/WinRT app shell, wWinMain → Application::Start
│   ├── scuwpp.App.h                      # Forwarding header (module.g.cpp expects this name)
│   ├── Logger.cpp / Logger.h             # Log sidecar: LocalState + ODS + TCP 9001
│   ├── JvmHost.cpp / JvmHost.h           # W^X probe + JNI_CreateJavaVM bootstrap + diagnostics
│   ├── module.cpp                        # cppwinrt factory aggregator
│   ├── app.idl                           # runtimeclass scuwpp.App
│   ├── AppxManifest.xml                  # expandedResources + codeGeneration + privateNetworkClientServer
│   ├── pch.h                             # Precompiled header
│   ├── jni/                              # JNI headers from Corretto 25
│   ├── java/spike/JitTest.java           # C2 workload (hashLoop → tier-4)
│   ├── scripts/build-windows.ps1         # Native MSVC build script
│   ├── Assets/                           # App icons
│   └── README.md                         # Deploy + test instructions
├── certs/
│   ├── SCUWPP-dev.cer                    # Public cert (commit intentionally)
│   └── SCUWPP-dev.pfx                    # Private cert (password: "dev", should move to secret)
├── EXPERIMENT_LOG.md                     # Full CI debugging history
├── PROGRESS_LOG.md                       # Summary for sharing with Gemini
├── scuwpp-autoloop.patch                 # Patch for Vibe-Brook-Public (533 lines)
└── HANDOFF.md                            # This file
```

---

## 7. Immediate Next Steps

### Step 1: Deploy the autoloop patch to Vibe-Brook-Public

The patch is at `scuwpp-autoloop.patch` in this repo. Apply it:

```bash
cd /path/to/Vibe-Brook-Public
git apply scuwpp-autoloop.patch
cd sc-console && npm test    # verify 77/77
git push origin main
```

### Step 2: Redeploy sc-console on Homedroid

Via the Homedroid dashboard or the connector tool:
```
redeploy({ id: "sc-console" })
```

### Step 3: Enable and trigger the SCUWPP autoloop

```bash
curl -X POST http://<homedroid>:8191/api/scuwpp/settings -d '{"enabled":true}'
curl -X POST http://<homedroid>:8191/api/scuwpp/run
```

### Step 4: Collect results

The autoloop will:
- Download the latest `spike1-*` release
- Install on Xbox
- Launch, wait 90s, pull logs
- Send Telegram summary

Logs are saved to `/storage/emulated/0/XboxLogs/<timestamp>/` on the Homedroid.
Read them via the connector's `read_text_file` or `list_files` tools.

### Step 5: Analyze and iterate on the JVM blocker

Based on the diagnostic log output, determine:
- Is `jvm.dll` found? (file existence checks)
- If found, which dependency fails? (CRT DLLs bundled at root + jre/bin/server/)
- If CRT DLLs are blocked: pursue import patching or OpenJDK UWP build

---

## 8. Constraints and License Notes

- **No game assets:** Never commit or bundle Legend of Dragoon ISOs/BINs/ROMs/extracted assets
- **License hygiene:** Do NOT copy code from `veroxsity/JavaUWP` (custom license:
  private personal/educational/research use only, no public forks/mirrors/redistribution)
- **Upstream clean:** Do NOT file issues/PRs against `Legend-of-Dragoon-Modding/Severed-Chains`
  (their README states "AI was not used to create this project")
- **Honest verification:** Always label results as (1) inspected, (2) CI-built,
  (3) console-verified. Compilation ≠ console verification.
- **PFX in repo:** `certs/SCUWPP-dev.pfx` (password: "dev") is committed. It's a
  throwaway self-signed cert but should move to the `SCUWPP_PFX` Actions secret.
  To set it: `base64 -w0 certs/SCUWPP-dev.pfx` and paste as the secret value.

---

## 9. Key Reference Material

- **uwp-crossbuild:** https://github.com/gianlucamazza/uwp-crossbuild (MIT)
  - README gotchas n°18/19/23: apiset rerouting, store CRT, KERNELBASE limits
  - `pullLogs` in xbox.js already mentions SCUWPP in comments
- **xbox-uwp-lab:** https://github.com/marcelofrau/xbox-uwp-lab (UWP dev mode docs)
- **SDL3-UWP:** https://github.com/XboxEmulationHub/SDL3-UWP (zlib)
- **openal-soft#1110:** Xbox UWP crash, fix in commit `c14554f`
- **Severed-Chains-Android:** https://github.com/dracinn/Severed-Chains-Android (architectural reference)

---

## 10. Session Requirements for Next Session

To continue this work, the new session needs:

1. **Both repos in the project context:**
   - `BrookLP-hub/SCUWPP` (local path: `/workspace/github__BrookLP-hub__SCUWPP`)
   - `BrookLP-hub/Vibe-Brook-Public` (for pushing the autoloop patch)

2. **Homedroid connector** (`connector_homedroid_c730`) — should auto-connect

3. **GitHub App installation** with access to both repos

4. **This handoff document** — read it first
