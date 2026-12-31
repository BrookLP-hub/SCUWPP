# Spike 4 `69c4c93` — Java/LWJGL SDL hardware pass

**Verification level: physical Xbox Series S Dev Mode hardware, 2026-12-29.** Release `spike4-69c4c93`, package `0.1.19.0`, deployed automatically by the Homedroid `sc-console` autoloop. Automation completed with `ok=true` and retrieved the result files and logs.

- MSIX SHA-256: `15f3a4cdfbf427a001a46efd9954f746c8f8fce0e3b55f0775999812b2bb5c2c`
- Windows CI run: `52464526792` (successful)
- Homedroid raw logs: `XboxLogs/2026-12-29T06-33-55-121Z/`
- Final log marker: `=== SCUWPP Spike 4 GL end: native-complete=PASS java-sdl=PASS ===`

## Hardware results

The native Mesa/DXIL stages completed again (`FRAMES=222`, exact feature pixels unchanged). The short diagnostic run recorded `INPUT=CONNECTED`, not a new deliberate-input PASS; the earlier `0958e59` hardware input PASS remains the relevant input evidence.

The Java host then reported all of the following on hardware:

```text
LWJGL_NATIVE_LOAD=PASS
LWJGL_OPENGL_NATIVE_LOAD=PASS
SCUWPP-SDL-HOST-VM-END rc=0
SDL_INIT=PASS
WINDOW=PASS
GL_CONTEXT=PASS
GL_CAPABILITIES=PASS OpenGL33=true
GL_RENDERER=D3D12 (SraKmd_arden)
GL_VERSION=4.6 (Core Profile) Mesa 26.3.1 (git-f7979bc051)
SWAP_FRAMES=60
SCUWPP-SDL-JAVA-PASS
SCUWPP-SDL-HOST-PASS
```

`stderr.log` contains one OpenJDK warning about determining the OS version from `kernel32.dll`; the JVM and smoke test nevertheless returned cleanly. The warning is preserved verbatim rather than hidden.

## Why the callback placement matters

Inspected SDL3-UWP source at commit `a26646c` shows that non-XAML `CoreApplication::Run()` invokes the supplied main function inside `SDL_WinRTApp::Run()` and does not reliably return to code after `SDL_RunApp`. The working build therefore invokes Java near the end of `runGlProbe` itself, after native cleanup and before the callback returns. Earlier placements after `SDL_RunApp` were invalid and are not evidence of a JVM/driver failure.

## Limits

This proves the packaged JVM, LWJGL native loading, Java SDL window/context creation, desktop GL capabilities, and 60 Java swap calls on hardware. It does **not** prove full Severed Chains rendering, commercial disc extraction, audible audio, controller rumble, mod compatibility, or gameplay. No independent screenshot analysis or human visible-output confirmation is claimed for this Java slice.
