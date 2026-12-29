# SCUWPPAudioProbe relink package

This ZIP accompanies the statically linked audio-probe MSIX under the GNU
Library General Public License version 2 included as `COPYING`.

OpenAL Soft source commit:
`f27113ef16e91bb384e0bd68b1ff87717f85b334`

The pinned source archive is included as `openal-soft.tar.gz`; its SHA-256 is
recorded in `audio-build-info.txt`. The archive contains the Xbox fix
`c14554f4afaadf6e551026297c1905d9aa3ae3fd`.

## Contents

- `App.obj`, `AudioProbe.obj`, `Logger.obj`, and `module.obj`: the complete
  probe objects needed to relink the executable.
- `OpenAL32.lib`: the static OpenAL Soft library used for the MSIX build.
- `openal-soft.tar.gz`: the exact corresponding OpenAL Soft source.
- `COPYING` and the other OpenAL dependency license notices.
- Probe source files and `build-windows.ps1` for inspection and rebuilding in
  the SCUWPP repository layout.
- `audio-build-info.txt`: exact package and source identifiers.

No signing key, certificate private key, game image, or extracted game asset is
included.

## Relink

Extract the ZIP and run the following command in an MSVC x64 Native Tools
Command Prompt with the Windows SDK libraries configured through `LIB`:

```bat
link.exe /nologo /OUT:SCUWPPAudioProbe.exe /APPCONTAINER /SUBSYSTEM:WINDOWS,6.02 WindowsApp.lib avrt.lib ws2_32.lib ole32.lib uuid.lib OpenAL32.lib App.obj AudioProbe.obj Logger.obj module.obj
```

The resulting executable can be packaged and signed independently. Signing is
not part of this ZIP; no PFX is distributed.

The public SCUWPP source, including the probe and build script, is at
https://github.com/BrookLP-hub/SCUWPP.
