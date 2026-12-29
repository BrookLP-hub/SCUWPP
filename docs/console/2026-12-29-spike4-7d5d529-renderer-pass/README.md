# Spike 4 `7d5d529` — provisioned RenderEngine pass

**Verification: [Xbox] physical Xbox Series S, Developer Mode, 2026-12-29 08:07–08:10 UTC.** This is a real upstream `RenderEngine.init()` / frame-loop result, not only the native clear probe. It is **not** evidence of a visible game, ROM extraction, or gameplay.

## Runtime provisioning

`sc-console` PR #61 was merged as `d18c3dee31d9655dd9a906e95fbf6c8f27554deb` and redeployed. Its one-shot job inventoried these four installed packages:

| Display name | Live package full name | Role |
|---|---|---|
| SCUWPP Probe | `SCUWPP.Probe_0.1.0.9_x64__jgt2thyfy5ex2` | Old native WP1 probe |
| SCUWPP Spike 1 | `BrookLP-hub.SCUWPPSpike1_0.1.39.0_x64__khq91b3d51dba` | JVM/headless Spike 1 |
| SCUWPP Audio Probe | `BrookLP-hub.SCUWPPAudioProbe_0.1.6.0_x64__khq91b3d51dba` | Isolated OpenAL probe |
| **SCUWPP GL Probe** | **`BrookLP-hub.SCUWPPGLProbe_0.1.23.0_x64__khq91b3d51dba`** | **Current renderer/engine target** |

Only GL Probe was modified. The job transferred two font files and 13 desktop shader files into its `LocalState\gfx`; every file matched the pinned `f69e89944bf299c98938e96949c3c6f362853d94` SHA-256 both before upload and after readback from the Xbox (`verified=15`). The files are runtime data on the console, not files in this repository or the MSIX. See `runtime-provision-result.json`.

The live `isos` listing was empty. No disc image was transferred or tested.

## Real renderer result

Release `spike4-7d5d529`, package `0.1.23.0`, finished with automation `ok=true` at `2026-12-29T08:10:52.597Z`.

Key markers from `scuwpp-gl-result.txt`:

```text
SCUWPP-ASSET-SCAN missing=0 total=14
SCUWPP-RENDER-STAGE platform-init
SCUWPP-RENDER-STAGE mods
SCUWPP-RENDER-STAGE renderer-init
SCUWPP-RENDER-STAGE gpu-init
SCUWPP-RENDER-INIT-PASS
SCUWPP-RENDER-STAGE run
SCUWPP-RENDER-FIRST-FRAME-CALLBACK
SCUWPP-RENDER-WINDOW 2560x1440
SCUWPP-RENDER-READBACK pixel=0,0,0,255 glError=0
SCUWPP-RENDER-STAGE complete
SCUWPP-RENDER-FRAMES-TOTAL=4159
SCUWPP-RENDER-PASS
SCUWPP-SDL-HOST-PASS
```

The scan covers 14 files; `gfx/fonts/default.png` was additionally transferred and hash-verified but is not yet included in that Java scan.

`engine.log` records successful compilation and linking (`status=1`) for all six upstream programs:

- Simple
- Copy
- Post
- Standard
- TMD, including `tmd.gsh` geometry shader type `36313`
- Battle TMD, including its geometry shader

It also records the real mods `lod`, `turn_order`, and `lod_core`, an Xbox One Game Controller connection, and an axis event. These do not prove a deliberate controller response in gameplay or physical rumble.

Final native/host marker in `scuwpp.log`:

```text
00:10:21.215 === SCUWPP Spike 4 GL end: native-complete=PASS java-sdl=PASS ===
```

## Automation evidence

The new two-second result polling was active during the run. Before launch, the runner removed two stale generated result files. The successful tag became `completedTag=spike4-7d5d529`; release polling is now one minute.

Raw logs: `/storage/emulated/0/XboxLogs/2026-12-29T08-10-52-050Z/`.

Screenshots captured by automation (phone paths, not committed here):

- `/storage/emulated/0/XboxLogs/scuwpp-spike4-7d5d529-1798531773490.png` at 20 s
- `/storage/emulated/0/XboxLogs/scuwpp-spike4-7d5d529-1798531814890.png` at 60 s

## Limits and warnings

- The black 1×1 readback is expected without game content and is **not** visible-output proof. Independent screenshot review or human TV confirmation is still required.
- No ISO/BIN/CUE was present; runtime extraction, title screen, New Game, and gameplay remain untested.
- `SDL error (SetWindowPosition): That operation is not supported` remains nonfatal.
- `stderr.log` contains only the known nonfatal OpenJDK `kernel32.dll` OS-version warning.
- LogicOp remains `NOT_TESTED`; no LogicOp conclusion is changed by this run.
- Audio, audible output, physical rumble, desktop-mod compatibility, and memory/performance under game load remain separate milestones.
