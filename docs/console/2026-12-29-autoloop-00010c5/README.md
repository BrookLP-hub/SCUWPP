# Autoloop console run — spike1-00010c5

Physical Xbox Series S Dev Mode, package `0.1.34.0`, 2026-12-29.

Source on Homedroid: `XboxLogs/2026-12-29T02-49-19-142Z`.

- Device Portal installation returned `Code: 0`; the autoloop selected the new release without manual intervention.
- The explicit 58-JAR classpath fixed the previous missing-class error. `Event`, `LogManager`, and `GameEngine` all report `PASS` in `engine-classpath.log`.
- W^X/JIT and all six synthetic disc checks passed.
- D3D presented 4807 frames; one gamepad was `CONNECTED`, but no input change was tested.
- The engine then failed while reading `jre\conf\security\java.security` with `AccessDeniedException` under `WindowsApps`.
- Follow-up: the `af7933d` runtime-property experiment did not change the JDK's cached startup home and failed with the same exception. Later copy and extended-path experiments also failed; see the root README and `2026-12-29-autoloop-0d1a18c` evidence.

These are physical-hardware results, not Linux or CI claims.
