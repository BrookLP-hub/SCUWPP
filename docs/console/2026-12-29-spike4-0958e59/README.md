# Spike 4 `0958e59` — complete desktop-GL feature run

**Verification: physical Xbox Series S Dev Mode hardware, 2026-12-29.** The complete automatic run passed every enabled feature probe with exact expected pixels, finished the minimal render/input loop, ran sRGB afterward, and emitted a final marker. LogicOp was deliberately skipped as `NOT_TESTED` because of the preceding isolated flush hang. This is a native platform-probe result, not Severed Chains engine rendering or gameplay.

- Release: `spike4-0958e59`, package `0.1.14.0`.
- MSIX SHA-256: `a5c58c6c13a7983fc0d290862c381ce0924394e184c88d69b50e181fcd7d95aa`.
- Windows CI run: `52459379964` (successful build, package, sign, asset scan, and release).
- Release published: `2026-12-29T05:50:07Z`.
- Automatic selection: `2026-12-29T05:51:20.419Z`; launch: `2026-12-29T05:51:35.394Z`.
- Automation result: `2026-12-29T05:53:11.929Z`, `ok=true`, `completedTag=spike4-0958e59`, `retries=0`.
- Homedroid evidence: `XboxLogs/2026-12-29T05-53-11-560Z/`.
- Package inspection: 28 ZIP entries, no corrupt entry, `assetScan=PASS`, required SDL/Mesa/DXIL/license files present.
- Preceding LogicOp isolation run: historical [`spike4-e1bdf4e` release](https://github.com/BrookLP-hub/SCUWPP/releases/tag/spike4-e1bdf4e).

## Final hardware marker

```text
=== SCUWPP Spike 4 GL end: context=PASS present=PASS clear-only=0 draw-loop=1 basic=PASS geometry=PASS ubo=PASS integer=PASS logicop=NOT_TESTED srgb=PASS input=PASS frames=3993 (native probe; not engine rendering) ===
```

## Exact feature results

| Probe | Hardware evidence |
|---|---|
| Minimal reference | `STAGE_B2M=PASS`, `B2M_PIXEL=51,153,204,255`, `STAGE_P2=PASS`, `SHADER_MINIMAL=PASS` |
| Basic VAO/VBO and attributes | `BASIC_VBO=PASS`, `STAGE_B2=PASS`, `B2_PIXEL=255,255,255,255` |
| Basic default-FBO draw/present | `STAGE_B2P=PASS` |
| Adjacency geometry | `STAGE_C=PASS`, `GEOMETRY_PIXEL=255,255,255,255` |
| Uniform buffer | `UBO_INDEX=0`, `STAGE_D=PASS`, `UBO_PIXEL=51,153,204,255` |
| R32UI integer texture | `INTEGER_FORMAT=R32UI`, `INTEGER_UNIFORM=0`, `STAGE_INTEGER=PASS`, `INTEGER_PIXEL=17,0,0,255` |
| sRGB offscreen draw | `SRGB_SETUP=PASS`, `SRGB_ENABLED=1`, `STAGE_SRGB=PASS`, `SRGB_PIXEL=188,137,225,255` |
| Default-framebuffer sRGB capability | `SRGB_DEFAULT=1` |
| LogicOp | `LOGIC_OP=NOT_TESTED`; stage explicitly records the skip after `e1bdf4e` stopped at `LOGIC-flush-start` |

The context was `GL_VERSION=4.6 (Core Profile) Mesa 26.3.1 (git-f7979bc051)` on `D3D12 (SraKmd_arden)`, with `DXIL_LOAD=PASS gle=0` and no missing base/feature entry points.

## Loop, input, and automation

- `DRAW_LOOP=1`, `CLEAR_ONLY=0`, `PRESENT=PASS`, `FRAME_STAGE=complete`.
- `FRAMES=3993` after the 45-second minimal loop.
- `GAMEPADS=1`, `INPUT=PASS`; the log contains multiple observed analog input changes.
- `MINIMAL-loop-complete` was written before the sRGB compile/draw, preserving loop evidence independently.
- Two scheduled screenshots were captured. Their visual content was not independently analyzed.
- `stderr.log` is empty.
- Both required result files and `scuwpp.log` were retrieved; automation sent its completion summary.

The earlier user report of **“Dreieck + Farbwechsel”** applies to the minimal native probe, not to full Severed Chains rendering. This run does not verify commercial disc extraction, real engine shaders/meshes, audio, rumble, mods, or gameplay.

## Retained files and integration boundary

The cleaned tree retains this README and `scuwpp-gl-result.txt`; complete raw logs remain attached to the historical tag/release.

The enabled native platform path was subsequently used for real-renderer integration. LogicOp remains a separate known driver-path issue and is not claimed to work. No LogicOp submission was made in this run.
