# Physical Xbox evidence — `spike4-93434dc`

- **Verification level: 3 — physical Xbox Series S Dev Mode hardware.**
- Release: `spike4-93434dc`; package `0.1.5.0`.
- Windows CI run: `52447776827`.
- First run source: Homedroid `XboxLogs/2026-12-29T04-30-20-231Z`, collected automatically by `sc-console`.

The new persistent stage records localize the stop precisely. SDL, window,
desktop GL 4.6 Core context, all requested feature calls, gamepad discovery,
`glClear`, and the first draw completed. `draw-returned` was written, followed
by `swap-start`; no `swap-returned`, first-frame marker, periodic frame log, or
final marker exists. The unresolved operation is therefore
`SDL_GL_SwapWindow`, not shader compilation or input.

Screenshots captured during this run:

- `XboxLogs/scuwpp-spike4-93434dc-1798518543798.png`
- `XboxLogs/scuwpp-spike4-93434dc-1798518584212.png`

They have not been visually inspected and are not evidence of visible output.
The one-shot job reported the missing final marker; the new release autoloop
then started a retry as designed. A subsequent source change tests swap
interval 0 and records the actual interval returned by SDL. That change needs
its own CI and hardware result before it can be called a fix.
