# Spike 1 — UWP shell, embedded JVM, engine and native platform probe

Spike 1 contains the C++/WinRT application shell, `LocalState`/LAN logging, W^X and JNI host, Java JIT workload, headless engine smoke, synthetic disc-reader checks, and the isolated D3D11/gamepad probe.

**Verification:** `spike1-a500042` / package `0.1.39.0` passed the named JVM, W^X/C2, headless-engine, synthetic-reader and native API checks on physical Xbox Series S Dev Mode hardware. It did not verify commercial extraction, visible game rendering, audio, rumble or gameplay. See [the retained evidence](../docs/console/2026-12-29-autoloop-a500042/README.md) and the [current status](../docs/FINAL-REPORT.md).

## Source layout

```text
spike1/
  app.idl, App.cpp/.h, module.cpp, pch.h   C++/WinRT activation and app lifecycle
  AppxManifest.xml                        expandedResources + codeGeneration + LAN capability
  Logger.cpp/.h                           LocalState log, debug output and TCP 9001 sidecar
  JvmHost.cpp/.h                          W^X probe and JNI_CreateJavaVM bootstrap
  NativeProbe.cpp/.h                      isolated D3D11 and Windows.Gaming.Input probe
  java/spike/JitTest.java                 tier-4/C2 workload
  scripts/build-windows.ps1               pinned engine/Corretto build, pack and signing
  Assets/                                 original application icons only
```

JNI headers are **not** copied into the repository. The build uses `include/jni.h` and `include/win32/jni_md.h` from the hash-pinned Corretto `25.0.5.1.2` Windows x64 archive and packages Corretto's license/legal notices.

## Build

The workflow [`.github/workflows/spike1-build.yml`](../.github/workflows/spike1-build.yml) runs manually on `windows-latest` with MSVC and the Windows SDK. Configure the two signing secrets described in the [root README](../README.md#build-and-release-policy), then choose **Run workflow**. Leave `publish_release=false` for an artifact-only build.

For a local Windows build:

```powershell
$env:SCUWPP_PFX_PATH = "C:\path\to\replacement-signing.pfx"
$env:SCUWPP_PFX_PASSWORD = "<password>"
& spike1\scripts\build-windows.ps1 `
  -RepoRoot (Get-Location) `
  -OutDir "$PWD\spike1\build\layout" `
  -PackageBuild 1
```

Outputs:

- `spike1/build/SCUWPP-Spike1.msix`
- `spike1/build/SCUWPP-dev.cer` — public certificate generated from the PFX
- `spike1/build/layout/engine-build-info.txt`

The manifest publisher is `CN=SCUWPP Dev`. A replacement certificate must have that subject or the manifest must be changed deliberately. The old publicly committed signing identity must not be reused.

The build fetches the pinned upstream engine and Corretto archive, verifies hashes, applies the engine patches, scans Java JARs and the final layout for prohibited assets/natives, packs with `makeappx`, and signs with `signtool`.

## Deploy and collect results

Install the generated public CER and MSIX through Xbox Device Portal, then launch **SCUWPP Spike 1**. Dev Home's **Treat UWP apps as games by default** setting is required for the documented 5120 MB game-mode cap.

Collect these files from the package's `LocalState`:

- `scuwpp.log`
- `jit.log`
- `spike1-result.txt`
- `scuwpp-engine-result.txt`
- `scuwpp-disc-result.txt`
- `scuwpp-native-result.txt`
- `engine.log`

A LAN client can also connect to TCP 9001 for the log sidecar. User-supplied disc images belong only in `LocalState\isos`; no game content is included in Git or the MSIX.

`INPUT=CONNECTED` means only that a gamepad exists. D3D presentation and frame counts do not prove visible output. Later builds must collect new evidence before being labeled Xbox-verified.
