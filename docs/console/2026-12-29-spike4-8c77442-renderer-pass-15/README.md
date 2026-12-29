# Spike 4 `8c77442` — 15-file renderer regression pass

**Verification: [CI/Windows] and [Xbox] physical Xbox Series S Developer Mode, 2026-12-29.**

This run verifies the follow-up that added `gfx/fonts/default.png` to the Java runtime scan. It does not add visible-game or ROM-boot evidence.

## Build and release

- Windows CI run `52480008145`: **success**.
- Release: `spike4-8c77442`, non-draft, published `2026-12-29T08:19:34Z`.
- Package: `0.1.24.0`.
- MSIX SHA-256: `738cb8ea26d3017cef08be8c4c125b189a584711b301a18a2724d4de791f6689`.
- Exact dependency and engine pins: `probe-build-info.txt`.

The CI warning about an invalid `SCUWPP_PFX` secret caused the known development-certificate fallback; no secret value was printed. Certificate cleanup remains open.

## Physical-Xbox result

Automation completed at `2026-12-29T08:22:52.353Z` with `ok=true` and `completedTag=spike4-8c77442`.

```text
SCUWPP-ASSET-SCAN missing=0 total=15
SCUWPP-RENDER-INIT-PASS
SCUWPP-RENDER-FIRST-FRAME-CALLBACK
SCUWPP-RENDER-READBACK pixel=0,0,0,255 glError=0
SCUWPP-RENDER-FRAMES-TOTAL=4160
SCUWPP-RENDER-PASS
SCUWPP-SDL-HOST-PASS
```

`engine.log` contains 14 successful shader-compile markers (the shared TMD geometry shader is compiled for two programs) and six successful program-link markers. The final host marker is:

```text
00:22:27.662 === SCUWPP Spike 4 GL end: native-complete=PASS java-sdl=PASS ===
```

Raw logs: `/storage/emulated/0/XboxLogs/2026-12-29T08-22-51-927Z/`.

Screenshots captured on the phone, not committed:

- `/storage/emulated/0/XboxLogs/scuwpp-spike4-8c77442-1798532494084.png`
- `/storage/emulated/0/XboxLogs/scuwpp-spike4-8c77442-1798532535037.png`

## Scope

The 15 runtime files remain external to the repository and MSIX; their provisioning evidence is in the preceding [`7d5d529` run](../2026-12-29-spike4-7d5d529-renderer-pass/README.md). The black readback is expected without game content. Independent visible-output review, all four disc images, full game-runtime provisioning, extraction, title screen, gameplay, audio, and rumble remain separate milestones.
