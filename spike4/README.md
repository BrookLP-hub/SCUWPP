# Spike 4 — non-XAML SDL3-UWP + Mesa desktop GL probe

**Status: physical-Xbox GL initialization and feature calls verified; first-frame completion and visible output remain unverified.**

Releases `spike4-b87a6b5` and `spike4-93434dc` created a desktop OpenGL 4.6
Core context through Mesa 26.3.1 on D3D12, with a requested 3.3 Core SDL
context and 202 extensions. Basic/geometry/UBO shader calls, integer textures,
LogicOp, sRGB, and gamepad discovery passed. The instrumented `93434dc` run
then proved that clear and the first draw return, but `SDL_GL_SwapWindow` does
not: its last persistent state is `FRAME_STAGE=swap-start`. See the
[`b87a6b5`](../docs/console/2026-12-29-spike4-b87a6b5/README.md) and
[`93434dc`](../docs/console/2026-12-29-spike4-93434dc/README.md) evidence.
[`spike4-1b48d5d`](../docs/console/2026-12-29-spike4-1b48d5d/README.md)
subsequently proved `SWAP_INTERVAL_ACTUAL=0` on hardware, but the swap still
did not return. [`spike4-3454015`](../docs/console/2026-12-29-spike4-3454015/README.md)
then localized the last confirmed stage to `flush-start`, without an exception
record. The current single build runs an A/B1/B2/C/D ladder: empty flush,
offscreen FBO clear/draw with pixel readback, default-FBO clear/draw, then
swap. It records double-buffer/draw-buffer state, forces `GL_BACK` before
default-FBO clears, checks `glGetError`, logs native exceptions, and captures
unbuffered `stderr`; this diagnostic still needs CI and hardware verification.

This is a separate native MSIX. It does not contain the JVM, Severed Chains
engine, game shaders, disc images, extracted assets, or mods. It tests the
platform path selected after the upstream renderer audit; it is not a game
renderer and a presented frame is not proof of visual output.

## What it tests

- non-XAML SDL/WinRT activation and window creation;
- explicit desktop OpenGL 3.3 Core context creation through Mesa WGL;
- actual GL/GLSL version, profile, vendor, renderer, and extension list;
- A/B1/B2/C/D flush diagnostics with a 64×64 offscreen FBO and pixel readback;
- a small vertex/fragment program and repeated `SDL_GL_SwapWindow` calls;
- geometry shader compilation, linking, and a draw;
- UBO, integer texture, LogicOp, and sRGB calls;
- SDL gamepad discovery and input changes.

`INPUT=PASS` requires an observed change after the first reading.
`CONNECTED` means a gamepad exists but no change was observed. Feature
`PASS` values cover only the documented probe calls, not the full engine.

## Deploy on Xbox Dev Mode

Download these files from the `spike4-<shortsha>` release:

1. `Microsoft.VCLibs.140.00_..._x64__8wekyb3d8bbwe.appx`
2. `SCUWPP-dev.cer`
3. `SCUWPPGLProbe.msix`

In Device Portal, install the Microsoft VCLibs **framework package first**,
then install the certificate if it is not already trusted, then install the
MSIX. The framework is a separate package and is intentionally not nested
inside the app MSIX. CI verifies its SHA-256 and Microsoft Authenticode signer.

The normal test path is the Homedroid `sc-console` Spike-4 autoloop, which
watches new `spike4-*` releases, verifies their asset digests, installs and
launches the probe, and retrieves screenshots and logs. If VCLibs returns
`0x80073D02` because Dev Home or another shell already holds the framework,
the runner skips that framework redeploy and verifies final main-package
registration instead. Do not kill Dev Home, Xbox.IdleScreen, the dashboard, or
unrelated games to force a framework installation.

Launch **SCUWPP GL Probe**. The render loop runs for about 75 seconds after
successful initialization. Watch for a colored triangle and changing clear
color. Press controller buttons and move the left stick. A screenshot and a
note of what was actually visible are required before claiming visual output.

## Logs to send back

From the app's `LocalState` (package name starts with
`BrookLP-hub.SCUWPPGLProbe`):

- `scuwpp.log`
- `scuwpp-gl-result.txt`
- `scuwpp-gl-extensions.txt`
- `stderr.log` (unbuffered Mesa/D3D12 diagnostics when redirection succeeds)

Diagnostic builds record `FRAME_STAGE` and rewrite `scuwpp-gl-result.txt` at
each step. The current build additionally records `STAGE_A` through `STAGE_D`,
`DOUBLEBUFFER_ACTUAL`, `DRAW_BUFFER_BEFORE`/`AFTER`, `B1_PIXEL`, `B2_PIXEL`,
and `UNHANDLED_EXCEPTION` on a native crash. The last stage distinguishes an
empty flush, offscreen submission/draw, default-FBO work, and presentation.

Also send the package version, a screenshot, whether the controller changed
the image, and whether the app stayed active. If activation fails before the
log exists, report the Device Portal install/launch error exactly; that is a
different failure from a GL context failure.

The final log marker begins with:

```text
=== SCUWPP Spike 4 GL end:
```

## Verification labels

- **Inspected:** pinned upstream renderer, SDL/Mesa imports, and package
  contents.
- **CI-verified:** this workflow compiles, packs, signs, and scans the MSIX on
  `windows-latest`.
- **Console-verified:** `spike4-b87a6b5` proved context creation and the listed
  initialization/feature calls on physical Xbox Series S Dev Mode hardware.
  First-frame completion, visible output, deliberate controller-driven visual
  changes, and a complete final marker remain unverified.

No Tiramisu code or runtime is used. No `veroxsity/JavaUWP` code is copied.
Third-party binaries are downloaded and SHA-256 checked by CI; applicable
SDL/Mesa notices are packaged under `licenses/`.
