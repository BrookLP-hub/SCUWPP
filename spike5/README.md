# Spike 5 — isolated OpenAL Soft WASAPI probe

**Verification:** `spike5-ab4e307` / package `0.1.6.0` completed device/context/tone API checks on physical Xbox Series S Dev Mode hardware with explicit WASAPI backend logs and PLAYING→STOPPED. **Audible output is not verified**: no human listening result exists, so `AUDIBLE=NOT_VERIFIED` remains authoritative. See [the retained evidence](../docs/console/2026-12-29-spike5-ab4e307/README.md).

This package is independent of SDL, Mesa, the JVM and the Severed Chains engine. It generates a 440 Hz mono tone in memory; no tone file or game asset is packaged. It does not test streaming, spatial mixing, suspend/resume or engine integration.

OpenAL Soft is built statically for UWP x64 with `/MT`, WASAPI as the only hardware backend and embedded HRTF data. The Null backend is disabled with `ALSOFT_DRIVERS=wasapi`. Device opening runs on a worker thread rather than the XAML UI thread.

The pinned source is `f27113ef16e91bb384e0bd68b1ff87717f85b334`, including Xbox fix `c14554f4afaadf6e551026297c1905d9aa3ae3fd` for the `__wargv == nullptr` crash in `GetProcBinary()`.

## Build

The workflow [`.github/workflows/spike5-build.yml`](../.github/workflows/spike5-build.yml) runs manually on `windows-latest`. Configure `SCUWPP_PFX` and `SCUWPP_PFX_PASSWORD` as described in the [root README](../README.md#build-and-release-policy), then select **Run workflow**. Leave `publish_release=false` unless intentionally publishing a reviewed milestone.

Local Windows builds require `SCUWPP_PFX_PATH` and `SCUWPP_PFX_PASSWORD`:

```powershell
$env:SCUWPP_PFX_PATH = "C:\path\to\replacement-signing.pfx"
$env:SCUWPP_PFX_PASSWORD = "<password>"
& spike5\scripts\build-windows.ps1 `
  -RepoRoot (Get-Location) `
  -OutDir "$PWD\spike5\build\layout" `
  -PackageBuild 1
```

Outputs:

- `spike5/build/SCUWPPAudioProbe.msix`
- generated public `spike5/build/SCUWPP-dev.cer`
- `spike5/build/SCUWPPAudioProbe-relink.zip`
- `spike5/build/layout/audio-build-info.txt`

The manifest publisher is `CN=SCUWPP Dev`; use a replacement certificate with that subject or update the manifest deliberately. Do not reuse the historical public signing identity.

## Deploy and listen

Install the generated CER and MSIX through Device Portal and launch **SCUWPP Audio Probe**. Listen for a **440 Hz mono tone for three seconds**, with short fades, and report whether it was actually heard.

Collect from the package's `LocalState`:

- `scuwpp.log`
- `scuwpp-audio-result.txt`
- `openal-soft.log`

`BACKEND=WASAPI` requires the corresponding OpenAL backend log. `AL_PLAYING` and a clean API result do not prove audible output. The final marker begins with `=== SCUWPP Spike 5 audio end:`.

## License and relinking

OpenAL Soft is LGPLv2 at the pinned commit. Notices are included under `licenses/OpenAL` in the package. Because this probe links statically, every public release must include `SCUWPPAudioProbe-relink.zip` with probe objects, `OpenAL32.lib`, exact corresponding source, notices and [relink instructions](RELINK.md). The workflow fails if that ZIP is not produced.

The later Spike-4 engine integration uses dynamic OpenAL instead; this static probe does not prove CRT compatibility across the JVM, Mesa and engine boundaries.

Historical release `spike5-4648530` predates the relink-package fix and must not be distributed. Use only a release containing both the MSIX and relink ZIP.
