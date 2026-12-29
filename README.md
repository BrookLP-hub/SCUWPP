# SCUWPP

Severed Chains (Legend of Dragoon) on Xbox Series X|S Developer Mode — UWP x64 port.

Status: **the embedded JVM, real headless engine bootstrap, Java/LWJGL SDL smoke, real upstream `SdlPlatformManager`/`SdlWindow`/`GlApi`, and full `RenderEngine.init()` are console-verified on a physical Xbox Series S. `spike4-7d5d529` provisioned 15 hash-verified runtime files outside the MSIX and completed 4159 real renderer frames; follow-up `spike4-8c77442` confirmed all 15 in the Java scan, compiled and linked all six upstream shader programs, and finished 4160 real renderer frames with `SCUWPP-RENDER-PASS`. The readback is black because no game content is loaded; visible output still needs independent screenshot/human confirmation. ROM extraction, title screen, gameplay, audible output, and LogicOp remain unverified.**

The current runtime pins **Corretto `25.0.5.1.2`** with a SHA-256 check. Its inspected `Security.java` contains the upstream [JDK-8352728 fix](https://github.com/openjdk/jdk/commit/7e1051bfcc01aad538376c86354e16e25d2eaf7a), so `SecPropLoader` no longer calls `toRealPath()` on the packaged `java.security` path.

**Current target:** boot a user-supplied *Legend of Dragoon* ISO/BIN/CUE+BIN from `LocalState\isos` on the physical Xbox, extract it at runtime, and reach a visible title screen; the following milestone is New Game/first playable scene with a deliberate controller response. Acceptance requires `[Xbox]` logs, screenshots, and human visible-output confirmation. Audio, rumble, and desktop mod compatibility are later milestones. No disc image or extracted asset is ever committed or packaged.

## Physical-Xbox evidence

| Milestone | Current evidence | Hardware status |
|---|---|---|
| Spike 1: UWP shell, embedded JVM, W^X/C2 | `spike1-a500042`, package `0.1.39.0`: Corretto `25.0.5.1`, packaged CRT/JVM load, JNI, Java and JIT PASS; 5120 MB Game Mode cap confirmed | **Console-verified** |
| Spike 2: real engine headless bootstrap + disc reader | Packages `0.1.38.0` and `0.1.39.0`: `SCUWPP-ENGINE-PASS`; six synthetic disc checks PASS, `userReaders=0`; exact packaged JARs also pass on Linux | **Headless engine console-verified; commercial extraction/gameplay not verified** |
| Spike 3: D3D11 presentation and `Windows.Gaming.Input` | `0.1.39.0`: D3D PASS, one gamepad, input changes, 4811 presented frames and complete native END marker | **API/input changes console-verified; visible output, deliberate visual response and rumble not verified** |
| Spike 4: non-XAML SDL3-UWP + Mesa desktop GL + Java/LWJGL + real engine SDL | `spike4-c61b8f9`: DXIL minimal draw/present and complete 6758-frame loop PASS. `spike4-0958e59`: basic VBO/attributes, adjacency geometry, UBO, R32UI integer texture, and sRGB PASS with exact pixels; complete 3993-frame input loop and final marker. `spike4-69c4c93`: JVM/LWJGL loading, Java GL 3.3 Core and 60 Java swap frames PASS. `spike4-850ef80`: real headless `GameEngine.start()`, upstream `SdlPlatformManager`/`SdlWindow`/`GlApi`, 120 platform-loop draw callbacks and gamepad detection PASS. `spike4-7d5d529`: 15 runtime files hash-verified on the console, all six upstream shader programs compiled/linked, full renderer/GPU init and 4159 real renderer frames PASS. `spike4-8c77442`: expanded 15-file Java scan and another 4160-frame renderer regression PASS | **Native features, Java/LWJGL, real engine SDL and full `RenderEngine.init()` console-verified; triangle/controller-driven color change user-reported only for the minimal native probe; visible game output, LogicOp, ROM extraction and gameplay not verified** |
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
- Hash-verified runtime provisioning, all six upstream shader programs, full renderer/GPU init and 4159 real frames on hardware: [`spike4-7d5d529`](docs/console/2026-12-29-spike4-7d5d529-renderer-pass/README.md).
- Expanded 15-file Java scan and 4160-frame hardware regression: [`spike4-8c77442`](docs/console/2026-12-29-spike4-8c77442-renderer-pass-15/README.md).
- WASAPI/OpenAL API pass with listening still open: [`spike5-ab4e307`](docs/console/2026-12-29-spike5-ab4e307/README.md).

The Homedroid `sc-console` deployment installs new releases through Device Portal, launches only the target app, captures screenshots, and retrieves logs without manual sideloading. Its FIFO Xbox lock separates probe runs, and retries are tracked per release tag so a new tag starts automatically after an older tag pauses. The migrated legacy stop uses an exclusive SCUWPP startup mode that keeps the unrelated legacy and older Spike 1 loops from starting during a probe redeploy. A VCLibs `0x80073D02` response is treated as an in-use framework and skipped only when final main-package registration succeeds; Dev Home and unrelated apps are never killed. Screenshot RPC errors are recorded without aborting the remaining schedule or log/result collection, while installation, launch, log-pull, result-file, and final-marker failures remain fatal. [Vibe-Brook-Public PR #60](https://github.com/BrookLP-hub/Vibe-Brook-Public/pull/60) deployed that screenshot fix; [PR #61](https://github.com/BrookLP-hub/Vibe-Brook-Public/pull/61) adds two-second terminal-Java-failure polling with immediate log collection, one-minute release polling, stale-result cleanup, and hash-verified runtime provisioning. Its Linux/Node suite passes 122/122 tests. The `7d5d529` hardware run used this new path and captured both screenshots; the nonfatal screenshot HTTP-500 path itself has still not been triggered on hardware.

## Current integration step

The earlier draw stops were not a swapchain problem: `spike4-1708b6b` completed two default-FBO clear/present cycles and 6758 clear-only frames. The UWP reference material then identified a missing runtime dependency: the MSIX contained Mesa but not `DXIL.dll`, which Mesa loads while creating its D3D12 context.

`spike4-c61b8f9` adds the pinned, Microsoft-signed DXIL binary and repeats the minimal draw. On hardware, the offscreen draw returns the exact expected pixel `51,153,204,255` and the default-FBO draw/present passes. The original partial run reached 1800 frames before a Device Portal screenshot RPC error (`0x800706BE`) stopped automation, not after an application exception. After the `sc-console` screenshot-handling fix, the same MSIX completed a full automatic run with `ok=true`, two screenshots, `INPUT=PASS`, empty `stderr.log`, a final marker, and 6758 frames. The user reported **“Dreieck + Farbwechsel”** while operating the stick/buttons; this is user-reported visible confirmation for the minimal native probe only.

`spike4-e1bdf4e` then passed basic VBO/attributes, six-vertex `GL_TRIANGLES_ADJACENCY` geometry, UBO tinting, and R32UI integer texture sampling on hardware, each with its exact expected pixel. That run isolated a stop at `LOGIC-flush-start` before sRGB or the render loop, with no final marker, no logged native exception, and empty `stderr.log`.

[`spike4-0958e59`](docs/console/2026-12-29-spike4-0958e59/README.md) skipped only that known LogicOp submission and completed with basic/geometry/UBO/integer/sRGB all PASS, exact sRGB pixel `188,137,225,255`, 3993 minimal-loop frames, `INPUT=PASS`, empty `stderr.log`, and `FRAME_STAGE=complete`. LogicOp remains `NOT_TESTED`; every other enabled native feature probe passed.

The renderer choice and its limits are recorded in [docs/renderer-direction.md](docs/renderer-direction.md). The working path is **Mesa desktop GL on D3D12 with its DXIL runtime dependency**, not ANGLE/GLES. `69c4c93` proved the Java/LWJGL boundary on hardware; inspected SDL3-UWP source showed that Java must run inside the non-XAML app callback rather than after `SDL_RunApp`. `850ef80` then verified the real headless `GameEngine.start()` plus upstream `SdlPlatformManager`, `SdlWindow`, and `GlApi` on hardware, including 120 platform-loop draw callbacks and gamepad detection. Full `RenderEngine.init()` is now console-verified with provisioned runtime files; the next step is real disc detection/Unpacker integration off the activation thread, followed by a visible title screen. The unsupported `SetWindowPosition` warning remains nonfatal and LogicOp remains a separate known issue. Compilation, `Present`, frame counts, `AL_PLAYING`, or `INPUT=CONNECTED` alone are never treated as proof of visible output, audible sound, or gameplay.

**Renderer probe (current source, Linux- and Xbox-verified):** the Java probe defaults to a `render` mode that runs the real upstream `RenderEngine.init()` and `GPU.init()` on the real SDL window, with per-shader compile/link markers, a frame counter, and a first-frame backbuffer pixel readback. Linux completed all six upstream shader programs with `missing=0 total=15` and 4190 frames; physical Xbox releases `7d5d529` and `8c77442` independently completed all six programs and full renderer/GPU init; the latter confirmed `missing=0 total=15` and 4160 frames with `SCUWPP-RENDER-PASS`. Both readbacks were `pixel=0,0,0,255 glError=0`, expected without game content; visible game output is still not claimed. The legacy `sdl` mode remains a fallback. `sc-console` PR #61 now provisions the exact 15 pinned runtime files into **SCUWPP GL Probe** `LocalState` with SHA-256 verification before upload and after Xbox readback; see [spike4/README.md](spike4/README.md) for paths and the `scuwpp-probe-mode.txt` switch. No runtime assets are committed or packaged.

**Renderer probe hardware results `467d2b9`, `7d5d529`, and `8c77442`:** [Xbox] `467d2b9` proved that Windows NIO resolves relative runtime paths directly against GL Probe `LocalState`; all 14 scanned files were absent and renderer init stopped cleanly at the first missing shader. After hash-verified provisioning, `7d5d529` reported `missing=0`, compiled/linked every upstream shader program, and completed 4159 real renderer frames; `8c77442` then confirmed the expanded 15-file scan and another 4160 frames. The old automation waited 90 seconds after the early Java failure; the deployed PR #61 path now detects terminal Java markers during the run and pulls the actual cause immediately. See the [`467d2b9` diagnosis](docs/console/2026-12-29-spike4-467d2b9-renderer-probe/README.md), [`7d5d529` renderer pass](docs/console/2026-12-29-spike4-7d5d529-renderer-pass/README.md), and [`8c77442` 15-file regression](docs/console/2026-12-29-spike4-8c77442-renderer-pass-15/README.md).

## Disc images and runtime data

Runtime disc handling is documented in [engine/README.md](engine/README.md). The reader accepts raw 2352-byte MODE1/MODE2 data, 2048-byte ISOs, standalone BINs, and CUE sheets with companion BINs. User images belong only in **SCUWPP GL Probe** at `Q:\Users\UserMgr0\AppData\Local\Packages\BrookLP-hub.SCUWPPGLProbe_khq91b3d51dba\LocalState\isos`; the other three SCUWPP packages have separate, irrelevant `LocalState` stores. The live provisioning inventory found this `isos` directory empty, and the smoke test logs detected layouts read-only without packaging images or extracted assets. Real `.iso`, standalone `.bin`, and `.cue`+`.bin` extraction tests remain pending; placing a BIN alone does not yet boot the game.

## Build and deployment

Windows CI builds and signs the MSIX packages on `windows-latest`; see the spike READMEs for package-specific instructions. Spike 2–5 are directories/packages on the same feature branch, not separate branches. Manual Device Portal instructions remain available in the spike READMEs, while normal test deployment goes through `sc-console`.

Hard rules for this repo:

- No *Legend of Dragoon* ROMs, ISOs, BINs, CUEs, or extracted assets ever get committed or packaged. Disc images are supplied by the user at runtime.
- No code copied from `veroxsity/JavaUWP` (custom license, reference only); no Tiramisu code or runtime is used.
- Every "works" claim states its verification level: inspected, Linux/Windows CI-tested, or physical-Xbox console-verified.
- OpenAL Soft/SDL/Mesa license notices are retained. Public static OpenAL releases must include the corresponding relink package; the real engine integration should use dynamic OpenAL.
