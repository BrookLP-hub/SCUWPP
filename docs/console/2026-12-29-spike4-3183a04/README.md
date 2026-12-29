# Spike 4 `3183a04` — offscreen clear passes, first shader draw stops

**Verification: physical Xbox Series S Dev Mode hardware, 2026-12-29.** This is not a Linux or CI-only result.

- Release: `spike4-3183a04`, package `0.1.9.0`.
- MSIX SHA-256: `8d4e2382ee71062c2af7c375cc425957996d76eada30a6f70f4805627ac4b938`.
- Windows CI run: `52452273881` (build, pack, sign, asset scan and release passed).
- Automatic deployment: Homedroid `sc-console` at merge `708fc4d0138f752c020458630e20be4a8b3ed9d1`.
- Launch: `2026-12-29T05:04:14.033Z`; log pull: `2026-12-29T05:05:50.414Z`.
- Homedroid evidence: `XboxLogs/2026-12-29T05-05-50-414Z/`.
- Screenshots (not visually inspected here): `XboxLogs/scuwpp-spike4-3183a04-1798520674047.png` and `XboxLogs/scuwpp-spike4-3183a04-1798520714424.png`.

## Hardware result

| Stage | Result | Meaning |
|---|---|---|
| A, empty `glFlush` | `STAGE_A=PASS` | Basic context/flush path returns without GPU work. |
| B1, offscreen clear + flush + finish + readback | `STAGE_B1=PASS`, `B1_PIXEL=25,102,178,255` | Offscreen D3D12 submission/fence and pixel readback work; the pixel matches the requested clear color. |
| B2, basic triangle on the same offscreen FBO | last state `FRAME_STAGE=B2-flush-start` | The first real draw/shader/PSO submission is implicated. No frontbuffer or swapchain is involved in B2. |
| C/D | `NOT_TESTED` | Default-FBO and final present were not reached; they are not proven faulty by this run. |

`DOUBLEBUFFER_ACTUAL=1`; initial and requested draw buffer are both `0x0405` (`GL_BACK`), with no `glGetError` errors. `stderr.log` was retrieved but is empty. There is no `UNHANDLED_EXCEPTION` record and no final marker; `sc-console` stopped only the target app after its planned run window.

## Interpretation and next isolation

The earlier `flush-start` stop must not be attributed to the swapchain: B1 proves offscreen clear/submission works, while B2 stops before C/D. The next build tests, in order, a constant-color `gl_VertexID` draw without vertex buffers, the existing position/color draw before geometry/UBO compilation, and the same draw again after that compilation. This separates minimal PSO submission, vertex-input/varying handling, and shader-compilation state pollution in one hardware run.

The autoloop migrated the old global stop to `enabled=true`, `exclusive=true`, selected the new tag automatically, and recorded `lastFailedTag=spike4-3183a04`, `retries=1`. A newer tag therefore resets the retry count without another console redeploy.
