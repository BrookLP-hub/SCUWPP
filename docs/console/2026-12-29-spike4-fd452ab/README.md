# Spike 4 `fd452ab` — minimal draw also stops at flush

**Verification: physical Xbox Series S Dev Mode hardware, 2026-12-29.**

- Release: `spike4-fd452ab`, package `0.1.10.0`.
- MSIX SHA-256: `ea75f35d51bc21b6e7e5caf5f2a4cfdce602a315cbdf5833655498276ff3494b`.
- Windows CI run: `52454053366` (build, pack, sign, asset scan and release passed).
- Automatic selection: `2026-12-29T05:10:51.576Z`; launch: `2026-12-29T05:11:06.417Z`.
- Homedroid evidence: `XboxLogs/2026-12-29T05-12-42-741Z/`.
- Screenshots (not visually inspected here): `XboxLogs/scuwpp-spike4-fd452ab-1798521086421.png` and `XboxLogs/scuwpp-spike4-fd452ab-1798521126826.png`.

## Hardware result

- `STAGE_A=PASS`: empty flush returns.
- `STAGE_B1=PASS`, `B1_PIXEL=25,102,178,255`: offscreen clear, flush, finish and readback return with the expected pixel.
- `SHADER_MINIMAL=LINKED`: the constant-color `gl_VertexID` program compiles and links.
- B2M uses no vertex buffer and no vertex attributes. Its clear and `glDrawArrays` return, but the last persistent state is `FRAME_STAGE=B2M-flush-start`.
- `STAGE_B2M`, B2, B2P, C and D are `NOT_TESTED`; execution never reaches them. `stderr.log` is empty and there is no native exception record or final marker.

## Interpretation

The stop is independent of vertex buffers, vertex attributes, varying interpolation, geometry shaders and UBO compilation. Together with `3183a04`, this isolates the failure to the first D3D12 draw/PSO submission path, not to a particular shader source. It does not prove that default-FBO clear or presentation is broken, because those stages have not yet run without a preceding draw.

The next build therefore skips shader draws and tests two default-FBO clear/flush/finish/present cycles before a clear-only render loop. The loop varies color over time and from controller input. This tests visible presentation and input independently instead of trying more shader variants.

The autoloop selected the new tag automatically and recorded `lastFailedTag=spike4-fd452ab`, `retries=1`, while retaining `enabled=true` and `exclusive=true`.
