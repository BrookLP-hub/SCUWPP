# SCUWPP-Probe Repack 0.1.0.3 — Beweis-Härtung gegen Hänge (Anweisung an die Hauptsession)

Auslöser: 0.1.0.2-Lauf hängt (schwarzer Screen, Prozess lebt, Controller reagiert
nicht, scuwpp_probe.log 0 Bytes und gesperrt). Die Stage des Hängs ist nicht
beweisbar, weil das SDL_IOStream-File-Buffering erst beim Close auf Platte schreibt.

## Source-Änderungen (probe/src/scuwpp_probe.cpp)

1. **Flush nach jedem Marker:** in `marker()` nach den SDL_WriteIO-Aufrufen
   `if (g_log) SDL_FlushIO(g_log);` ergänzen. Damit liegt jede geschriebene
   Zeile sofort auf der Platte — auch wenn der Prozess anschließend hängt.
2. **Explizite Stage-Marker** (alle mit echten Werten, via marker()):
   - vor SDL_CreateWindow: `stage=window_create begin`
   - nach SDL_CreateWindow: `stage=window_create ok`
   - vor SDL_GL_CreateContext: `stage=context_create begin`
   - nach SDL_GL_CreateContext: `stage=context_create ok` (vor bestehendem context-Marker)
   - vor dem allerersten SDL_GL_SwapWindow: `stage=first_present begin`
   - nach dem ersten SwapWindow: `stage=first_present ok`
3. **Nichts sonst ändern.** Keine Timeouts, kein Auto-Exit, keine GL-Verhaltens-
   änderungen — der 0.1.0.3-Lauf soll die Stage des Hängs beweisen, nicht vermeiden.

## Paket

- Version → 0.1.0.3, sonst identisch zu 0.1.0.2 (app-local CRT bleibt, keine
  Capability, keine PackageDependency, gleiche Provider-Binaries).
- scuwpp_meta.txt neu, signen, SHA256SUMS.txt auf artifacts/wp1-probe-wgl.
- Rückmeldung: neue Paket-SHA-256 + Build-RC an den Dirigenten/Vibe-Session.

## Ablauf danach

1. Vor dem neuen Lauf: hängenden 0.1.0.2-Prozess per killApp beenden
   (Force-Stop verwirft den gepufferten Log-Inhalt — erwartbar und dokumentiert).
2. Genau 1 WGL-Lauf mit dem neuen Hash (neue Freigabe nötig).
3. Danach pullLogs: diesmal liegt der Log-Inhalt bis zur Hänge-Stage vor.
