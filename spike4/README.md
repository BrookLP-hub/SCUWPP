# SCUWPP Spike 4 — SDL3-UWP + Mesa desktop GL

**Current status:** `spike4-7d5d529` is console-verified on physical Xbox Series S Dev Mode hardware for hash-verified runtime provisioning, all six upstream shader programs, full `RenderEngine.init()`/`GPU.init()`, and 4159 real renderer frames ending in `SCUWPP-RENDER-PASS`. The black readback and missing disc content mean this is **not** visible-game, title-screen, or gameplay proof. See the [renderer-pass evidence](../docs/console/2026-12-29-spike4-7d5d529-renderer-pass/README.md).

Earlier, `spike4-c61b8f9` verified the minimal native DXIL draw/present path and a 6758-frame loop; the user reported **“Dreieck + Farbwechsel”** for that minimal probe only. See the [complete native hardware evidence](../docs/console/2026-12-29-spike4-c61b8f9-complete/README.md).

[`spike4-e1bdf4e`](../docs/console/2026-12-29-spike4-e1bdf4e/README.md) isolated the LogicOp stop at `LOGIC-flush-start`. [`spike4-0958e59`](../docs/console/2026-12-29-spike4-0958e59/README.md) then completed on hardware with basic VBO/attributes, adjacency geometry, UBO, R32UI integer texturing, sRGB, input, and a 3993-frame minimal loop all PASS with exact expected pixels. LogicOp remains skipped as `NOT_TESTED`.

`spike4-69c4c93` then completed on physical hardware with the packaged Corretto JVM, both LWJGL native libraries, SDL initialization, a Java-created GL 3.3 Core context, `GL.createCapabilities()`, 60 Java clear/swap frames, and the final combined native+Java marker. `spike4-850ef80` then console-verified the real upstream `GameEngine`, `SdlPlatformManager`, `SdlWindow`, and `GlApi` path; `spike4-7d5d529` advanced that same path through full renderer initialization and real renderer frames.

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

After the native sRGB stage, `runGlProbe` cleans up the native SDL window/context and starts the packaged Corretto JVM through JNI before returning from the SDL app callback. This placement is required by SDL3-UWP non-XAML: `CoreApplication::Run()` invokes the callback inside `SDL_WinRTApp::Run()` and does not reliably return to code after `SDL_RunApp`. The console-verified `69c4c93` slice invoked the original `scuwpp.SdlSmoke`, which followed upstream's basic sequence with a hidden GL 3.3 Core window and 60 clear/swap frames. `scuwpp.EngineSdlSmoke` now defaults to the real upstream renderer path described below, using runtime-provisioned upstream shaders but no disc content or audio. Its legacy `sdl` mode preserves the earlier real headless `GameEngine.start()` plus `SdlPlatformManager`/`SdlWindow`/`GlApi` clear-loop fallback.

Java stages and full exception stack traces are appended to `scuwpp-gl-result.txt`; LWJGL loader diagnostics go to unbuffered `stderr.log`. Success requires `GL_CAPABILITIES=PASS OpenGL33=true`, `SWAP_FRAMES=60`, and `SCUWPP-SDL-JAVA-PASS`. The final automation marker is emitted only after the Java probe passes, so a JVM/LWJGL failure cannot inherit the native run's success.

All probe shaders, geometry, and Java smoke code are original minimal test code. The package now contains the pinned Severed Chains engine classes and allowlisted runtime JARs under AGPLv3, with the corresponding upstream commit, SCUWPP patches, and license notices under `licenses/Engine`; it contains no game shaders, disc images, extracted assets, or mods. LWJGL and Corretto legal notices are included under `licenses/`.

## Renderer probe mode (current default)

`scuwpp.EngineSdlSmoke` now selects its mode from `LocalState\scuwpp-probe-mode.txt` **before** the `GameEngine` class initializes (the platform manager is a static final chosen at class init, so the mode cannot be changed later in the same JVM):

