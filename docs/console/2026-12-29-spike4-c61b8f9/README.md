# Spike 4 `c61b8f9` — DXIL minimal draw/present passes (partial run)

**Verification: physical Xbox Series S Dev Mode hardware, 2026-12-29. The original run was stopped by automation after 20 seconds; it is not a complete-run or visible-output claim.**

> **Follow-up:** A later automatic run of the same MSIX completed with `ok=true`, two screenshots, `INPUT=PASS`, `FRAMES=6758`, and a final marker. See [complete-run evidence](../2026-12-29-spike4-c61b8f9-complete/README.md). The user also reported **“Dreieck + Farbwechsel”** for the minimal native probe; this is a user observation limited to that probe, not full-game rendering verification. The original partial-run log below is unchanged.

- Release: `spike4-c61b8f9`, package `0.1.12.0`.
- MSIX SHA-256: `a190b0408b61d13de6af805b4a2fdcb30acb6df1fee0fc98fa5e23db1239dc38`.
- Windows CI run: `52455911893` (build, DXIL hash/signature verification, pack, sign, asset scan and release passed).
- Automatic selection: `2026-12-29T05:24:40.061Z`; launch: `2026-12-29T05:25:00.759Z`.
- Homedroid evidence: `XboxLogs/2026-12-29T05-25-28-071Z/`.
- No screenshot was captured. The first screenshot request failed with HTTP 500 / `0x800706BE`; automation stopped the target app and marked the tag for retry.

## Hardware result

- `DXIL_LOAD=PASS gle=0`; the pinned Microsoft-signed DLL is present and loads.
- `STAGE_A=PASS`, `STAGE_B1=PASS`, `B1_PIXEL=25,102,178,255`.
- `STAGE_P0=PASS`, `STAGE_P1=PASS`: default-FBO clear/present works.
- `SHADER_MINIMAL=LINKED`, then `STAGE_B2M=PASS`: the same constant-color `gl_VertexID` draw that stopped at `B2M-flush-start` in `fd452ab` now completes flush, finish and readback.
- `B2M_PIXEL=51,153,204,255`: exact expected offscreen pixel.
- `STAGE_P2=PASS`: minimal default-FBO draw, flush, finish and `SDL_GL_SwapWindow` all return.
- `PRESENT=PASS`, `SHADER_MINIMAL=PASS`, `CLEAR_ONLY=0`, `DRAW_LOOP=1`, `FRAME_STAGE=frame-1-complete`.
- The draw loop reached `FRAMES=1800` at `21:25:20.519`, with `GAMEPADS=1` and `INPUT=CONNECTED`.
- `stderr.log` is empty and there is no application exception in the log. There is no final marker because automation stopped the app after the screenshot failure.

## Comparison and interpretation

Without DXIL, `fd452ab` stopped at `B2M-flush-start`. With DXIL, the identical minimal shader/draw path passes offscreen and on the default framebuffer. This is strong hardware evidence that the missing DXIL runtime dependency caused the earlier draw/PSO stop. It is not yet proof of visible television output, a complete 75-second run, deliberate controller-driven visual changes, full Severed Chains shaders, or gameplay.

The next evidence needed is a complete automatic run with screenshots and a human report of what is actually visible while buttons/stick are operated. A screenshot infrastructure failure must not be misreported as a renderer failure.
