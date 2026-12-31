# Physical Xbox evidence — `spike1-a500042`

- **Verification level: 3 — physical Xbox Series S Dev Mode hardware.**
- Release: `spike1-a500042`; package `0.1.39.0`.
- Source: Homedroid `XboxLogs/2026-12-29T03-53-52-346Z`, collected by `sc-console`.
- CI run: `52443200324` (Windows build only).

This repeated run completed `SCUWPP-ENGINE-PASS`, all six synthetic disc-reader
checks, W^X/C2, packaged CRT/JVM loading, and the native D3D/gamepad probe.
The native result reached `SCUWPP-NATIVE-END` after 4811 presented frames.

Limits: the engine used the no-op renderer; `userReaders=0` means no commercial
image was tested. D3D presentation and analog input changes do not prove visible
rendering or deliberate controller-driven visual changes. The small repeated
stick values may be drift. No audio, rumble, commercial extraction, or gameplay
claim is made.

`scuwpp-jvm-excerpt.log` and `scuwpp-input-excerpt.log` are excerpts; the other
files are the complete retrieved result files. `engine.log` retains the expected
missing-font error because this headless smoke test supplies no game assets.