- No file (default): `render` mode — real upstream `RenderEngine.init()` + `GPU.init()` on the real SDL window via the new `GameEngine.startRendererProbe()` hook (`engine/patches/scuwpp-renderer-probe.patch`).
- File content `sdl`: the previous `850ef80` flow (headless `GameEngine.start()` plus separate real `SdlPlatformManager`/`SdlWindow`/`GlApi` clear loop) is preserved unchanged as a fallback.
- File content `boot`: the real `GameEngine.start()` / `Unpacker.unpack()` / `ScriptPatcher` path with stage markers, real Opus XA conversion, and the upstream title state. This mode is described below.

`render` mode writes these markers to `scuwpp-gl-result.txt` and `stderr.log`:

- `SCUWPP-PATH-*` — path canary: what NIO actually resolves `gfx/fonts/default.json`, `isos`, etc. against (validates `-Duser.dir` handling on Windows/UWP).
- `SCUWPP-ASSET EXISTS/MISSING <file> -> <absolute path>` and `SCUWPP-ASSET-SCAN missing=N total=15` — provisioning scan before engine start, including both default font files.
- `SCUWPP-RENDER-STAGE platform-init/mods/renderer-init/gpu-init/run/complete` — bootstrap stages.
- `SCUWPP-SHADER-LOAD/COMPILE/LINK ...` (from the patched `GlShader`, in `engine.log` and `stderr.log`) — per-file compile status and info log, per-program link status and info log. The `engine.log` copies were added after `467d2b9` showed that Java `System.err` is not reliably captured by the native stderr redirection on UWP.
- `SCUWPP-RENDER-INIT-PASS`, `SCUWPP-RENDER-FIRST-FRAME-CALLBACK`, `SCUWPP-RENDER-FRAMES=<n>` every 120 frames, `SCUWPP-RENDER-READBACK pixel=r,g,b,a glError=n` (first-frame backbuffer readback after the upstream frame handler), `SCUWPP-RENDER-FRAMES-TOTAL=<n>`, `SCUWPP-RENDER-PASS` / `SCUWPP-RENDER-FAIL <throwable + stack>`.

The probe keeps the window up for ~70 seconds so the autoloop screenshots at 20 s and 60 s capture it.

### Required user-provisioned runtime files

`RenderEngine.init()` loads upstream runtime files by relative path. They are **not** in the repo or MSIX (project rule). The deployed `sc-console` PR #61 job provisions the exact `f69e899` set into **SCUWPP GL Probe** (`BrookLP-hub.SCUWPPGLProbe_0.1.23.0_x64__khq91b3d51dba` at the tested release) with SHA-256 verification before upload and after Xbox readback. A manual alternative is to copy them from the user's own Severed Chains checkout into that package's `LocalState`, preserving these relative paths:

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

A full Android installation does not provision these Xbox files: Android extracts into app-private `filesDir`, not public Documents or UWP `LocalState`. Its APK contains ten byte-identical files but five Android-modified shaders plus separate GLES `.gles` assets, so it is not a substitute for the pinned desktop set.

Without them the probe still runs and reports every missing file plus the exact first failure (`SCUWPP-SHADER-LOAD gfx/shaders/simple.vsh` → `NoSuchFileException`), which is the intended R0/R1 hardware data point. With them, acceptance requires `SCUWPP-RENDER-INIT-PASS` + first-frame callback + readback + screenshots; until a human confirms visible output, the run is not claimed as visible game rendering.

### Verification status of this mode

