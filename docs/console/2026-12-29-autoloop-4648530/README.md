# Autoloop console run — spike1-4648530

Physical Xbox Series S Dev Mode, package `0.1.33.0`, 2026-12-29.

Source on Homedroid: `XboxLogs/2026-12-29T02-41-25-512Z`.

- Device Portal installation returned `Code: 0`.
- The app launched and was stopped after the configured 90 seconds.
- W^X and `spike.JitTest.main` passed.
- All six synthetic disc-image checks passed; no user disc images were present.
- D3D presented 4807 frames. This does not prove that visual output was seen.
- No gamepad was present, so input was `NOT_TESTED`.
- The engine failed with `NoClassDefFoundError: org/legendofdragoon/modloader/events/Event`.
- Follow-up: commit `00010c5` addressed the JNI wildcard-classpath cause; its physical-Xbox result is recorded in the adjacent `2026-12-29-autoloop-00010c5` evidence.

These are physical-hardware results, not Linux or CI claims.
