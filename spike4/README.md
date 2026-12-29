# SCUWPP Spike 4 — SDL3-UWP + Mesa desktop GL

**Current status:** `spike4-c61b8f9` is console-verified on physical Xbox Series S Dev Mode hardware for desktop GL context creation, clear/present, minimal offscreen and default-FBO draws with the required DXIL runtime, a complete 6758-frame draw loop, input changes, and final-marker/log collection. The user reported **“Dreieck + Farbwechsel”** for this minimal native probe. This is not full Severed Chains rendering or gameplay verification. See the [complete hardware evidence](../docs/console/2026-12-29-spike4-c61b8f9-complete/README.md).

[`spike4-e1bdf4e`](../docs/console/2026-12-29-spike4-e1bdf4e/README.md) isolated the LogicOp stop at `LOGIC-flush-start`. [`spike4-0958e59`](../docs/console/2026-12-29-spike4-0958e59/README.md) then completed on hardware with basic VBO/attributes, adjacency geometry, UBO, R32UI integer texturing, sRGB, input, and a 3993-frame minimal loop all PASS with exact expected pixels. LogicOp remains skipped as `NOT_TESTED`.

`spike4-69c4c93` then completed on physical hardware with the packaged Corretto JVM, both LWJGL native libraries, SDL initialization, a Java-created GL 3.3 Core context, `GL.createCapabilities()`, 60 Java clear/swap frames, and the final combined native+Java marker. The current source advances to the real upstream `GameEngine`, `SdlPlatformManager`, `SdlWindow`, and `GlApi` path. **That real-engine SDL slice is CI-verified only until its own release completes a physical-Xbox run.**

## Why DXIL matters

Earlier builds stopped at the first draw/PSO submission, including a constant-color `gl_VertexID` draw without VBO/attributes. Clear-only default-FBO presentation worked independently. The MSIX lacked `dxil.dll`, which Mesa loads for its D3D12 shader path. Adding the pinned Microsoft-signed DXIL binary changed the identical minimal draw from `B2M-flush-start` to exact-pixel readback, default-FBO draw/present, and a complete draw loop. `dxcompiler.dll` remains optional diagnostics and is not packaged.

The selected renderer path is **Mesa desktop GL on D3D12 with DXIL**, not ANGLE/GLES. This preserves the upstream desktop-GL direction and avoids an unplanned shader-transpilation port.

## Current probe stages

The known-good minimal draw runs first. Each additional feature then has its own stage markers, unbuffered log writes, offscreen FBO, flush/finish, and center-pixel readback. A returned call without the expected pixel is a failure.

| Result keys | Exercise | Expected center pixel / result |
|---|---|---|
| `STAGE_A`, `STAGE_B1`, `B1_PIXEL` | Empty flush and offscreen clear | `25,102,178,255` |
| `STAGE_B2M`, `B2M_PIXEL`, `STAGE_P2` | Known-good minimal `gl_VertexID` draw and default-FBO present | `51,153,204,255` |
| `STAGE_B2`, `STAGE_B2P`, `B2_PIXEL`, `BASIC_VBO` | VAO/VBO, two vertex attributes, basic draw and present | `255,255,255,255` |
| `STAGE_C`, `GEOMETRY_PIXEL` | Geometry shader with `GL_TRIANGLES_ADJACENCY`, six input vertices | `255,255,255,255` |
| `STAGE_D`, `UBO_PIXEL`, `UBO_INDEX` | `std140` uniform block and `glBindBufferBase` tint | `51,153,204,255` |
| `STAGE_INTEGER`, `INTEGER_PIXEL` | `GL_R32UI` / `GL_RED_INTEGER` texture sampled through `usampler2D` | `17,0,0,255` |
| `STAGE_LOGIC_OP`, `LOGIC_OP` | Skipped in current source after the `e1bdf4e` hardware stop | `NOT_TESTED`; previous run stopped at `LOGIC-flush-start` |
| `STAGE_SRGB`, `SRGB_PIXEL`, `SRGB_DEFAULT` | `GL_SRGB8_ALPHA8` offscreen target with `GL_FRAMEBUFFER_SRGB`, plus default-framebuffer capability; runs after the minimal loop | `188,137,225,255`; default capability logged separately |

`SHADER_BASIC`, `GEOMETRY_SHADER`, `UBO`, `INTEGER_TEXTURE`, `LOGIC_OP`, and `SRGB` summarize their respective stages. Detailed errors remain in the stage keys and `scuwpp.log`. Independent features continue after ordinary GL errors; a native hang or crash leaves `FRAME_STAGE` at the last reached operation.

After the basic/geometry/UBO/integer stages, the known-good minimal draw currently runs a **3-second** controller-responsive loop while the Java handoff is being diagnosed; the normal autoloop still allows 90 seconds for setup and log collection. The experimental sRGB stage runs afterward; `MINIMAL-loop-complete` and the final frame count are written first. `INPUT=PASS` requires an observed input change; `CONNECTED` only means a gamepad exists.

