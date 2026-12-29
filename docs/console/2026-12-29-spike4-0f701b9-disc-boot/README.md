# Spike 4 `0f701b9` — four-disc engine boot and title state

## Verification boundary

- [CI/Windows] Run `52486618821` built, scanned, packed, signed and published `spike4-0f701b9`; Spike-1 regression run `52486618786` also passed.
- [Xbox] Package `0.1.25.0` installed and launched on physical Xbox Series S Dev Mode hardware through the deployed sc-console autoloop.
- [Xbox] The real engine read all four user BINs, completed extraction and script patching, entered the upstream title state, and emitted `SCUWPP-BOOT-PASS` after 120 ready title frames.
- [Xbox] Two automation screenshots were captured. Independent human confirmation of the visible title is still pending; this document does not claim gameplay, audible audio, controller-driven menu action, or rumble.

Release: https://github.com/BrookLP-hub/SCUWPP/releases/tag/spike4-0f701b9

MSIX SHA-256: `9d73b82df58730b08c17bff0d4a258856a0a82bf56bf6aafa4f77993cdf686dd`.

## Hardware evidence

The native host loaded `opus.dll` and set the process CWD from the packaged application directory to GL Probe `LocalState` before JVM creation:

```text
OPUS_NATIVE_LOAD=PASS
SCUWPP-SDL-HOST-CWD-SET=PASS
SCUWPP-BOOT-OPUS-PASS version=libopus 0 encoded=3
SCUWPP-BOOT-ASSET-SCAN missing=0 total=25
SCUWPP-BOOT-DISC-COUNT=4
```

All four standalone BINs were recognized as 2352-byte-sector images with data offset 24. The Unpacker wrote the extracted file trees and finished; ScriptPatcher then completed:

```text
SCUWPP-BOOT-STAGE unpack-start
SCUWPP-BOOT-STAGE unpack-complete
SCUWPP-BOOT-STAGE script-patch-start
SCUWPP-BOOT-STAGE script-patch-complete
SCUWPP-BOOT-STAGE transition-to-game
SCUWPP-BOOT-STAGE game-main-complete
SCUWPP-BOOT-STAGE menu-assets-complete
SCUWPP-BOOT-STAGE title-ready
SCUWPP-BOOT-TITLE-READBACK frame=1 pixel=25,16,89,255 glError=0
SCUWPP-BOOT-TITLE-READBACK frame=30 pixel=25,16,89,255 glError=0
SCUWPP-BOOT-TITLE-FRAMES=120
SCUWPP-BOOT-PASS discs=4 frames=2317 titleFrames=120
```

The title readiness condition was the real upstream `Ttle` path with `loadingStage=3`, `menuLoadingStage=3`, textures loaded and fire loaded. The non-black center readback is supporting evidence, not a substitute for screenshot review.

The automation detected `SCUWPP-BOOT-PASS` at `2026-12-29T09:08:09Z`, captured the final screenshot, stopped only GL Probe, and pulled the logs. The complete run from app launch at `09:07:04Z` to collected pass at `09:08:09Z` took about 65 seconds. An earlier release-list attempt at `09:04:44Z` failed before Xbox access because GitHub temporarily omitted the MSIX from the list response; the next poll succeeded.

## Memory observations

During extraction the Java heap reached approximately 2.009 GB used with `-Xmx2G`; later title-frame markers showed approximately 55 MB used after collection. These are JVM heap markers only, not a measurement of total native/graphics commit against the 5120 MB game-mode governor.

## Probe-only limitations

Updater, Discord, OpenAL, the legacy sound thread, FFmpeg intro and opening FMV were disabled for this boot probe. Opus remained enabled, passed a real encode check and extraction completed; audible output was not tested. `SDL error (SetWindowPosition): That operation is not supported` remained nonfatal. `stderr.log` contains only the known OpenJDK OS-version warning.

## Files

- `scuwpp-gl-result.txt`: complete native/Java result markers.
- `scuwpp.log`: native SDL/GL/JVM host log.
- `stderr.log`: complete standard-error log.
- `scuwpp-gl-extensions.txt`: OpenGL extension list.
- `engine-key-lines.txt`: filtered disc, extraction, patching and title lines from the 5,439,131-byte `engine.log`.
- `autoloop-summary.json`: terminal automation state and log/screenshot references.
- `screenshots.txt`: phone-local PNG paths; binaries are not copied into this repository.

Original phone log directory: `/storage/emulated/0/XboxLogs/2026-12-29T09-08-08-414Z/`.

No ROM, ISO, BIN, CUE, extracted game file, runtime `gfx`, patch, mod, image, video, or other game asset is included in this evidence directory.
