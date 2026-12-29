# Spike 5 — isolated OpenAL Soft WASAPI probe

**Status: implementation under Windows CI verification. Not built for or
verified on Xbox hardware yet.**

Release `spike5-4648530` was published before the relink-package fix and must
not be distributed: its static MSIX lacks the required relink objects. GitHub
refused deletion of that single asset with `Deleting GitHub release assets is
not allowed.` Use only a newer `spike5-*` release that contains both the MSIX
and `SCUWPPAudioProbe-relink.zip`.

This package is independent of SDL, Mesa, the JVM, and the Severed Chains
engine. OpenAL Soft is built statically for UWP x64 with `/MT`, WASAPI as the
only hardware backend, and embedded HRTF data. The built-in Null backend is
disabled at runtime with `ALSOFT_DRIVERS=wasapi`, so a successful result cannot
silently come from the null renderer. This package does not need the VCLibs
framework package used by the GL probe.

Before `alcOpenDevice`, the probe sets `ALSOFT_DRIVERS=wasapi`,
`ALSOFT_LOGLEVEL=4`, and `ALSOFT_LOGFILE` through both `_wputenv_s` (the CRT
environment read by OpenAL) and `SetEnvironmentVariableW`. It verifies the CRT
values and aborts on a mismatch. `alcOpenDevice` runs on a detached worker
thread, not the XAML UI thread; both thread IDs are logged.

The pinned source is `f27113ef16e91bb384e0bd68b1ff87717f85b334`. It contains
Xbox fix `c14554f4afaadf6e551026297c1905d9aa3ae3fd`, which guards the
`__wargv == nullptr` crash in `GetProcBinary()`. CI checks the source hash and
the guard, and requires the CMake configure log to confirm UWP and WASAPI.

## Deploy and listen

Download `SCUWPPAudioProbe.msix` and `SCUWPP-dev.cer` from the `spike5-<sha>`
release. Install the certificate if needed, install the MSIX through Device
Portal, and launch **SCUWPP Audio Probe**.

Listen for a **440 Hz mono tone for three seconds**, with short fades to avoid
clicks. Keep the console volume audible and report whether you actually heard
the tone. `AL_PLAYING` and a clean OpenAL error code prove only the API path;
they do not prove audible output.

## Logs to send back

From `LocalState` for the package beginning with
`BrookLP-hub.SCUWPPAudioProbe`:

- `scuwpp.log`
- `scuwpp-audio-result.txt`
- `openal-soft.log`

Also send the package version, whether the tone was heard, and any Device
Portal installation or activation error. The result file separates `DEVICE`,
`BACKEND`, `CONTEXT`, `TONE_API`, and `AUDIBLE`. `BACKEND=WASAPI` requires the
OpenAL log line `Added "wasapi" for playback`; `UNVERIFIED` is not a WASAPI
pass. `DEVICE_NAME` uses `ALC_ALL_DEVICES_SPECIFIER` for the opened device,
while `DEVICE_DEFAULT_NAME` retains the generic default name. `AUDIBLE` remains
`NOT_VERIFIED` until a human reports the listening result.

The final marker begins with:

```text
=== SCUWPP Spike 5 audio end:
```

No tone file or other game asset is packaged—the samples are generated in
memory. This proves only basic device/context creation and one pre-filled mono
buffer; it does not test streaming, spatial mixing, or suspend/resume.

OpenAL Soft is LGPLv2 at the pinned commit. Notices are included under
`licenses/OpenAL`. Because this probe links OpenAL statically, every public
release must also include `SCUWPPAudioProbe-relink.zip` with the complete probe
objects, `OpenAL32.lib`, corresponding source, licenses, and relink
instructions; see [RELINK.md](RELINK.md). The workflow fails if that ZIP is not
produced and uploads it beside the MSIX. The real LWJGL integration should use
a dynamic OpenAL library instead; this static probe does not prove CRT
compatibility across the JVM, Mesa, and engine boundaries.
