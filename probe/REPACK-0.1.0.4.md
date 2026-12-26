# SCUWPP-Probe Repack 0.1.0.4 — Readback-Geometrie-Fix + Gamepad-Diagnostik

Basis: Source-Stand auf vibe/scuwpp-wp0-7a77fc (Commits nach ea85300). Die beiden
Änderungen sind bereits im Source (probe/src/scuwpp_probe.cpp) enthalten und
off-device syntax-geprüft (g++ -fsyntax-only gegen SDL3-3.4.22-Header, RC 0).

## Enthaltene Änderungen (genau zwei, beide Diagnostik/Evidenz, keine GL-Verhaltensänderung)

1. **Readback-Geometrie-Fix:** Bei GL_TRIANGLES_ADJACENCY bilden die Vertices
   0, 2, 4 das Dreieck. Neues Layout legt das große Dreieck auf 0/2/4, sodass der
   Readback-Pixel (128,128) = Clip(0,0) überdeckt wird. Erst damit ist der
   Readback-Marker ein gültiges GL-Draw-Statement.
2. **Gamepad-Diagnostik:** `SDL_GetJoysticks`/`SDL_GetGamepads`-Zählung als Marker
   (`gamepad joysticks=N gamepads=M`), Fallback-Öffnen über die echte erste ID und
   Ausgabe von `SDL_GetError()` bei Misserfolg (`gamepad id=… opened=… open_error=…`),
   plus `sdl_init ok version=N`.
   Hintergrund (statisch belegt, SDL3-UWP CMakeLists/Source): im WINDOWS_STORE-Build
   ist Windows.Gaming.Input (WGI) das einzige Joystick-Backend (XInput und GameInput
   sind per `NOT WINDOWS_STORE` ausgeschlossen). Die Diagnostik zeigt, ob WGI im
   AppContainer Device-Statics liefert oder an RoInitialize/Aktivierung scheitert.

## Paket

- Version → 0.1.0.4, sonst identisch (app-local CRT, keine Capability, keine
  PackageDependency, gleiche Provider-Binaries, Flush+Stage-Marker bleiben).
- scuwpp_meta.txt neu, signen, SHA256SUMS.txt auf artifacts/wp1-probe-wgl.
- Rückmeldung: neue Paket-SHA-256 + Build-RC. Lauf danach über den Job-Runner
  mit Hash-Gate; genau 1 WGL-Lauf (neue Freigabe mit genau diesem Hash).
