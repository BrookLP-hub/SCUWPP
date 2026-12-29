# Physical Xbox evidence — `spike4-3454015`

- **Verification level: 3 — physical Xbox Series S Dev Mode hardware.**
- Release: `spike4-3454015`; Windows CI run `52450597291`.
- Source: Homedroid `XboxLogs/2026-12-29T04-46-31-660Z`, deployed and collected automatically by `sc-console`.

The log proves `SWAP_INTERVAL_ACTUAL=0`, a returned first draw, and then
`FRAME_STAGE=flush-start`. There is no `finish-start`, `swap-start`, final
marker, or `UNHANDLED_EXCEPTION` record. `sc-console` stopped only the target
app after its planned 90-second window; no native exit or crash code was
reported. This localizes the stop to the explicit `glFlush` call, but Mesa can
also flush/present a frontbuffer from that call, so it does not yet distinguish
GPU submission from an implicit present.

Screenshots:

- `XboxLogs/scuwpp-spike4-3454015-1798519515389.png`
- `XboxLogs/scuwpp-spike4-3454015-1798519555752.png`

They have not been visually inspected. The next single build implements the
A/B1/B2/C/D ladder: empty flush, offscreen FBO clear and draw with pixel
readback, default-FBO clear and draw, then swap. It also logs actual double
buffering and draw-buffer state, forces `GL_BACK` before default-FBO clears,
checks `glGetError`, and redirects unbuffered `stderr` to `LocalState`.
