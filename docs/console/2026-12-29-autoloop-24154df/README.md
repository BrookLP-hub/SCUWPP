# Autoloop console run — spike1-24154df

Physical Xbox Series S Dev Mode, package `0.1.38.0`, 2026-12-29.

Source on Homedroid: `XboxLogs/2026-12-29T03-41-01-379Z`.

## Verified on physical hardware

- The autoloop selected the release by publication date, downloaded the 189 MiB MSIX, installed it with Device Portal `Code: 0`, launched the app, and retrieved fresh logs.
- Corretto `25.0.5.1` / `25.0.5.1.2` started from the package JRE. W^X, the Java workload, and JIT passed.
- `SCUWPP-ENGINE-PASS` is present. `engine.log` records the real headless bootstrap, built-in mods `lod`, `lod_core`, and `turn_order`, the no-op renderer, and a clean shutdown.
- All six synthetic disc-image reader checks passed. `userReaders=0`: no commercial disc extraction was tested.
- D3D presented 1363 frames. This is presentation evidence, not proof that visual output was seen.
- The input log contains large left-stick changes and a button transition to `0x00000008`; `scuwpp-native-result.txt` records `INPUT=PASS`.

## Limits and interrupted native probe

- The user reported that they may have pressed the **B** button. `0x00000008` is `GamepadButtons.B`; immediately afterward the axes returned to zero and logging stopped. This is consistent with Back/Suspend/Exit, not proof of a crash.
- The 80-second native probe did not write `SCUWPP-NATIVE-END` or the Spike-3 end log line. Therefore the autoloop summary said `native: UNKNOWN`, even though the separate result file already contained `D3D=PASS` and `INPUT=PASS`. A complete native-probe run is not claimed.
- The missing `gfx\fonts\default.json` error is expected because no game assets are bundled. It did not prevent the headless bootstrap from passing.
- No desktop-GL rendering, audible audio, rumble, commercial disc extraction, or gameplay is claimed.

## Artifact and Linux checks

The exact `spike1-24154df` MSIX was inspected: 242 files, 58 `app/libs` JARs plus `app/lod-engine.jar` and `jre/lib/jrt-fs.jar`, and no forbidden ISO/BIN/CUE/ROM/gfx/mod/video/key/cert-private files. Its engine JAR SHA-256 is `087a4059aecfc438ec0996d7d22aa2a3c6dbf573d5cdb8e2e61c687e3db0f986`.

Those exact packaged app JARs also passed `SCUWPP-ENGINE-PASS` and all six synthetic disc checks on Linux with Corretto `25.0.5.1.2`. This Linux result is separate from the physical-Xbox result above.
