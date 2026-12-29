# Spike 4 `e1bdf4e` — desktop-GL feature probe

**Verification: physical Xbox Series S Dev Mode hardware, 2026-12-29.** Basic VBO/attributes, adjacency geometry, UBO, and R32UI integer texturing passed with exact expected pixels. The run then stopped making progress at `LOGIC-flush-start`; sRGB, the render loop, and final-marker completion were not reached.

- Release: `spike4-e1bdf4e`, package `0.1.13.0`.
- MSIX SHA-256: `baeb5c14f4c2f9a14bb8f9542475e707aa8396c10cb559184aed550e7d336fd0`.
- Windows CI run: `52458124248` (successful build, package, sign, asset scan, and release).
- Release published: `2026-12-29T05:40:39Z`.
- Automatic selection: `2026-12-29T05:44:25.302Z`; launch: `2026-12-29T05:44:42.951Z`.
- Automation result: `2026-12-29T05:46:19.688Z`, `ok=false` because the final marker was absent.
- Homedroid evidence: `XboxLogs/2026-12-29T05-46-19-395Z/`.
- Package inspection: 28 ZIP entries, no corrupt entry, required SDL/Mesa/DXIL/license files present, no prohibited game assets.

## Console-verified feature results

| Feature | Exact hardware result |
|---|---|
| Minimal reference | `STAGE_B2M=PASS`, `B2M_PIXEL=51,153,204,255`, `STAGE_P2=PASS` |
| Basic VAO/VBO and attributes | `BASIC_VBO=PASS`, `STAGE_B2=PASS`, `B2_PIXEL=255,255,255,255` |
| Basic default-FBO draw/present | `STAGE_B2P=PASS` |
| Geometry shader | `STAGE_C=PASS`, `GEOMETRY_PIXEL=255,255,255,255`; `GL_TRIANGLES_ADJACENCY` with six vertices |
| Uniform buffer | `UBO_INDEX=0`, `STAGE_D=PASS`, `UBO_PIXEL=51,153,204,255` |
| Integer texture | `INTEGER_FORMAT=R32UI`, `INTEGER_UNIFORM=0`, `STAGE_INTEGER=PASS`, `INTEGER_PIXEL=17,0,0,255` |
| Default-framebuffer sRGB capability | `SRGB_DEFAULT=1`; no sRGB draw was reached |

The context remained `GL_VERSION=4.6 (Core Profile) Mesa 26.3.1 (git-f7979bc051)` on `D3D12 (SraKmd_arden)`, with `DXIL_LOAD=PASS gle=0` and no missing base/feature entry points.

## LogicOp stop

The last successive log markers are:

```text
FRAME_STAGE=LOGIC-clear-start
FRAME_STAGE=LOGIC-clear-returned
LOGIC_OP_ENABLED=1
FRAME_STAGE=LOGIC-draw-start
FRAME_STAGE=LOGIC-draw-returned
FRAME_STAGE=LOGIC-flush-start
```

No later marker, final marker, or `UNHANDLED_EXCEPTION` appears. `stderr.log` is empty. Automation stopped the target after its normal run window, so the evidence is consistent with a hang during the first LogicOp draw submission/flush; it does not identify the internal D3D12 cause. `LOGIC_OP` and `STAGE_LOGIC_OP` remain `NOT_TESTED`, not PASS.

The raw result still contains the initial `DRAW_LOOP=0` because termination happened before the post-feature status update. The completed `STAGE_B2M` and `STAGE_P2` records are the authoritative minimal-draw results for this run. Later source records `DRAW_LOOP` before entering additional feature stages.

Two screenshots were captured by automation, but their visual content was not independently analyzed. `INPUT=NOT_TESTED`, no render-loop frame count was reached, and this run is not a visible-output, full-engine, or gameplay claim.

## Follow-up in source

The next build records the known LogicOp stage as skipped/`NOT_TESTED` rather than repeating the same submission. It also moves the experimental sRGB draw after the 45-second minimal loop and writes `MINIMAL-loop-complete` first, preserving frames/input evidence even if sRGB subsequently stops. This is a diagnostic scope change based on the hardware log, not a claim that LogicOp or sRGB works.
