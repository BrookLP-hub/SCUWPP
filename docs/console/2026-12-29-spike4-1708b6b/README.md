# Spike 4 `1708b6b` — clear-only presentation passes

**Verification: physical Xbox Series S Dev Mode hardware, 2026-12-29.**

- Release: `spike4-1708b6b`, package `0.1.11.0`.
- MSIX SHA-256: `6849ce949eba1a92200f86f807ba57abe55c95a1686d7a8cc23221a2ba452763`.
- Windows CI run: `52454938352` (build, pack, sign, asset scan and release passed).
- Automatic selection/run: `2026-12-29T05:19:39.282Z`.
- Homedroid evidence: `XboxLogs/2026-12-29T05-19-38-957Z/`.
- Screenshots (not visually inspected here): `XboxLogs/scuwpp-spike4-1708b6b-1798521501658.png` and `XboxLogs/scuwpp-spike4-1708b6b-1798521541941.png`.

## Hardware result

- `STAGE_A=PASS` and `STAGE_B1=PASS`; `B1_PIXEL=25,102,178,255`.
- `STAGE_P0=PASS` and `STAGE_P1=PASS`: two default-FBO clear/flush/finish/`SDL_GL_SwapWindow` cycles returned successfully.
- `PRESENT=PASS`, `FRAME_STAGE=frame-1-complete`, and `FRAMES=6758`: the clear-only loop completed with a full final marker.
- `GAMEPADS=1`, `INPUT=CONNECTED`: a controller was present, but no deliberate input-changing visual test was confirmed.
- `stderr.log` is empty. The two captured PNGs are each 8623 bytes and have not been visually inspected; API presentation is not being claimed as visible output.

Exact final marker:

```text
=== SCUWPP Spike 4 GL end: context=PASS present=PASS clear-only=1 basic=NOT_TESTED geometry=NOT_TESTED ubo=NOT_TESTED integer=NOT_TESTED logicop=NOT_TESTED srgb=NOT_TESTED input=CONNECTED frames=6758 (native probe; not engine rendering) ===
```

## Interpretation

Default-FBO clear and the tested presentation path work independently of the earlier draw failure. Together with `3183a04` and `fd452ab`, this localizes the previous stop to the first draw/PSO submission rather than the default framebuffer or swapchain.

The next build adds the previously missing, Microsoft-signed `DXIL.dll` dependency identified from the UWP reference material, then repeats the minimal offscreen draw and adds a minimal default-FBO draw/present test. If those pass, the same build runs a draw loop with controller-dependent background colors. This is a targeted dependency comparison, not a claim that DXIL is already proven to fix the hardware failure.
