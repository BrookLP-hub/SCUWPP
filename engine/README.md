# SCUWPP engine smoke

This directory builds a small, asset-free bootstrap of the actual Severed
Chains engine for the SCUWPP UWP host. It is a milestone, not a playable game
port.

## Source and license

- Upstream: https://github.com/Legend-of-Dragoon-Modding/Severed-Chains
- Pinned commit: see `upstream-commit.txt` (`f69e89944bf299c98938e96949c3c6f362853d94`).
- Upstream license: GNU Affero General Public License v3; see
  `UPSTREAM-LICENSE-AGPLv3.txt`.
- `patches/scuwpp-headless.patch` is SCUWPP's modification to that pinned
  source. The upstream source and this patch are the corresponding source for
  the engine classes produced by the build.
- `patches/scuwpp-renderer-probe.patch` (applied after the two patches above)
  adds `GameEngine.startRendererProbe(stage, frameCallback, afterInit)`, which
  runs the real `RenderEngine.init()` + `GPU.init()` on the real platform with
  stage markers, a per-frame callback, and a post-init hook, and adds
  `SCUWPP-SHADER-LOAD/COMPILE/LINK` diagnostics to `GlShader` (compile/link
  status and info logs to `stderr`). It changes no rendering behavior.
- `patches/scuwpp-boot-probe.patch` (applied last) adds the opt-in
  `scuwpp.bootProbe` path through the real `GameEngine.start()`, Unpacker,
  ScriptPatcher and title state, with stage markers and explicit probe-only
  updater/Discord/OpenAL/intro/FMV switches. It also adds the opt-in
  `scuwpp.audioDisabled` source initialization and title-ready markers. Desktop
  defaults remain unchanged when those properties are absent.

No upstream `gfx`, `patches`, `files`, `isos`, mods, ROMs, ISOs, BINs, videos,
images, or extracted game assets are copied into the MSIX. The engine JAR
contains Java classes and the upstream language/debugger resources needed by
the mod loader. Runtime disc images and extracted files belong in the user's
writable `LocalState` directories, never in this repository.

## What the smoke test proves

With `scuwpp.headless=true`, the patch selects the upstream `NoopPlatformManager`
and runs the real mod loader, core mods, `RenderEngine`, GPU object setup and
Noop render frames for two seconds. It deliberately skips the updater, disc
wait loop, OpenAL, SPU and Discord. It does not prove rendering, controller,
audio, disc extraction, or gameplay on Xbox.

`scuwpp.EngineSmoke` writes `scuwpp-engine-result.txt` and `engine.log` to the
absolute runtime directory passed by the native host. A failure includes a
stack trace in the result file.

## Disc image support

`patches/scuwpp-disc-images.patch` extends the pinned upstream reader to accept
raw MODE1/2352 sectors (data at byte 16), raw MODE2/2352 sectors (data at byte
24), 2048-byte ISO sectors, and CUE sheets with a supported `FILE`, data
`TRACK`, and `INDEX 01`. CUE data-file offsets are resolved relative to the
sheet. The reader logs the selected sector layout when a disc is found.

Before the headless engine bootstrap, `scuwpp.DiscImageSmoke` generates six
synthetic images at runtime, checks PVD and sector reads for raw MODE1, raw
MODE2, ISO, MODE1+CUE, MODE2+CUE, and ISO+CUE, then deletes the images. It also
opens user-supplied `.iso`, `.bin`, and `.cue` files in `LocalState\isos`
read-only and logs the detected layout. This does not run the full unpacker or
prove that a particular commercial dump is supported.

## Verification

The pinned patches were built and run on Linux with Corretto 25 using the actual
engine JAR and the explicit 58-JAR allowlist. The run passed all six synthetic
disc-image checks, loaded `lod`, `lod_core`, and `turn_order`, initialized the
Noop renderer, executed frames, and wrote both `SCUWPP-DISC-PASS synthetic=6`
and `SCUWPP-ENGINE-PASS`. Both patches also applied cleanly to a fresh checkout
of `f69e89944bf299c98938e96949c3c6f362853d94`. These are Linux/source-check
results only; Windows CI and physical Xbox results must be recorded separately.

The renderer and boot patches were additionally verified on Linux (2026-12-29,
Corretto 25.0.5.1.2, Xvfb + Mesa llvmpipe): all four patches applied cleanly in
build order, `gradlew classes copyLibs` and `javac --release 25` succeeded, and
the real `RenderEngine.init()` compiled and linked all six upstream shader
programs before 4198 frames ended in `SCUWPP-RENDER-PASS`. Legacy `sdl` mode
passed 122 frames. The boot probe encoded a real Opus frame and reached its
controlled timeout with an invalid synthetic disc and complete stage markers;
this is not a commercial-disc or title-screen test. Runtime files used for these
local tests were never committed or packaged. Physical-Xbox results are recorded
separately in `docs/console/`; provisioning alone is not extraction proof.
