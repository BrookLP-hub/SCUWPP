# Spike 5 — isolated OpenAL Soft WASAPI probe

**Status: implementation under Windows CI verification. Not built for or
verified on Xbox hardware yet.**

This package is independent of SDL, Mesa, the JVM, and the Severed Chains
engine. OpenAL Soft is built statically for UWP x64 with `/MT`, WASAPI as the
only hardware backend, and embedded HRTF data. The built-in Null backend is
disabled at runtime with `ALSOFT_DRIVERS=wasapi`, so a successful result cannot
silently come from the null renderer. This package does not need the VCLibs
framework package used by the GL probe.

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

Also send the package version, whether the tone was heard, and any Device
Portal installation or activation error. The result file separates `DEVICE`,
`CONTEXT`, `TONE_API`, and `AUDIBLE`; `AUDIBLE` remains `NOT_VERIFIED` until a
human reports the listening result.

The final marker begins with:

```text
=== SCUWPP Spike 5 audio end:
```

No tone file or other game asset is packaged—the samples are generated in
memory. OpenAL license notices are included under `licenses/OpenAL`.