- **Linux-verified** (Xvfb + Mesa llvmpipe OpenGL 4.5 Core, Corretto 25.0.5.1.2, host-equivalent JVM flags `--add-opens java.base/java.util` etc.): all six upstream shader programs compile and link (Simple, Copy, Post, Standard, TMD with geometry shader, Battle TMD), `SCUWPP-ASSET-SCAN missing=0 total=15`, `SCUWPP-RENDER-INIT-PASS`, 4190 frames in 70 s, readback `pixel=0,0,0,255 glError=0` (black is expected with no game content loaded), `SCUWPP-RENDER-PASS`, clean shutdown. Missing-asset run fails cleanly at `simple.vsh` with the full marker set. Legacy `sdl` mode re-verified PASS. The Linux rehearsal also confirmed the host's existing `--add-opens=java.base/java.util=ALL-UNNAMED` flag is required (`legend.core.Sort` reflects on `java.util.TimSort`) — the host already passes it.
- **Windows CI:** build/javac/pack/sign + asset scans (see below).
- **Physical Xbox:** `467d2b9` completed R0/R1 with the LocalState path canary and a controlled missing-shader stop. After external hash-verified provisioning, `7d5d529` reported `missing=0 total=14` (the scan gained `default.png` afterward, making the current total 15), compiled/linked all six upstream shader programs, completed full renderer/GPU init, and finished 4159 real frames with `SCUWPP-RENDER-PASS` and `SCUWPP-SDL-HOST-PASS`. Readback was `pixel=0,0,0,255 glError=0`; visible game output and ROM boot remain unclaimed. See [`467d2b9`](../docs/console/2026-12-29-spike4-467d2b9-renderer-probe/README.md) and [`7d5d529`](../docs/console/2026-12-29-spike4-7d5d529-renderer-pass/README.md).

## Boot probe mode

`boot` calls the real `GameEngine.start()` directly. The unpack thread runs the real `Unpacker.unpack()` and `ScriptPatcher`; the renderer runs the real loading path and queues the upstream title state after loading. Updater, Discord, the FFmpeg intro and the opening FMV are explicitly disabled **only for this probe** and logged as skipped. In the current audio-integration source, OpenAL and the legacy sound thread are enabled by default; an empty `LocalState\scuwpp-audio-disabled.txt` restores the proven silent fallback. Opus always remains enabled because XA conversion during extraction requires it. The pinned LWJGL 3.4.3 `opus.dll` is packaged with SHA-256 checks and its Opus/Opusfile BSD notices; `SCUWPP-BOOT-OPUS-PASS` performs a real 960-sample encode before engine start.

The native host now calls `SetCurrentDirectoryW(LocalState)` before `JNI_CreateJavaVM` and records `SCUWPP-SDL-HOST-CWD-SET`. Microsoft documents this API for UWP. This is required in addition to `-Duser.dir`: Linux rehearsal showed that NIO found the runtime while `RandomAccessFile` and STB still used the process CWD and could not open the disc or icon. With the process CWD set to the same runtime directory, those accesses succeeded.

## Engine audio integration (current source)

The host sets `ALSOFT_DRIVERS=wasapi`, `ALSOFT_LOGLEVEL=4` and `ALSOFT_LOGFILE=LocalState\openal-soft.log`, then preloads `OpenAL.dll` and records `OPENAL_NATIVE_LOAD`. The build compiles the same pinned OpenAL Soft source as the Xbox-proven Spike 5, but as a dynamic WindowsStore/WASAPI DLL with dynamic CRT. CI rejects `WINMM.dll`, checks dynamic CRT imports and required AL/ALC exports, and attaches both `openal-dll-inspection.txt` and the exact `openal-soft-source.tar.gz` corresponding source. LWJGL 3.4.3 loads this single DLL and resolves AL/ALC function pointers; the inspected stock desktop DLL is not packaged.

Before extraction, `SCUWPP-BOOT-OPENAL-ENUM-PASS` checks the real `AudioThread.getDevices()` / LWJGL boundary. The normal engine OpenAL thread and sound thread then start with explicit stage markers. After 120 ready title frames, audio mode keeps the title running for 60 seconds (`SCUWPP-BOOT-AUDIO-LISTEN-BEGIN/END`) before emitting `BOOT-PASS`, so automation cannot stop it before a human listening check. `LocalState\scuwpp-audio-listen-ms.txt` can select 0–120000 ms; 0 restores the immediate pass. [CI/Linux] the null backend enumerated `No Output`, created a context, started the engine OpenAL thread and reached the controlled synthetic-disc timeout; the disable file skipped enumeration and the OpenAL thread. Legacy SDL passed 122 frames and renderer passed 4197 frames. Windows dynamic-build/import checks, the hardware listening window and physical WASAPI/audible output are still pending; `BOOT-PASS` never constitutes a listening confirmation.

