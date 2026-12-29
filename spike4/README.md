# Spike 4 — non-XAML SDL3-UWP + Mesa desktop GL probe

**Status: implementation under Windows CI verification. Not console-verified.**

This is a separate native MSIX. It does not contain the JVM, Severed Chains
engine, game shaders, disc images, extracted assets, or mods. It tests the
platform path selected after the upstream renderer audit; it is not a game
renderer and a presented frame is not proof of visual output.

## What it tests

- non-XAML SDL/WinRT activation and window creation;
- explicit desktop OpenGL 3.3 Core context creation through Mesa WGL;
- actual GL/GLSL version, profile, vendor, renderer, and extension list;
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
If the framework is already present, installation may report that a same or
higher version exists.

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
- **Console-verified:** only after the logs and visual observations above are
  collected from physical Xbox Series S Dev Mode hardware.

No Tiramisu code or runtime is used. No `veroxsity/JavaUWP` code is copied.
Third-party binaries are downloaded and SHA-256 checked by CI; applicable
SDL/Mesa notices are packaged under `licenses/`.
