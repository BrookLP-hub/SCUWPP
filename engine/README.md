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

## Verification

The pinned patch was built and run on Linux with Corretto 25. The run loaded
`lod`, `lod_core`, and `turn_order`, initialized the Noop renderer, executed
frames, and wrote `SCUWPP-ENGINE-PASS`. This is a Linux test only; Windows CI
and physical Xbox results must be recorded separately.
