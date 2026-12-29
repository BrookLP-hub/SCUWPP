# SCUWPP

Severed Chains (Legend of Dragoon) on Xbox Series X|S Developer Mode — UWP x64 port.

Status: **the embedded JVM and real headless engine bootstrap are console-verified on a physical Xbox Series S. Desktop GL initialization, clear/present, minimal offscreen/default-FBO draws with DXIL, and a complete 6758-frame draw loop also pass on hardware. The user reported a visible triangle and controller-driven color changes in the minimal native probe; audible output, commercial disc extraction, upstream shader features, full game rendering, and gameplay are not yet verified.**

The current runtime pins **Corretto `25.0.5.1.2`** with a SHA-256 check. Its inspected `Security.java` contains the upstream [JDK-8352728 fix](https://github.com/openjdk/jdk/commit/7e1051bfcc01aad538376c86354e16e25d2eaf7a), so `SecPropLoader` no longer calls `toRealPath()` on the packaged `java.security` path.

## Physical-Xbox evidence

| Milestone | Current evidence | Hardware status |
|---|---|---|
| Spike 1: UWP shell, embedded JVM, W^X/C2 | `spike1-a500042`, package `0.1.39.0`: Corretto `25.0.5.1`, packaged CRT/JVM load, JNI, Java and JIT PASS; 5120 MB Game Mode cap confirmed | **Console-verified** |
| Spike 2: real engine headless bootstrap + disc reader | Packages `0.1.38.0` and `0.1.39.0`: `SCUWPP-ENGINE-PASS`; six synthetic disc checks PASS, `userReaders=0`; exact packaged JARs also pass on Linux | **Headless engine console-verified; commercial extraction/gameplay not verified** |
| Spike 3: D3D11 presentation and `Windows.Gaming.Input` | `0.1.39.0`: D3D PASS, one gamepad, input changes, 4811 presented frames and complete native END marker | **API/input changes console-verified; visible output, deliberate visual response and rumble not verified** |
| Spike 4: non-XAML SDL3-UWP + Mesa desktop GL | `spike4-1708b6b`: P0/P1 clear/present PASS and 6758 clear-only frames. `spike4-c61b8f9` adds the missing signed `DXIL.dll`: minimal offscreen draw PASS with exact pixel `51,153,204,255`, default-FBO draw/present PASS, then a complete automatic run with two screenshots, `INPUT=PASS`, final marker, and 6758 draw-loop frames | **Context, clear/present, minimal draw/present, and complete draw loop console-verified with DXIL; triangle/controller-driven color change user-reported for the minimal probe; upstream features and full game not verified** |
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
- WASAPI/OpenAL API pass with listening still open: [`spike5-ab4e307`](docs/console/2026-12-29-spike5-ab4e307/README.md).

The Homedroid `sc-console` deployment installs new releases through Device Portal, launches only the target app, captures screenshots, and retrieves logs without manual sideloading. Its FIFO Xbox lock separates probe runs, and retries are tracked per release tag so a new tag starts automatically after an older tag pauses. The migrated legacy stop uses an exclusive SCUWPP startup mode that keeps the unrelated legacy and older Spike 1 loops from starting during a probe redeploy. A VCLibs `0x80073D02` response is treated as an in-use framework and skipped only when final main-package registration succeeds; Dev Home and unrelated apps are never killed. Screenshot RPC errors are now recorded without aborting the remaining schedule or log/result collection, while installation, launch, log-pull, result-file, and final-marker failures remain fatal. This fix is merged and deployed through [Vibe-Brook-Public PR #60](https://github.com/BrookLP-hub/Vibe-Brook-Public/pull/60); its local Linux/Node suite passes 116/116 tests. The complete hardware run captured both screenshots successfully, so the HTTP-500 nonfatal path itself has not been triggered on hardware.

## Current diagnostic step

The earlier draw stops were not a swapchain problem: `spike4-1708b6b` completed two default-FBO clear/present cycles and 6758 clear-only frames. The UWP reference material then identified a missing runtime dependency: the MSIX contained Mesa but not `DXIL.dll`, which Mesa loads while creating its D3D12 context.

`spike4-c61b8f9` adds the pinned, Microsoft-signed DXIL binary and repeats the minimal draw. On hardware, the offscreen draw returns the exact expected pixel `51,153,204,255` and the default-FBO draw/present passes. The original partial run reached 1800 frames before a Device Portal screenshot RPC error (`0x800706BE`) stopped automation, not after an application exception. After the `sc-console` screenshot-handling fix, the same MSIX completed a full automatic run with `ok=true`, two screenshots, `INPUT=PASS`, empty `stderr.log`, a final marker, and 6758 frames. The user reported **“Dreieck + Farbwechsel”** while operating the stick/buttons; this is user-reported visible confirmation for the minimal native probe only.

The renderer choice and its limits are recorded in [docs/renderer-direction.md](docs/renderer-direction.md). The working path is **Mesa desktop GL on D3D12 with its DXIL runtime dependency**, not ANGLE/GLES. The next batched probe enables basic VBO/attribute draws, geometry shaders, UBOs, integer textures, LogicOp, and sRGB before real renderer integration. Compilation, `Present`, frame counts, `AL_PLAYING`, or `INPUT=CONNECTED` alone are never treated as proof of visible output, audible sound, or gameplay.

## Disc images and runtime data

Runtime disc handling is documented in [engine/README.md](engine/README.md). The reader accepts raw 2352-byte MODE1/MODE2 data, 2048-byte ISOs, standalone BINs, and CUE sheets with companion BINs. User images belong in `LocalState\isos`; the smoke test logs their detected layout read-only and never packages images or extracted assets. Real `.iso`, standalone `.bin`, and `.cue`+`.bin` tests remain pending.

## Build and deployment

Windows CI builds and signs the MSIX packages on `windows-latest`; see the spike READMEs for package-specific instructions. Spike 2–5 are directories/packages on the same feature branch, not separate branches. Manual Device Portal instructions remain available in the spike READMEs, while normal test deployment goes through `sc-console`.

Hard rules for this repo:

- No *Legend of Dragoon* ROMs, ISOs, BINs, CUEs, or extracted assets ever get committed or packaged. Disc images are supplied by the user at runtime.
- No code copied from `veroxsity/JavaUWP` (custom license, reference only); no Tiramisu code or runtime is used.
- Every "works" claim states its verification level: inspected, Linux/Windows CI-tested, or physical-Xbox console-verified.
- OpenAL Soft/SDL/Mesa license notices are retained. Public static OpenAL releases must include the corresponding relink package; the real engine integration should use dynamic OpenAL.