## Java LWJGL integration slice

After the native sRGB stage, `runGlProbe` cleans up the native SDL window/context and starts the packaged Corretto JVM through JNI before returning from the SDL app callback. This placement is required by SDL3-UWP non-XAML: `CoreApplication::Run()` invokes the callback inside `SDL_WinRTApp::Run()` and does not reliably return to code after `SDL_RunApp`. The console-verified `69c4c93` slice invoked the original `scuwpp.SdlSmoke`, which followed upstream's basic sequence with a hidden GL 3.3 Core window and 60 clear/swap frames. The current `scuwpp.EngineSdlSmoke` instead runs the real headless `GameEngine.start()`, then the actual upstream `SdlPlatformManager`, `SdlWindow`, and `GlApi`, with an original clear callback and frame counter. It still uses no game assets, upstream shaders, disc extraction, audio, or full `RenderEngine.init()`.

Java stages and full exception stack traces are appended to `scuwpp-gl-result.txt`; LWJGL loader diagnostics go to unbuffered `stderr.log`. Success requires `GL_CAPABILITIES=PASS OpenGL33=true`, `SWAP_FRAMES=60`, and `SCUWPP-SDL-JAVA-PASS`. The final automation marker is emitted only after the Java probe passes, so a JVM/LWJGL failure cannot inherit the native run's success.

All probe shaders, geometry, and Java smoke code are original minimal test code. The package now contains the pinned Severed Chains engine classes and allowlisted runtime JARs under AGPLv3, with the corresponding upstream commit, SCUWPP patches, and license notices under `licenses/Engine`; it contains no game shaders, disc images, extracted assets, or mods. LWJGL and Corretto legal notices are included under `licenses/`.

## Renderer probe mode (current default)

`scuwpp.EngineSdlSmoke` now selects its mode from `LocalState\scuwpp-probe-mode.txt` **before** the `GameEngine` class initializes (the platform manager is a static final chosen at class init, so the mode cannot be changed later in the same JVM):

- No file (default): `render` mode — real upstream `RenderEngine.init()` + `GPU.init()` on the real SDL window via the new `GameEngine.startRendererProbe()` hook (`engine/patches/scuwpp-renderer-probe.patch`).
- File content `sdl`: the previous `850ef80` flow (headless `GameEngine.start()` plus separate real `SdlPlatformManager`/`SdlWindow`/`GlApi` clear loop) is preserved unchanged as a fallback.

`render` mode writes these markers to `scuwpp-gl-result.txt` and `stderr.log`:

- `SCUWPP-PATH-*` — path canary: what NIO actually resolves `gfx/fonts/default.json`, `isos`, etc. against (validates `-Duser.dir` handling on Windows/UWP).
- `SCUWPP-ASSET EXISTS/MISSING <file> -> <absolute path>` and `SCUWPP-ASSET-SCAN missing=N total=14` — provisioning scan before engine start.
- `SCUWPP-RENDER-STAGE platform-init/mods/renderer-init/gpu-init/run/complete` — bootstrap stages.
- `SCUWPP-SHADER-LOAD/COMPILE/LINK ...` (from the patched `GlShader`, in `engine.log` and `stderr.log`) — per-file compile status and info log, per-program link status and info log. The `engine.log` copies were added after `467d2b9` showed that Java `System.err` is not reliably captured by the native stderr redirection on UWP.
- `SCUWPP-RENDER-INIT-PASS`, `SCUWPP-RENDER-FIRST-FRAME-CALLBACK`, `SCUWPP-RENDER-FRAMES=<n>` every 120 frames, `SCUWPP-RENDER-READBACK pixel=r,g,b,a glError=n` (first-frame backbuffer readback after the upstream frame handler), `SCUWPP-RENDER-FRAMES-TOTAL=<n>`, `SCUWPP-RENDER-PASS` / `SCUWPP-RENDER-FAIL <throwable + stack>`.

The probe keeps the window up for ~70 seconds so the autoloop screenshots at 20 s and 60 s capture it.

### Required user-provisioned runtime files

`RenderEngine.init()` loads upstream runtime files by relative path. They are **not** in the repo or MSIX (project rule); the user must copy them from their own Severed Chains checkout (`f69e899`) into the package `LocalState` (e.g. via Device Portal file explorer), preserving relative paths:

```text
gfx\fonts\default.json
gfx\fonts\default.png
gfx\shaders\simple.vsh      gfx\shaders\simple.fsh
gfx\shaders\copy.vsh        gfx\shaders\copy.fsh
gfx\shaders\post.vsh        gfx\shaders\screen.fsh
gfx\shaders\standard.vsh    gfx\shaders\standard.fsh
gfx\shaders\tmd.vsh         gfx\shaders\tmd.gsh   gfx\shaders\tmd.fsh
gfx\shaders\battle_tmd.vsh  gfx\shaders\battle_tmd.fsh
```

