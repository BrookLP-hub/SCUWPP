# SCUWPP-Probe Repack 0.1.0.9-egl — Parsing- und Hint-Timing-Fix (EGL-Messung)

Basis: Source liegt korrigiert auf vibe/scuwpp-wp0-7a77fc (Commits nach dbd7d95),
Syntax-Check RC 0 (g++ -Wall gegen SDL3-3.4.22-Header).

## Enthaltene Fixes (gegenüber 0.1.0.8)

1. Zeilenweises scuwpp_meta.txt-Parsing (0.1.0.8: sscanf-Literal matchte nur am
   Stringanfang — path= in Zeile 2 wurde nie gelesen, Lauf blieb WGL).
2. Hint-Timing: load_meta + SDL_SetHint(SDL_HINT_VIDEO_FORCE_EGL,"1") erfolgen
   JETZT VOR SDL_Init(SDL_INIT_VIDEO) — WINRT_CreateDevice liest den Hint während
   SDL_Init (SDL_winrtvideo.cpp:271). Späteres Setzen ist wirkungslos.
3. Beleg-Marker via marker() (Datei-Log), erst nach Log-Öffnung:
   `meta path=<wgl|egl> hint_video_force_egl=<0|1>`
   (0.1.0.8 loggte den Hint nur per SDL_Log — nie im Datei-Log sichtbar).

## Paket 0.1.0.9-egl

- Layout identisch zu 0.1.0.7/0.1.0.8-egl (libEGL.dll + libGLESv2dll. gepinnte
  Mesa-Hashes, KEIN vulkan_dzn.dll, app-local CRT, keine Capability, keine
  PackageDependency), Version → 0.1.0.9.
- scuwpp_meta.txt: Zeile 1 `package_sha256=<…>`, Zeile 2 `path=egl`.
- signen, SHA256SUMS.txt auf artifacts/wp1-probe-wgl. Rückmeldung: Paket-SHA-256 + Build-RC.

## Lauf (GENAU EIN Lauf; EGL-Freigabe-Übertragung auf den neuen Hash beantragt)

- Keine Env-Variablen. Erwartete Sequenz: meta path=egl hint_video_force_egl=1 →
  window ok → context requested=OpenGLES 3.2 obtained=… → probe.gs_adjacency SKIPPED →
  Diagnose-Matrix (gs_ubo läuft als plain TRIANGLES-Variante) → readback/finish-Marker.
- Beweiskriterium für "EGL-Lauf tatsächlich": requested=OpenGLES 3.2 im Kontext-Marker
  und GS-SKIPPED-Marker. Ohne beide gilt der Lauf erneut als inkonsequent und wird
  nicht als EGL-Messung gewertet.
