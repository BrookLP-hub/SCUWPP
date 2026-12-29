# Physical Xbox evidence — `spike4-1b48d5d`

- **Verification level: 3 — physical Xbox Series S Dev Mode hardware.**
- Release: `spike4-1b48d5d`; Windows CI run `52449603700`.
- Source: Homedroid `XboxLogs/2026-12-29T04-39-38-911Z`, deployed and collected by the new `sc-console` Spike-4 autoloop without manual sideloading.

The autoloop selected this new tag automatically at `04:37:42Z`, installed it,
and launched it at `04:38:01Z`. The log proves `SWAP_INTERVAL_ACTUAL=0`, so the
requested immediate presentation mode was active. Clear and draw again
returned, but the last state remained `FRAME_STAGE=swap-start`; there is no
`swap-returned` or final marker. Interval 0 alone therefore did not resolve the
stop and is not claimed as a fix.

Screenshots:

- `XboxLogs/scuwpp-spike4-1b48d5d-1798519101049.png`
- `XboxLogs/scuwpp-spike4-1b48d5d-1798519141406.png`

They have not been visually inspected. The next diagnostic build separates
`glFlush`/`glFinish` from `SDL_GL_SwapWindow` and adds an unhandled-exception
log/filter so a crash can be distinguished from a hang.