Without them the probe still runs and reports every missing file plus the exact first failure (`SCUWPP-SHADER-LOAD gfx/shaders/simple.vsh` → `NoSuchFileException`), which is the intended R0/R1 hardware data point. With them, acceptance requires `SCUWPP-RENDER-INIT-PASS` + first-frame callback + readback + screenshots; until a human confirms visible output, the run is not claimed as visible game rendering.

### Verification status of this mode

- **Linux-verified** (Xvfb + Mesa llvmpipe OpenGL 4.5 Core, Corretto 25.0.5.1.2, host-equivalent JVM flags `--add-opens java.base/java.util` etc.): all six upstream shader programs compile and link (Simple, Copy, Post, Standard, TMD with geometry shader, Battle TMD), `SCUWPP-RENDER-INIT-PASS`, 4173 frames in 70 s, readback `pixel=0,0,0,255 glError=0` (black is expected with no game content loaded), `SCUWPP-RENDER-PASS`, clean shutdown. Missing-asset run fails cleanly at `simple.vsh` with the full marker set. Legacy `sdl` mode re-verified PASS. The Linux rehearsal also confirmed the host's existing `--add-opens=java.base/java.util=ALL-UNNAMED` flag is required (`legend.core.Sort` reflects on `java.util.TimSort`) — the host already passes it.
- **Windows CI:** build/javac/pack/sign + asset scans (see below).
- **Physical Xbox:** `467d2b9` completed R0/R1 on hardware: the path canary resolved all relative NIO paths to the package `LocalState`, real platform/mod/window/`GlApi` initialization passed, and the asset scan reported all 14 required files missing. `RenderEngine.init()` then exited cleanly at the first absent shader; no upstream shader compilation or engine frame is claimed yet. See [`docs/console/2026-12-29-spike4-467d2b9-renderer-probe`](../docs/console/2026-12-29-spike4-467d2b9-renderer-probe/README.md). Full renderer init and frames remain pending until the user provisions the runtime files. `850ef80` remains the latest console-verified complete Java slice.

## Deploy and run

The normal path is the Homedroid `sc-console` Spike-4 autoloop. It watches non-draft `spike4-<shortsha>` releases, verifies asset digests, installs the framework/MSIX, launches only the target app, captures screenshots, and retrieves logs. Screenshot RPC errors are recorded without aborting the remaining schedule or log pull; installation, launch, log-pull, missing-result, and missing-final-marker errors remain fatal.

For manual deployment, download from the release:

1. `Microsoft.VCLibs.140.00_..._x64__8wekyb3d8bbwe.appx`
2. `SCUWPP-dev.cer`
3. `SCUWPPGLProbe.msix`

Install the VCLibs framework first, trust the development certificate, then install the MSIX through Device Portal. If VCLibs returns `0x80073D02` because Dev Home holds it, the autoloop skips that framework redeploy and verifies final main-package registration. Do not kill Dev Home, Xbox.IdleScreen, the dashboard, or unrelated games.

Launch **SCUWPP GL Probe**. During the final loop, watch for the color changes and operate the left stick/buttons. Report what is actually visible; a returned `Present`, a frame count, or automation `ok=true` alone is not proof of visible output or feature correctness.

## Logs and interpretation

From `LocalState` of the package beginning with `BrookLP-hub.SCUWPPGLProbe`:

- `scuwpp.log`
- `scuwpp-gl-result.txt`
- `scuwpp-gl-extensions.txt`
- `stderr.log` (unbuffered native diagnostics when redirection succeeds)

The final marker begins with:

```text
=== SCUWPP Spike 4 GL end:
```

Automation `ok=true` means installation, launch, log retrieval, required result files, and the final marker completed. It does **not** mean every feature passed; read the individual values in the final marker and `scuwpp-gl-result.txt`.

## Verification labels

- **Inspected:** upstream renderer calls, pinned SDL/Mesa/DXIL/LWJGL/Corretto artifacts, imports, and package contents.
- **CI-verified:** Windows CI compiles Java and C++, packs, signs, hash-checks dependencies, verifies Microsoft signatures, rejects native binaries inside Java JARs, and scans the MSIX for prohibited assets.
- **Console-verified:** `0958e59` verified the enabled native stages; LogicOp remains untested after its isolated hang. `69c4c93` verified the Java/LWJGL SDL slice on hardware. The newer real-engine `EngineSdlSmoke` slice remains unverified on hardware until its own release completes a console run.

No Tiramisu code or runtime is used. No `veroxsity/JavaUWP` code is copied. Third-party binaries are downloaded and SHA-256 checked by CI; SDL/Mesa/DXIL/LWJGL/Corretto notices are packaged under `licenses/`.
