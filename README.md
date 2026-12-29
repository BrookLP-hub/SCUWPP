# SCUWPP

Severed Chains (Legend of Dragoon) on Xbox Series X|S Developer Mode — UWP x64 port.

Status: **the embedded JVM, real headless engine bootstrap, Java/LWJGL SDL smoke, and the real upstream `SdlPlatformManager`/`SdlWindow`/`GlApi` path are console-verified on a physical Xbox Series S. `spike4-850ef80` completed the real headless `GameEngine.start()`, real SDL platform/window/GL-api initialization, 120 upstream platform-loop draw callbacks and gamepad detection with automation `ok=true`. Desktop GL feature probes also pass with exact expected pixels. The user reported a visible triangle and controller-driven color changes in the minimal native probe. LogicOp remains untested after an isolated flush hang; audible output, commercial disc extraction, full `RenderEngine.init()`, game rendering, and gameplay remain unverified.**

The current runtime pins **Corretto `25.0.5.1.2`** with a SHA-256 check. Its inspected `Security.java` contains the upstream [JDK-8352728 fix](https://github.com/openjdk/jdk/commit/7e1051bfcc01aad538376c86354e16e25d2eaf7a), so `SecPropLoader` no longer calls `toRealPath()` on the packaged `java.security` path.

**Current target:** boot a user-supplied *Legend of Dragoon* ISO/BIN/CUE+BIN from `LocalState\isos` on the physical Xbox, extract it at runtime, and reach a visible title screen; the following milestone is New Game/first playable scene with a deliberate controller response. Acceptance requires `[Xbox]` logs, screenshots, and human visible-output confirmation. Audio, rumble, and desktop mod compatibility are later milestones. No disc image or extracted asset is ever committed or packaged.

## Physical-Xbox evidence

| Milestone | Current evidence | Hardware status |
|---|---|---|
| Spike 1: UWP shell, embedded JVM, W^X/C2 | `spike1-a500042`, package `0.1.39.0`: Corretto `25.0.5.1`, packaged CRT/JVM load, JNI, Java and JIT PASS; 5120 MB Game Mode cap confirmed | **Console-verified** |
| Spike 2: real engine headless bootstrap + disc reader | Packages `0.1.38.0` and `0.1.39.0`: `SCUWPP-ENGINE-PASS`; six synthetic disc checks PASS, `userReaders=0`; exact packaged JARs also pass on Linux | **Headless engine console-verified; commercial extraction/gameplay not verified** |
| Spike 3: D3D11 presentation and `Windows.Gaming.Input` | `0.1.39.0`: D3D PASS, one gamepad, input changes, 4811 presented frames and complete native END marker | **API/input changes console-verified; visible output, deliberate visual response and rumble not verified** |
| Spike 4: non-XAML SDL3-UWP + Mesa desktop GL + Java/LWJGL + real engine SDL | `spike4-c61b8f9`: DXIL minimal draw/present and complete 6758-frame loop PASS. `spike4-0958e59`: basic VBO/attributes, adjacency geometry, UBO, R32UI integer texture, and sRGB PASS with exact pixels; complete 3993-frame input loop and final marker. `spike4-69c4c93`: JVM/LWJGL loading, Java GL 3.3 Core and 60 Java swap frames PASS. `spike4-850ef80`: real headless `GameEngine.start()`, upstream `SdlPlatformManager`/`SdlWindow`/`GlApi`, 120 platform-loop draw callbacks and gamepad detection PASS | **Native features, Java/LWJGL and real engine SDL path console-verified; triangle/controller-driven color change user-reported for the minimal native probe; LogicOp NOT_TESTED; full `RenderEngine.init()` and game not verified** |
| Spike 5: isolated OpenAL Soft WASAPI tone | `spike5-ab4e307`, package `0.1.6.0`: device/context/tone API PASS, explicit WASAPI backend, worker-thread open, PLAYING→STOPPED | **API path console-verified; `AUDIBLE=NOT_VERIFIED` until a human hears the tone** |

Evidence links:

- Second complete engine/native run: [`spike1-a500042`](docs/console/2026-12-29-autoloop-a500042/README.md).
- First engine-pass run: [`spike1-24154df`](docs/console/2026-12-29-autoloop-24154df/README.md).
- Mesa GL initialization: [`spike4-b87a6b5`](docs/console/2026-12-29-spike4-b87a6b5/README.md).
- Precise first-swap stop: [`spike4-93434dc`](docs/console/2026-12-29-spike4-93434dc/README.md).
- Interval-0 hardware result and automatic deployment: [`spike4-1b48d5d`](docs/console/2026-12-29-spike4-1b48d5d/README.md).
- Flush-stage localization: [`spike4-3454015`](docs/console/2026-12-29-spike4-3454015/README.md).
- Offscreen clear PASS and first-draw isolation: [`spike4-3183a04`](docs/console/2026-12-29-spike4-3183a04/README.md).
- Minimal no-VBO draw also stops without DXIL: [`spike4-fd452ab`](docs/console/2026-12-29-spike4-fd452ab/README.md).
- Clear-only default-FBO/present pass: [`spike4-1708b6b`](docs/console/2026-12-29-spike4-1708b6b/README.md).
- DXIL minimal draw/present pass, original partial run: [`spike4-c61b8f9`](docs/console/2026-12-29-spike4-c61b8f9/README.md).
- Complete DXIL draw-loop run, final marker, input PASS, and two screenshots: [`spike4-c61b8f9` complete](docs/console/2026-12-29-spike4-c61b8f9-complete/README.md).
- Basic/geometry/UBO/R32UI feature passes and precise LogicOp flush stop: [`spike4-e1bdf4e`](docs/console/2026-12-29-spike4-e1bdf4e/README.md).
- Complete basic/geometry/UBO/integer/sRGB feature run with 3993 frames and input PASS: [`spike4-0958e59`](docs/console/2026-12-29-spike4-0958e59/README.md).
- Java/LWJGL SDL smoke with JVM/native loading, GL 3.3 Core and 60 Java swap frames: [`spike4-69c4c93`](docs/console/2026-12-29-spike4-69c4c93-java-sdl/README.md).
- Real upstream engine/SDL/GL-api path with 120 platform-loop callbacks and gamepad detection: [`spike4-850ef80`](docs/console/2026-12-29-spike4-850ef80-engine-sdl/README.md).
- Renderer-probe R0/R1 hardware run with LocalState path canary and complete missing-runtime-file diagnosis: [`spike4-467d2b9`](docs/console/2026-12-29-spike4-467d2b9-renderer-probe/README.md).
- WASAPI/OpenAL API pass with listening still open: [`spike5-ab4e307`](docs/console/2026-12-29-spike5-ab4e307/README.md).

The Homedroid `sc-console` deployment installs new releases through Device Portal, launches only the target app, captures screenshots, and retrieves logs without manual sideloading. Its FIFO Xbox lock separates probe runs, and retries are tracked per release tag so a new tag starts automatically after an older tag pauses. The migrated legacy stop uses an exclusive SCUWPP startup mode that keeps the unrelated legacy and older Spike 1 loops from starting during a probe redeploy. A VCLibs `0x80073D02` response is treated as an in-use framework and skipped only when final main-package registration succeeds; Dev Home and unrelated apps are never killed. Screenshot RPC errors are now recorded without aborting the remaining schedule or log/result collection, while installation, launch, log-pull, result-file, and final-marker failures remain fatal. This fix is merged and deployed through [Vibe-Brook-Public PR #60](https://github.com/BrookLP-hub/Vibe-Brook-Public/pull/60); its local Linux/Node suite passes 116/116 tests. The complete hardware run captured both screenshots successfully, so the HTTP-500 nonfatal path itself has not been triggered on hardware.

## Current integration step

The earlier draw stops were not a swapchain problem: `spike4-1708b6b` completed two default-FBO clear/present cycles and 6758 clear-only frames. The UWP reference material then identified a missing runtime dependency: the MSIX contained Mesa but not `DXIL.dll`, which Mesa loads while creating its D3D12 context.

`spike4-c61b8f9` adds the pinned, Microsoft-signed DXIL binary and repeats the minimal draw. On hardware, the offscreen draw returns the exact expected pixel `51,153,204,255` and the default-FBO draw/present passes. The original partial run reached 1800 frames before a Device Portal screenshot RPC error (`0x800706BE`) stopped automation, not after an application exception. After the `sc-console` screenshot-handling fix, the same MSIX completed a full automatic run with `ok=true`, two screenshots, `INPUT=PASS`, empty `stderr.log`, a final marker, and 6758 frames. The user reported **“Dreieck + Farbwechsel”** while operating the stick/buttons; this is user-reported visible confirmation for the minimal native probe only.

`spike4-e1bdf4e` then passed basic VBO/attributes, six-vertex `GL_TRIANGLES_ADJACENCY` geometry, UBO tinting, and R32UI integer texture sampling on hardware, each with its exact expected pixel. That run isolated a stop at `LOGIC-flush-start` before sRGB or the render loop, with no final marker, no logged native exception, and empty `stderr.log`.

[`spike4-0958e59`](docs/console/2026-12-29-spike4-0958e59/README.md) skipped only that known LogicOp submission and completed with basic/geometry/UBO/integer/sRGB all PASS, exact sRGB pixel `188,137,225,255`, 3993 minimal-loop frames, `INPUT=PASS`, empty `stderr.log`, and `FRAME_STAGE=complete`. LogicOp remains `NOT_TESTED`; every other enabled native feature probe passed.

The renderer choice and its limits are recorded in [docs/renderer-direction.md](docs/renderer-direction.md). The working path is **Mesa desktop GL on D3D12 with its DXIL runtime dependency**, not ANGLE/GLES. `69c4c93` proved the Java/LWJGL boundary on hardware; inspected SDL3-UWP source showed that Java must run inside the non-XAML app callback rather than after `SDL_RunApp`. `850ef80` then verified the real headless `GameEngine.start()` plus upstream `SdlPlatformManager`, `SdlWindow`, and `GlApi` on hardware, including 120 platform-loop draw callbacks and gamepad detection. The next step is full `RenderEngine.init()` with user-supplied runtime assets, while addressing the logged missing font and unsupported `SetWindowPosition`; LogicOp remains a separate known issue. Compilation, `Present`, frame counts, `AL_PLAYING`, or `INPUT=CONNECTED` alone are never treated as proof of visible output, audible sound, or gameplay.

**Renderer probe (current source, Linux-verified; hardware R0/R1 complete):** the Java probe now defaults to a `render` mode that runs the real upstream `RenderEngine.init()` and `GPU.init()` on the real SDL window, with per-shader compile/link markers, a frame counter, and a first-frame backbuffer pixel readback. On Linux (Xvfb + Mesa llvmpipe, Corretto 25.0.5.1.2, host-equivalent JVM flags) this completed all six upstream shader programs (including the TMD geometry shader), full renderer/GPU init, 4173 frames, readback `pixel=0,0,0,255 glError=0`, and `SCUWPP-RENDER-PASS`; the legacy `sdl` mode still passes as a fallback. This is a **Linux result only** — full physical-Xbox renderer initialization remains pending until the runtime files are provisioned, and visible game output is not claimed. The probe needs user-provisioned runtime files under `LocalState` (`gfx/fonts/default.json` + `default.png`, `gfx/shaders/*`); see [spike4/README.md](spike4/README.md) for the exact list and the `scuwpp-probe-mode.txt` fallback switch. No runtime assets are committed or packaged.

**Renderer probe hardware result `467d2b9`:** [Xbox] the path canary confirmed that Windows NIO resolves the relative runtime paths directly against the package `LocalState`. The real platform, mods, window, and `GlApi` initialized, but all 14 required runtime files were absent and `RenderEngine.init()` stopped cleanly at the first missing shader (`gfx\shaders\simple.fsh` in that run). This verifies R0/R1 and the provisioning diagnostics, not shader compilation or a rendered frame. Java exited after about four seconds; the automation nevertheless waited its fixed 90-second window and reported only a missing success-shaped final marker. See the [hardware evidence](docs/console/2026-12-29-spike4-467d2b9-renderer-probe/README.md).

## Disc images and runtime data

Runtime disc handling is documented in [engine/README.md](engine/README.md). The reader accepts raw 2352-byte MODE1/MODE2 data, 2048-byte ISOs, standalone BINs, and CUE sheets with companion BINs. User images belong in `LocalState\isos`; the smoke test logs their detected layout read-only and never packages images or extracted assets. Real `.iso`, standalone `.bin`, and `.cue`+`.bin` tests remain pending.

## Build and deployment

Windows CI builds and signs the MSIX packages on `windows-latest`; see the spike READMEs for package-specific instructions. Spike 2–5 are directories/packages on the same feature branch, not separate branches. Manual Device Portal instructions remain available in the spike READMEs, while normal test deployment goes through `sc-console`.

Hard rules for this repo:

- No *Legend of Dragoon* ROMs, ISOs, BINs, CUEs, or extracted assets ever get committed or packaged. Disc images are supplied by the user at runtime.
- No code copied from `veroxsity/JavaUWP` (custom license, reference only); no Tiramisu code or runtime is used.
- Every "works" claim states its verification level: inspected, Linux/Windows CI-tested, or physical-Xbox console-verified.
- OpenAL Soft/SDL/Mesa license notices are retained. Public static OpenAL releases must include the corresponding relink package; the real engine integration should use dynamic OpenAL.
