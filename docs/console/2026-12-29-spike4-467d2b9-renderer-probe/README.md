# Spike 4 `467d2b9` — renderer probe R0/R1 hardware run

**Verification level: physical Xbox Series S Dev Mode hardware, 2026-12-29.** Release `spike4-467d2b9`, package `0.1.22.0`, deployed automatically by `sc-console`.

- MSIX SHA-256: `65e5895a7dc679188b62227c475b5c4310ca55dcf3d872d65ef1925249c23632`
- Windows CI runs: spike4 `52471333512` and spike1 `52471333503`, both successful
- Homedroid raw logs: `XboxLogs/2026-12-29T07-22-49-250Z/`
- Automation result: `ok=false`, `retries=1`, reported error `Finaler Probe-Marker fehlt: === SCUWPP Spike 4 GL end:`
- Actual Java result: controlled `SCUWPP-RENDER-FAIL` followed by `SCUWPP-SDL-HOST-FAIL`; the app did not hang

## What hardware proved

The complete native GL probe passed again, including exact feature pixels and 222 minimal-loop frames. The JVM and all packaged native dependencies loaded, and the new default `render` mode started.

The path canary returned the package `LocalState` for every relative NIO path:

```text
SCUWPP-PATH-CWD Q:\Users\UserMgr0\AppData\Local\Packages\BrookLP-hub.SCUWPPGLProbe_khq91b3d51dba\LocalState
SCUWPP-PATH-FONT Q:\Users\UserMgr0\AppData\Local\Packages\BrookLP-hub.SCUWPPGLProbe_khq91b3d51dba\LocalState\gfx\fonts\default.json
SCUWPP-PATH-ISOS Q:\Users\UserMgr0\AppData\Local\Packages\BrookLP-hub.SCUWPPGLProbe_khq91b3d51dba\LocalState\isos
```

Thus the startup `-Duser.dir` is respected by the Windows NIO paths used here. No process-CWD change or additional `user.dir` mutation is needed for this path.

The provisioning scan reported `SCUWPP-ASSET-SCAN missing=14 total=14`. Real platform init, mod loading (`lod`, `turn_order`, `lod_core`), config loading, real `SdlWindow`, and `GlApi` initialization all completed. `RenderEngine.init()` then stopped cleanly because the user-provisioned shader files are absent:

```text
SCUWPP-RENDER-STAGE platform-init
SCUWPP-RENDER-STAGE mods
SCUWPP-RENDER-STAGE renderer-init
SCUWPP-RENDER-FAIL java.lang.RuntimeException: java.nio.file.NoSuchFileException: gfx\shaders\simple.fsh
SCUWPP-SDL-HOST-FAIL
```

The hash-based shader-stage iteration order is not stable; on this run the fragment file was the first missing file encountered. This is not a shader compile failure.

## Automation timing issue

Java failed at approximately `23:21:18`, about four seconds after JVM invocation. The host logged `=== SCUWPP Spike 4 Java SDL end: FAIL ===`, but the automation waits for the success-shaped prefix `=== SCUWPP Spike 4 GL end:` and therefore reported a missing final marker only after its fixed 90-second run window. The underlying failure is fully preserved in `scuwpp-gl-result.txt` and `scuwpp.log`.

This is an automation/diagnostics issue, not evidence of a native or renderer hang. A future `sc-console` change should recognize terminal Java failure immediately and avoid waiting for the full window; that requires a separate redeploy approval.

## Limits and next requirement

This run does **not** verify upstream shader compilation, full `RenderEngine.init()`, a rendered engine frame, visible game output, disc extraction, or ROM boot. The next hardware step requires the user to copy the documented `gfx\fonts` and `gfx\shaders` runtime files from their own pinned Severed Chains checkout into this package's `LocalState`. No such files are committed or packaged by SCUWPP.
