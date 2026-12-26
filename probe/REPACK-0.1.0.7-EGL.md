# SCUWPP-Probe Repack 0.1.0.7 — EGL/GLES-3.2-Messung (nach dokumentiertem WGL-Fehlschlag)

Basis: Source unverändert (Commit a0bf3cd). Keine Code-Änderung — die Probe
unterstützt den EGL-Pfad bereits über die Environment-Variablen.

## Paket-Änderungen gegenüber 0.1.0.6

1. Zusätzlich ins Paket-Root: `libEGL.dll` + `libGLESv2.dll`
   (aus dem offiziellen Mesa-26.3.1.zip, Hashes siehe evidence/pe/wp0-sha256.txt:
   libEGL.dll a92fe2e496a07f53dc8e881f26482eb04791e820089d78a4f112c70378207b75,
   libGLESv2.dll eabf05ff15c487d07a1e6fe18f880e3bc8068158985154c2cf6457707d63d9af).
   KEIN vulkan_dzn.dll. app-local CRT bleibt, keine Capability, keine PackageDependency.
2. Version → 0.1.0.7; scuwpp_meta.txt neu; signen; SHA256SUMS.txt auf artifacts/wp1-probe-wgl.
   (Gleiche Branch-Konvention; EGL-Artefakt ggf. als SCUWPP-Probe-0.1.0.7-egl.msix benennen.)

## Lauf (GENAU EIN Lauf, nach neuer Freigabe mit neuem Hash)

- Environment für diesen Lauf: `SDL_VIDEO_FORCE_EGL=1` und `SCUWPP_PROBE_PATH=egl`
  (Job-Runner muss beide Variablen setzen — das ist die einzige Lauf-Variable).
- GLES 3.2: Kontext-Anforderung OpenGLES 3.2; probe.gs_adjacency wird SKIPPED geloggt
  (GLES hat keine Geometry-Shader — erwartbar, kein FAIL-Kriterium im EGL-Pfad);
  Diagnose-Matrix läuft als plain (GL_TRIANGLES) gegen dieselben Shader (Version-Strings
  bleiben #version 330 core — Hinweis: falls der GLES-Kontext das ablehnt, ist das selbst
  ein exakter Befund mit Shader-Log).
- Bewertung analog: Draw/Finish/Readback-Marker entscheiden.

Erwartungsbild: EGL/Mesa GLES nutzt denselben GLon12/D3D12-Backend-Weg — ein
identischer Finish-Crash würde den Defekt pfadunabhängig zeigen; ein Durchlaufen
mit korrektem Readback würde den WGL-/GL-Kern-Pfad als den fehlerhaften Teil isolieren.