The boot scan checks 25 key runtime files and logs every user disc name/size without hashing or packaging it. Stage markers cover platform, mods, config, audio/SPU, renderer/GPU, unpack start/complete/failure, script patching, loading, transition and title stages. Missing runtime files fail before engine start. Fewer than four disc files default to a bounded 20-second wait; `LocalState\scuwpp-boot-timeout-ms.txt` can override the wait from 0 to 3,600,000 ms. The external boot automation allows up to 900 seconds so a long extraction is not killed after the render probe's 90 seconds.

`SCUWPP-BOOT-PASS` requires the real `Ttle` render path with `loadingStage=3`, `menuLoadingStage=3`, textures and fire loaded, followed by 120 title frames and center-pixel readbacks. Silent mode emits the pass immediately; audio mode first completes its configurable listening window. The title remains visible after the marker so automation can screenshot it immediately. This is an engine-level milestone only: visible title output still requires screenshot review and independent human confirmation. `SCUWPP-BOOT-COMPLETE` is written only if the engine later shuts down after that pass; earlier shutdown is `SCUWPP-BOOT-FAIL` with a stack trace.

Current boot verification is **`0f701b9` on physical Xbox hardware**: [CI/Windows] runs `52486618821` and `52486618786` passed; [Xbox] package `0.1.25.0` recognized all four standalone 2352-byte BINs, completed `unpack-complete` and `script-patch-complete`, reached `title-ready`, produced non-black center readbacks `25,16,89,255` with `glError=0`, and finished with `SCUWPP-BOOT-PASS discs=4 frames=2317 titleFrames=120`. The automation captured two screenshots and collected the pass about 65 seconds after launch. Independent human confirmation of the visible title is still pending; gameplay, audible audio, deliberate controller input and rumble are not claimed. See [`docs/console/2026-12-29-spike4-0f701b9-disc-boot/`](../docs/console/2026-12-29-spike4-0f701b9-disc-boot/README.md).

## Deploy and run

The normal path is the Homedroid `sc-console` Spike-4 autoloop. It watches non-draft `spike4-<shortsha>` releases once per minute, verifies asset digests, installs the framework/MSIX, launches only the target app, captures screenshots, and retrieves logs. It polls the active result every two seconds and immediately pulls logs on terminal Java markers instead of waiting for the full window. Screenshot RPC errors remain nonfatal; installation, launch, log-pull, missing-result, and genuine final-marker errors remain fatal.

For manual deployment, download from the release:

1. `Microsoft.VCLibs.140.00_..._x64__8wekyb3d8bbwe.appx`
2. `SCUWPP-dev.cer`
3. `SCUWPPGLProbe.msix`

Install the VCLibs framework first, trust the development certificate, then install the MSIX through Device Portal. If VCLibs returns `0x80073D02` because Dev Home holds it, the autoloop skips that framework redeploy and verifies final main-package registration. Do not kill Dev Home, Xbox.IdleScreen, the dashboard, or unrelated games.

Launch **SCUWPP GL Probe** only for this renderer/engine work; the other three SCUWPP packages are separate targets. Report what is actually visible on the TV and operate the left stick/buttons if requested. A returned `Present`, a frame count, a black readback, or automation `ok=true` alone is not proof of visible output or feature correctness.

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
- **Console-verified:** `0958e59` verified the enabled native stages; LogicOp remains untested after its isolated hang. `69c4c93` verified Java/LWJGL SDL, `850ef80` the real engine SDL path, and `7d5d529` full upstream renderer initialization plus 4159 real renderer frames. Visible game output and ROM boot still require separate evidence.

No Tiramisu code or runtime is used. No `veroxsity/JavaUWP` code is copied. Third-party binaries are downloaded and SHA-256 checked by CI; SDL/Mesa/DXIL/LWJGL/Corretto notices are packaged under `licenses/`.
