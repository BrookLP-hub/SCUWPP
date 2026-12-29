# Spike 4 `850ef80` — real engine SDL/GL hardware pass

**Verification level: physical Xbox Series S Dev Mode hardware, 2026-12-29.** Release `spike4-850ef80`, package `0.1.21.0`, deployed automatically by `sc-console`; automation finished with `ok=true` and pulled `scuwpp.log`, `engine.log`, `stderr.log`, and result files.

- MSIX SHA-256: `a1485998fd74f216ab515dd9d43dabf86221b736179543cb4d9cc58d7d5c0ab0`
- Windows CI run: `52467381453` (successful)
- Homedroid raw logs: `XboxLogs/2026-12-29T06-54-54-299Z/`
- Final marker: `=== SCUWPP Spike 4 GL end: native-complete=PASS java-sdl=PASS ===`

## Real upstream code exercised

This run goes beyond the original `SdlSmoke` replacement. It executes the pinned Severed Chains `f69e899` code:

1. Real headless `GameEngine.start()`, including mod loading (`lod`, `turn_order`, `lod_core`), config, Noop renderer and GPU initialization.
2. Real upstream `SdlPlatformManager.init()` and gamepad enumeration.
3. Real upstream `SdlWindow` with OpenGL 3.3 Core and `GlApi` initialization.
4. Real platform action loop with an original clear callback.

Exact hardware markers:

```text
SCUWPP-ENGINE-HEADLESS-PASS
SCUWPP-REAL-PLATFORM-INIT-PASS
SCUWPP-REAL-GLAPI-PASS legend.core.renderer.opengl.GlApi
SCUWPP-REAL-WINDOW-SHOW-PASS
SCUWPP-REAL-SDL-FRAMES=120
SCUWPP-REAL-GAMEPAD=true
SCUWPP-ENGINE-SDL-PASS
SCUWPP-SDL-HOST-PASS
```

`mimalloc.dll` and `lwjgl_stb.dll` also loaded successfully. The previous `bb8d542` run had isolated the missing `mimalloc.dll` at `SDL_Event.malloc()`; adding the pinned native dependency fixed that concrete failure.

## Logs that still matter

- `engine.log` records `Failed to load font gfx\fonts\default.json` because no game assets are bundled. The headless bootstrap nevertheless completed; full rendering still needs user-supplied runtime assets.
- `engine.log` records `SDL error (SetWindowPosition): That operation is not supported` while centering the real window. Window show, `GlApi`, and 120 draw callbacks still completed. This is a real UWP platform limitation to address, not something to hide.
- `stderr.log` preserves the OpenJDK OS-version warning from the earlier Java pass.

## Limits

This verifies the real engine bootstrap and real upstream SDL/window/GL-api path on hardware. It does **not** verify full `RenderEngine.init()`, upstream game shaders, commercial disc extraction, visible game output, audible audio, rumble, mod compatibility, or gameplay. The 120 frames are real upstream platform-loop draw callbacks with an original clear, not rendered game frames. No independent screenshot analysis or human visible-output confirmation is claimed.
