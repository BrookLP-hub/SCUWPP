# Physical Xbox evidence — `spike4-b87a6b5`

- **Verification level: 3 for initialization/feature calls only — physical Xbox Series S Dev Mode hardware.**
- Release: `spike4-b87a6b5`; package `0.1.4.0`.
- Source: Homedroid `XboxLogs/2026-12-29T04-14-55-678Z`, collected by `sc-console`.

The log proves SDL initialization, window/context creation, desktop OpenGL
4.6 Core through Mesa 26.3.1 on D3D12, a requested 3.3 Core SDL context, 202
extensions, basic/geometry/UBO shader calls, integer texture, LogicOp, sRGB,
and one Xbox controller. This is not ANGLE/GLES.

The log stops immediately after the first input reading. There is no confirmed
first frame, final marker, visible-output observation, or deliberate input
change. The retrieved result file still contains its initial `NOT_TESTED`
values because periodic/final writes had not yet run; the timestamped log is
the authoritative progress evidence for this run.

Two screenshots were captured on the Homedroid as
`XboxLogs/scuwpp-spike4-b87a6b5-1798517619192.png` and
`XboxLogs/scuwpp-spike4-b87a6b5-1798517659672.png`. They have not been visually
inspected and are not evidence of a triangle or changing image.

The next build adds first-frame stage logging and persistent result writes
around clear, draw, and swap to localize this stop. It does not change the
working JVM, Mesa, SDL, or installation paths.
