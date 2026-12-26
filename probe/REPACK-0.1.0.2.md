# SCUWPP-Probe Repack 0.1.0.2 — App-local CRT (Anweisung an die Hauptsession)

Auslöser: VCLibs-Framework-Installation auf der Xbox Series S im Dev Mode **BLOCKED**
(`0x80073D02`, „resources it modifies are currently in use", kein schließbarer
Konsument im Panel; System-/Shell-Hintergrundprozesse). Siehe `EVIDENCE.md`, Meilenstein 1c.

## Warum das funktioniert

- `scuwpp_probe.exe` importiert **keine** `_APP`-CRT-DLLs (statisches CRT, verifiziert
  per PE-Import-Tabelle am Paket `66303b80…`).
- Nur die Provider-DLLs importieren hart: `SDL3.dll`, `libgallium_wgl.dll`, `z-1.dll`
  (WGL-Pfad) bzw. zusätzlich `libEGL.dll`, `libGLESv2.dll` (EGL-Pfad) →
  `VCRUNTIME140_APP.dll`, `VCRUNTIME140_1_APP.dll`, `MSVCP140_APP.dll`, `vccorlib140_app.DLL`.
- Gepackte (AppContainer-)Prozesse lösen DLL-Imports zuerst über den Paket-Root →
  app-local im Paket-Root liegende `_app`-CRT-DLLs werden gefunden, **ohne** das
  VCLibs-Framework-Paket installieren zu müssen.
- Quelle der DLLs: ausschließlich das bereits gepinnte, Microsoft-signierte
  `Microsoft.VCLibs.x64.14.00.appx` (SHA-256 `9c17b521…e74283`). **Keine** DLLs aus
  anderen Quellen. App-local-Weitergabe der VC-Runtimes ist von Microsofts
  Distributable-Code-Bedingungen gedeckt (privater PoC).

## Schritte (Hauptsession, Off-Device)

1. Entpacke `Microsoft.VCLibs.x64.14.00.appx` und übernimm **genau diese vier Dateien**
   in das Paket-Root (neben `SDL3.dll`):

   | Datei | SHA-256 |
   |---|---|
   | `vcruntime140_app.dll` | `b8acc56e87437e2dfbb6dfac36b99ee41562da1727dbc95535c2cd8ed3a538ad` |
   | `vcruntime140_1_app.dll` | `db894749cf8c88fe40057bb486415ca7f7a5988e7fa593070266682a93d9d858` |
   | `msvcp140_app.dll` | `40d3e4997d76ee34c3c3b276dc146b9feb8b7ac0032d2adccce1e81e481c9381` |
   | `vccorlib140_app.dll` | `6a32fd0052f6bdf5376120e8c5374f554ecead0d63925ddcd1d28c132d12ca25` |

2. Manifest: `PackageDependency Microsoft.VCLibs.140.00` **entfernen**; Version → `0.1.0.2`.
   Keine Capability hinzufügen (weiterhin keine!).
3. `scuwpp_meta.txt`: Payload-Hash neu (gleiches Verfahren wie 0.1.0.1).
4. Neu bauen, signen, SHA-256 des finalen MSIX ermitteln; alles unter
   `artifacts/wp1/` auf `artifacts/wp1-probe-wgl`, `SHA256SUMS.txt` aktualisieren.
5. **Kein** VCLibs/`dev.cer`-Multipart mehr nötig: Installation ist nur noch
   `SCUWPP-Probe-0.1.0.2.msix` (+ `dev.cer` falls die Konsole das Cert noch braucht).
6. Report an den Dirigenten/Vibe-Session: neue Paket-Hash, DLL-Hashes, Build-RC.
   Der Xbox-Lauf (genau 1×, WGL) braucht eine **neue Freigabe mit genau diesem Hash**
   (alte Freigaben decken neue Pakete nicht).

## Unverändert

Gleiche Probe-Binaries (SDL3-UWP `3.4.22-1`, Mesa `26.3.1`, Hashes `evidence/pe/wp0-sha256.txt`),
gleiche Capabilities (keine), gleiche Marker. Nur CRT-Auslieferungsweg und Manifest-Dependency
ändern sich — das ist die einzige Variable dieses Umbaus.
