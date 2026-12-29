# SCUWPP

Severed Chains (Legend of Dragoon) on Xbox Series X|S Developer Mode — UWP x64 port.

Status: **the embedded JVM and real headless engine bootstrap are console-verified on a physical Xbox Series S. Desktop GL initialization and the OpenAL WASAPI API path also pass on hardware; visible game rendering, audible output, commercial disc extraction, and gameplay are not yet verified.**

The current runtime pins **Corretto `25.0.5.1.2`** with a SHA-256 check. Its inspected `Security.java` contains the upstream [JDK-8352728 fix](https://github.com/openjdk/jdk/commit/7e1051bfcc01aad538376c86354e16e25d2eaf7a), so `SecPropLoader` no longer calls `toRealPath()` on the packaged `java.security` path.

## Physical-Xbox evidence

| Milestone | Current evidence | Hardware status |
|---|---|---|
| Spike 1: UWP shell, embedded JVM, W^X/C2 | `spike1-a500042`, package `0.1.39.0`: Corretto `25.0.5.1`, packaged CRT/JVM load, JNI, Java and JIT PASS; 5120 MB Game Mode cap confirmed | **Console-verified** |
| Spike 2: real engine headless bootstrap + disc reader | Packages `0.1.38.0` and `0.1.39.0`: `SCUWPP-ENGINE-PASS`; six synthetic disc checks PASS, `userReaders=0`; exact packaged JARs also pass on Linux | **Headless engine console-verified; commercial extraction/gameplay not verified** |
| Spike 3: D3D11 presentation and `Windows.Gaming.Input` | `0.1.39.0`: D3D PASS, one gamepad, input changes, 4811 presented frames and complete native END marker | **API/input changes console-verified; visible output, deliberate visual response and rumble not verified** |
| Spike 4: non-XAML SDL3-UWP + Mesa desktop GL | `spike4-3183a04`: empty flush and offscreen clear/flush/finish/readback PASS with exact pixel `25,102,178,255`; basic draw stops at `B2-flush-start`. `spike4-fd452ab`: constant-color `gl_VertexID` draw without VBO/attributes also stops at `B2M-flush-start` | **Context and offscreen clear/submission console-verified; every tested D3D12 draw/PSO submission stops; default-FBO presentation and visuals not yet verified** |
| Spike 5: isolated OpenAL Soft WASAPI tone | `spike5-ab4e307`, package `0.1.6.0`: device/context/tone API PASS, explicit WASAPI backend, worker-thread open, PLAYING→STOPPED | **API path console-verified; `AUDIBLE=NOT_VERIFIED` until a human hears the tone** |

Evidence links:

- Second complete engine/native run: [`spike1-a500042`](docs/console/2026-12-29-autoloop-a500042/README.md).
- First engine-pass run: [`spike1-24154df`](docs/console/2026-12-29-autoloop-24154df/README.md).
- Mesa GL initialization: [`spike4-b87a6b5`](docs/console/2026-12-29-spike4-b87a6b5/README.md).
- Precise first-swap stop: [`spike4-93434dc`](docs/console/2026-12-29-spike4-93434dc/README.md).
- Interval-0 hardware result and automatic deployment: [`spike4-1b48d5d`](docs/console/2026-12-29-spike4-1b48d5d/README.md).
- Flush-stage localization: [`spike4-3454015`](docs/console/2026-12-29-spike4-3454015/README.md).
- Offscreen clear PASS and first-draw isolation: [`spike4-3183a04`](docs/console/2026-12-29-spike4-3183a04/README.md).
- Minimal no-VBO draw also stops: [`spike4-fd452ab`](docs/console/2026-12-29-spike4-fd452ab/README.md).
- WASAPI/OpenAL API pass with listening still open: [`spike5-ab4e307`](docs/console/2026-12-29-spike5-ab4e307/README.md).

The Homedroid `sc-console` deployment installs new releases through Device Portal, launches only the target app, captures screenshots, and retrieves logs without manual sideloading. Its FIFO Xbox lock separates probe runs, and retries are tracked per release tag so a new tag starts automatically after an older tag pauses. The migrated legacy stop uses an exclusive SCUWPP startup mode that keeps the unrelated legacy and older Spike 1 loops from starting during a probe redeploy. A VCLibs `0x80073D02` response is treated as an in-use framework and skipped only when final main-package registration succeeds; Dev Home and unrelated apps are never killed.

## Current diagnostic step

The instrumented hardware runs first localized the stop to `SDL_GL_SwapWindow`; `spike4-1b48d5d` then proved `SWAP_INTERVAL_ACTUAL=0`, ruling out Vsync. `spike4-3454015` moved the last confirmed stage earlier to `FRAME_STAGE=flush-start`. The A/B1/B2/C/D ladder in `spike4-3183a04` then proved on hardware that empty flush and offscreen clear/flush/finish/readback work, while the first basic offscreen triangle stops at `B2-flush-start`. This rules out the default framebuffer and swapchain as the cause of that particular stop; C/D were not reached.

`spike4-fd452ab` then proved that even **B2M**, a constant-color `gl_VertexID` draw without vertex buffers or attributes, stops at `B2M-flush-start`. Further shader-source variants are therefore not the right next step: the failure is isolated to the first D3D12 draw/PSO submission path.

The next build skips draws and tests **P0/P1**, two default-FBO clear/flush/finish/present cycles, followed by a clear-only loop. Its color changes every two seconds and responds to stick/buttons; only returned `SDL_GL_SwapWindow` calls count as frames. This tests presentation and controller-visible output independently. It is a focused diagnostic, not a claimed game-renderer fix.

The renderer choice and its limits are recorded in [docs/renderer-direction.md](docs/renderer-direction.md). The working path is **Mesa desktop GL on D3D12**, not ANGLE/GLES. Compilation, `Present`, frame counts, `AL_PLAYING`, or `INPUT=CONNECTED` alone are never treated as proof of visible output, audible sound, or gameplay.

## Disc images and runtime data

Runtime disc handling is documented in [engine/README.md](engine/README.md). The reader accepts raw 2352-byte MODE1/MODE2 data, 2048-byte ISOs, standalone BINs, and CUE sheets with companion BINs. User images belong in `LocalState\isos`; the smoke test logs their detected layout read-only and never packages images or extracted assets. Real `.iso`, standalone `.bin`, and `.cue`+`.bin` tests remain pending.

## Build and deployment

Windows CI builds and signs the MSIX packages on `windows-latest`; see the spike READMEs for package-specific instructions. Spike 2–5 are directories/packages on the same feature branch, not separate branches. Manual Device Portal instructions remain available in the spike READMEs, while normal test deployment goes through `sc-console`.

Hard rules for this repo:

- No *Legend of Dragoon* ROMs, ISOs, BINs, CUEs, or extracted assets ever get committed or packaged. Disc images are supplied by the user at runtime.
- No code copied from `veroxsity/JavaUWP` (custom license, reference only); no Tiramisu code or runtime is used.
- Every "works" claim states its verification level: inspected, Linux/Windows CI-tested, or physical-Xbox console-verified.
- OpenAL Soft/SDL/Mesa license notices are retained. Public static OpenAL releases must include the corresponding relink package; the real engine integration should use dynamic OpenAL.
