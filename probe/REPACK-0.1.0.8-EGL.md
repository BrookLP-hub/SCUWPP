# SCUWPP-Probe Repack 0.1.0.8-EGL — Pfadwahl über scuwpp_meta.txt (Option B)

Auslöser: Kein Env-Mechanismus im Xbox Dev Mode (Launch-API ohne Parameter);
kontingenter EGL-Lauf wurde zu Recht nicht verbraucht.

## Source-Änderung (liegt fertig im Repo, Syntax-Check RC 0)

- `scuwpp_meta.txt` erhält eine zweite Zeile: `path=egl` (Default ohne Zeile: wgl).
- Probe setzt bei `path=egl` vor SDL_Init: SDL_SetHint(SDL_HINT_VIDEO_FORCE_EGL, "1")
  und loggt `SCUWPP_PROBE meta path=egl -> SDL_HINT_VIDEO_FORCE_EGL=1 set`.
- (SDL_HINT_VIDEO_FORCE_EGL im gepinnten SDL 3.4.22 verifiziert: SDL_hints.h:3827.)

## Paket 0.1.0.8-egl

- Basis: 0.1.0.7-egl-Layout (inkl. libEGL.dll + libGLESv2.dll, KEIN vulkan_dzn.dll,
  app-local CRT, keine Capability, keine PackageDependency).
- Version → 0.1.0.8; scuwpp_meta.txt mit `package_sha256=<…>` UND `path=egl`;
  signen; SHA256SUMS.txt auf artifacts/wp1-probe-wgl.
- Rückmeldung: Paket-SHA-256 + Build-RC.

## Lauf (GENAU EIN Lauf; kontingente Freigabe überträgt auf den neuen Hash)

- Keine Env-Variablen (sind ohnehin nicht setzbar). Die einzige Lauf-Variable ist
  die `path=egl`-Zeile im hash-gedeckten Paket selbst.
- Erwartete Log-Sequenz: Meta-Marker path=egl → Hint-Marker → Fenster/Kontext mit
  requested=OpenGLES 3.2 → Diagnose-Matrix (GS SKIPPED im GLES-Pfad).
- Danach wie gehabt: vollständiges Log, Screenshot, Sichtverhalten.
