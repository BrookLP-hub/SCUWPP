# SCUWPP — EVIDENCE.md

Jede Zeile hier ist ein belegtes Urteil, keine Behauptung. Format je Meilenstein:

```text
Milestone: PASS | FAIL | BLOCKED | INCONCLUSIVE
Scope: OFFDEVICE | XBOX
Commits:
Package SHA-256:
DLL hashes:
Commands and RCs:
Approval reference:
Hardware/model:
Log/screenshot paths:
Exact first failing marker:
Changed variables:
Unchanged controls:
Next single blocker:
```

---

## Milestone 0 — Setup und statische Gates (WP0)

```text
Milestone: PASS (WP0-Teilziele Pins/Hashes/Licenses/PE-Checks) — Teilziele off-device Build checks: BLOCKED (Sandbox-Toolchain)
Scope: OFFDEVICE
Commits: (folgt nach lokalem Commit; kein Push ohne Freigabe)
Package SHA-256: SDL-UWP.zip f4c22b3c091b71aebe07812bb14f520305b01ab4ea351ece35859b798df60743 (PIN MATCH)
               mesa-26.3.1.zip fa21af753668225f1d7c6f180e51f3f1066a5bf01a5a8bb9e6f97e9186d2b083 (PIN MATCH)
DLL hashes (aus den verifizierten ZIPs, sha256):
  SDL3.dll          abf5e58600cb0e547fac7873d4b8bc895f5c22c3bc0f54297df967f00830d76d
  opengl32.dll      00db15b3d316fc47ce7f04ba24d6500f53e9c125404b0e562b01ffd49ea624d5
  libgallium_wgl.dll a4b36c61c5e947dfe51577f35e46a22c54614effd97700ad56fc586bbe3de62e
  libEGL.dll        a92fe2e496a07f53dc8e881f26482eb04791e820089d78a4f112c70378207b75
  libGLESv2.dll     eabf05ff15c487d07a1e6fe18f880e3bc8068158985154c2cf6457707d63d9af
  libGLESv1_CM.dll  fea3284e634ba90550a1e0151cb1fc5ac6e955ee9187e9fc520617c818fc3c5c
  z-1.dll           ca8387c2787d42c14cccdbe715ef949b37e629de5a68b9f808c96479275f1347
  spirv_to_dxil.dll b1f6ea72ab5d04276b4ce4d76033c1a5b6056e147b2bcdb1113fdd1083ba5477
  vulkan_dzn.dll    d5fa774f8b5b5cd84877f898c8ed5e61afa47f0f55360d381295d30f14606eea (nicht benötigt für GL-Probe)
Commands and RCs:
  curl SDL-UWP.zip + sha256sum → MATCH (RC 0)
  curl mesa-26.3.1.zip + sha256sum → MATCH (RC 0)
  python3 pe_report.py (pefile) über SDL3.dll + alle mesa/bin/*.dll → RC 0
  gh api repos/BrookLP-hub/SCUWPP --jq '.private' → true (SCUWPP ist privat)
  git cat-file -t beb12f48… / bc7dc3a02… im Tiramisu-Clone → commit / commit (beide Pins existieren)
Approval reference: keine (WP0 ist rein statisch, kein Push, kein Hardware-Lauf)
Hardware/model: n/a (OFFDEVICE)
Log/screenshot paths: siehe evidence/pe-/*.txt (kopiert aus der Inspektion)
Exact first failing marker: keiner bei den statischen Checks;
  off-device Build checks BLOCKED: kein MSVC/UWP-SDK in der Agent-Sandbox (nur cmake/gcc verfügbar, RC verifiziert via `which`)
Changed variables: keine
Unchanged controls: alle
```

### Statische PE-Befunde (Scope: OFFDEVICE, kein Hardware-PASS ableitbar)

1. **Maschine/Subsystem:** Alle geprüften DLLs (SDL3.dll, opengl32.dll, libgallium_wgl.dll, libEGL.dll, libGLESv1_CM.dll, libGLESv2.dll, spirv_to_dxil.dll, vulkan_dzn.dll, z-1.dll) sind `AMD64`. SDL3.dll `WINDOWS_GUI`, Mesa-DLLs `WINDOWS_CUI` (für DLLs unkritisch). Alle `dynamic_base`+`nx`.
2. **CRT-Gate (VCRUNTIME140 ohne `_APP`):** Nicht vorhanden. Alle DLLs importieren ausschließlich `VCRUNTIME140_APP.dll`, `VCRUNTIME140_1_APP.dll`, `MSVCP140_APP.dll`, `vccorlib140_app.DLL` und UWP-API-Sets (`api-ms-win-core-*`, `api-ms-win-crt-*`). Funktionsniveau mitgeprüft (Import-Bindung je Funktion, nicht nur DLL-Name). → **Kein benannter CRT-Blocker auf DLL-Ebene.**
3. **AppContainer:** Mesa-DLLs tragen das APPCONTAINER-DllCharacteristic; SDL3.dll nicht (importiert aber WinRT/`RoGetActivationFactory`/`RoInitialize` und vccorlib140_app) — plausibel für UWP-Deployment, muss sich im Probe-Lauf bestätigen.
4. **SDL-API:** `SDL_RunApp` ist exportiert (1272 Exporte geprüft); `SDL_WinRTRunApp` und `SDL_GDKRunApp` sind **nicht** exportiert. Der Probe verwendet ausschließlich `SDL_RunApp`.
5. **Version-Strings:** SDL3.dll: `SDL-3.4.22-release-3.4.22-18-ga26646c48` (Pin-Commit `a26646c48` bestätigt). libgallium_wgl.dll: `Mesa 26.3.1 (git-f7979bc051)` (Pin-Commit `f7979bc051` bestätigt).
6. **DXIL-Gate (separat, benannt):** Das Mesa-Paket enthält **keine** `dxil.dll`. `libgallium_wgl.dll` enthält DXIL-/DXC-Verwendung (Strings `DXIL_DEBUG`, `nir_to_dxil failed`, dynamisches Laden via `LoadLibraryA`/`LoadLibraryExW`), `vulkan_dzn.dll` referenziert `dxcompiler.dll` dynamisch (für GL-Probe nicht benötigt). Kein statischer DXIL-Import in einer GL-relevanten DLL; ob zur Laufzeit `dxil.dll` für Shader-Signing geladen wird, entscheidet **nur der Hardware-Probe**. Falls der Probe einen DXIL-Fehler zeigt: Stop, exakter Fehler, dann Vorschlag einer offiziellen Microsoft-DXC-Quelle mit Hash/Lizenzprüfung (Referenz des Fremdprojekts DXC `v1.8.2505.1` ist keine Kompatibilitätszusage).
7. **SDL3.dll-Importe:** `d3d11.dll` (`D3D11CreateDevice`), `d3d12.dll` (ordinal-Import, 0 benannte Funktionen), `dxgi.dll` (`CreateDXGIFactory2/1`), `api-ms-win-gaming-deviceinformation-l1-1-0.dll` — Xbox-relevante Laufzeitpfade vorhanden.
8. **Off-Device-Build:** In der Agent-Sandbox existiert kein MSVC/UWP-SDK und kein Windows-Cross-Toolchain (verifiziert: `which dotnet msbuild cl x86_64-w64-mingw32-gcc` → leer). Probe-Build und Import-Checks müssen auf der Windows-Build-Maschine erfolgen. Ergebnis: `BLOCKED (Umgebung)`, kein Einfluss auf statische Gate-Qualität.
9. **Lizenz-Lücke (benannt):** Mesa-`26.3.1.zip` und Upstream-Repo `mesa-uwp` (Branch `uwp-26.3.1`, License-Feld `null`) enthalten keine Top-Level-LICENSE/Notice-Datei. Für den privaten PoC dokumentiert unter `licenses/mesa/NOTICE.md`; **vor jeder Distribution** müssen vollständige per-file-Notices (Mesa docs/license.html-Struktur) erstellt werden.
10. **Hardware-Warnung:** `jobucaldas/xboxnative` #176 dokumentiert, dass Mesa GLon12 auf Xbox Kontexte erreichte, aber PSO-/Draw-Fehler zeigte. Kein Hardware-PASS wird aus Off-Device-Daten angenommen.

Next single blocker (WP1): Freigabe für den ersten Xbox-Probe-Lauf (Gate 0) und Verfügbarkeit der Windows-Build-Maschine für den Probe-Build.

---

## Milestone 1 — native Grafikprobe (WP1)

Status: **OFFEN** — wartet auf Gate-0-Freigabe. Testfolge: WGL/default OpenGL 3.3 core → (nur nach dokumentiertem WGL-Fehlschlag) EGL/GLES 3.2 mit `SDL_VIDEO_FORCE_EGL=1` → Probe-Shader (VS/FS, std140-UBO, GS mit Triangles Adjacency), FBO + Pixel-Readback → 60 Frames present + Gamepad + sauberer Exit. Marker gemäß Abschnitt 7 des Bauauftrags.

## Milestone 2 — SC-Stabilitäts-A/B (WP2)

Status: **OFFEN**. Referenz (kein neues Ergebnis): `.68` endete mit `0xc0000374` auf TID 2828 bei einer 16-Byte-StringTable-Allokation vor `RENDERER.init()`. Genau eine diagnostische Änderung: `scuwpp_serial_unpack` (join direkt nach `thread.start()`, danach erst Mod-Scan/Boot/Audio/`RENDERER.init()`). Kein Existing-Files-Shortcut, keine Allocator-Änderung, keine Parallel-Änderungen im selben A/B.

## Milestone 3 — SC-Fenster-/Shader-Meilenstein (WP3)

Status: **OFFEN**. Voraussetzungen: WP2 ausreichend stabil; für SDL3-UWP-/Mesa-UWP-Provider zusätzlich WP1 PASS.

---

## Milestone 1 (Vorbereitung) — Probe-Source off-device

```text
Milestone: INCONCLUSIVE (nur Vorbereitung; kein Build, kein Lauf)
Scope: OFFDEVICE
Commits: (siehe git log, Branch vibe/scuwpp-wp0-7a77fc)
Package SHA-256: n/a (Paket existiert noch nicht)
Commands and RCs: g++ -std=c++17 -fsyntax-only -I<SDL3-UWP-3.4.22-headers> probe/src/scuwpp_probe.cpp → RC 0
Approval reference: Gate-0-Freigaben des Users (Push; Automatik für Build/Deployment; 1 kontingenter WGL-Lauf)
Hardware/model: n/a
Log/screenshot paths: n/a
Exact first failing marker: keiner (Syntax-Check sauber)
Changed variables: keine (nur neues Source-Artefakt probe/)
Unchanged controls: alle; kein host/-Code, keine Spieldateien
Next single blocker: Probe-Build + Deployment durch die vom User gesteuerte Automatik; Paket-SHA-256 muss vor dem Lauf genannt werden und zur kontingenten Gate-0-Freigabe passen.
```

Hinweise:
- Probe ist SDL3-Callback-App (`SDL_AppInit`/`SDL_AppEvent`/`SDL_AppIterate`, Entry über `SDL_RunApp` aus `SDL_main.h`); `SDL_WinRTRunApp` wird nicht verwendet (nicht exportiert, siehe WP0).
- WGL-Lauf: OpenGL 3.3 core, VS/FS + std140-UBO + GS (Triangles Adjacency), FBO + Pixel-Readback (Soll-Farbe 51,102,204,255), 60 Presents, Gamepad-Wartezeit 120 s.
- EGL-Lauf ist separat getriggert (`SCUWPP_PROBE_PATH=egl` + `SDL_VIDEO_FORCE_EGL=1`) und nur nach dokumentiertem WGL-Fehlschlag zulässig; GS ist im GLES-Pfad nicht verfügbar (wird als SKIPPED geloggt).
- Off-Device-Limit: `windows.h`-Abhängigkeit (`GetLastError`) ist auf dieser Sandbox nicht kompilierbar; der tatsächliche MSVC/UWP-Build geschieht in der User-Automatik.

---

## Korrektur zu Milestone 0, Befund 8 (Off-Device-Build)

Der WP0-Befund „BLOCKED (Umgebung)" war **zu eng geprüft**: `which dotnet msbuild …` prüfte nur MSVC-/MinGW-Werkzeuge. Die Hauptsession hat in derselben Sandbox einen funktionierenden Off-Device-UWP-Build nachgewiesen (clang-cl 19 / lld-link / xwin-Splat SDK 10.0.22621 / uwp-crossbuild-Wrapper / makemsix / osslsigncode). Befund 8 wird als **falsch-negativ korrigiert**; Off-Device-Build ist möglich und wurde ausgeführt (Scope bleibt OFFDEVICE).

## Milestone 1a — Probe-Build (Hauptsession, koordiniert durch User)

```text
Milestone: PASS (Build/Paketierung/Signatur, off-device) — kein Lauf-Urteil
Scope: OFFDEVICE
Commits: ec5ff40 (SDL-Callback-Entry linkfähig: SDL_MAIN_USE_CALLBACKS vor SDL_main.h, SDL_AppEvent(SDL_Event*), SDL_AppQuit-Noop), d2d86cb (VCLibs.140.00-Framework-Dependency, Version 0.1.0.1; benannter Grund, User-freigegeben; keine Capability)
Package SHA-256: SCUWPP-Probe.msix 66303b8022b9c1ccaf1fb8eb3e7abaae2eed6e07a7e0111af02ac84680175e34 (Branch artifacts/wp1-probe-wgl, Pfad artifacts/wp1/)
DLL hashes: ZIP- und alle Einzel-DLL-Hashes erneut PIN MATCH gegen evidence/pe/wp0-sha256.txt
Commands and RCs: clang-cl/lld-link-Build RC 0; Exe-PE geprüft: AMD64, AppContainer-Bit, Subsystem 6.02, statisches CRT, Apset-Reroute util→KERNELBASE, rtlsupport→ntdll (+RtlUnwindEx)
Approval reference: User-Freigabe für die Manifest-Abweichung (VCLibs-Dependency); Build-Review dieser Session (Diff ec5ff40/d2d86cb geprüft, Syntax-Check RC 0)
Hardware/model: n/a (OFFDEVICE)
Log/screenshot paths: n/a
Exact first failing marker: keiner
Changed variables: VCLibs.140.00-Dependency (benannter Grund: harte _APP-CRT-Imports, siehe 1b); keine Capability
Unchanged controls: alle übrigen; weiterhin kein runFullTrust/broadFileSystemAccess/expandedResources; kein vulkan_dzn.dll
Next single blocker: Installation + genau ein WGL-Lauf auf der Konsole
```

Review-Notiz dieser Session: Die Commits `ec5ff40`/`d2d86cb` sind minimal und korrekt; `probe/BUILD.md` wurde in dieser Session nachgebessert (falsche Angabe, `SDL_main.h` stelle `SDL_MAIN_USE_CALLBACKS` bereit).

## Milestone 1b — erster Konsolen-Lauf (Aktivierung)

```text
Milestone: BLOCKED
Scope: XBOX
Commits: (Paket aus 1a; Code-Stand d2d86cb)
Package SHA-256: 66303b8022b9c1ccaf1fb8eb3e7abaae2eed6e07a7e0111af02ac84680175e34
DLL hashes: siehe 1a; VCLibs: Microsoft.VCLibs.x64.14.00.appx 9c17b521f9d690a1f504da5108ed6eec5669eb3a8fd1331eef43e40d84e74283
Commands and RCs: Dev-Portal-Launch → HTTP 400, ErrorCode -2144927141; Konsolen-listApps → kein VCLibs-Paket installiert
Approval reference: kontingente Gate-0-Freigabe (1 WGL-Lauf); siehe Lauf-Disziplin-Notiz
Hardware/model: Xbox Series S
Log/screenshot paths: LocalState leer (0 Einträge); kein scuwpp_probe.log
Exact first failing marker: 0x8027025B ("Failed to launch the application"), Prozess stirbt im Loader vor jeglichem App-Code
Changed variables: keine (keine Variable wurde getestet — der Loader-Aktivierungs-Pfad schlug fehl)
Unchanged controls: alle
Next single blocker: VCLibs-Framework-Abhängigkeit — statischer Beweis: SDL3.dll, opengl32.dll, libgallium_wgl.dll, z-1.dll importieren hart VCRUNTIME140_APP.dll / VCRUNTIME140_1_APP.dll / MSVCP140_APP.dll / vccorlib140_app.DLL; diese liefert nur das VCLibs-Framework, das weder im Paket lag, deklariert war noch auf der Konsole installiert war. WP0 sah die Imports auf DLL-Ebene korrekt, stufte sie aber ohne Paket-Ebenen-Betrachtung als unkritisch ein — das war die Lücke (jetzt durch d2d86cb behoben).
```

Lauf-Disziplin-Notiz (protokollierenswert): Die Freigabe galt für genau einen Lauf; der User startete mehrfach manuell vom Dashboard. Die Probe ist zustandslos und berührt keine Spieldateien — kein A/B-Einfluss auf spätere Messungen. Für kommende Läufe gilt erneut: eine Freigabe deckt nur die genannte Laufzahl ab.

VCLibs-Provenance: `Microsoft.VCLibs.x64.14.00.appx` (SHA-256 s.o.) aus einem Mirror-Repo; Authentizität unabhängig über Microsoft-Signatur bewiesen (CN=Microsoft Corporation / Microsoft MarketPlace PCA 2011, alle Digests verifiziert). Bei Bedarf durch eine offiziellere Quelle ersetzbar.

---

## Milestone 2 (Vorbereitung) — host/-Worktree und scuwpp_serial_unpack

```text
Milestone: INCONCLUSIVE (Vorbereitung; kein Build, kein Lauf, keine ISO gelesen)
Scope: OFFDEVICE
Commits: (folgt; Branch vibe/scuwpp-wp0-7a77fc)
Package SHA-256: n/a
Commands and RCs: git apply --check 0001-scuwpp_serial_unpack.patch → RC 0 (clean); Submodule-Pins verifiziert: severed-chains ab5dfe5, tiramisu bc7dc3a
Approval reference: User-Freigabe „WP2 vorbereiten" (nur Off-Device-Arbeit; Läufe separat freizugeben)
Hardware/model: n/a
Log/screenshot paths: n/a
Exact first failing marker: keiner
Changed variables: keine im A/B-Sinne — nur Vorbereitung. Die A/B-Variable ist ausschließlich scuwpp_serial_unpack (Patch 0001), eine Änderung, nichts parallel.
Unchanged controls: Updater, Discord, Audio, Graphics unverändert im selben A/B; kein Existing-Files-Shortcut; keine Allocator-Änderung; SC-Submodule bleibt auf ab5dfe5 gepinnt (Änderung als Patch im privaten Repo)
Next single blocker: Installation + 1 WGL-Lauf (WP1, Paket 66303b80…) und danach Freigabe der kontrollierten WP2-Baseline-Läufe (normaler ISO-Rebuild)
```

Design-Notiz: Die Startup-Sequenz in `legend/core/GameEngine.start()` (SC @ ab5dfe5)
bestätigt den Bauauftrags-Pfad: `thread.start()` (Unpacker/Script-Patcher) → Mod-Scan/
Boot → Config/Audio → `SPU.init()` → `RENDERER.init()`. Der Patch fügt ausschließlich
das bedingte `thread.join()` nach `thread.start()` hinzu (plus Flag-Definition und
zwei LOGGER-Zeilen für die Reihenfolge-Evidenz).

---

## Milestone 1c — VCLibs-Framework-Installation im Dev Mode

```text
Milestone: BLOCKED
Scope: XBOX
Commits: Paket 0.1.0.1 (66303b8022b9c1ccaf1fb8eb3e7abaae2eed6e07a7e0111af02ac84680175e34), Code-Stand d2d86cb
Package SHA-256: 66303b8022b9c1ccaf1fb8eb3e7abaae2eed6e07a7e0111af02ac84680175e34
DLL hashes: VCLibs-Appx 9c17b521f9d690a1f504da5108ed6eec5669eb3a8fd1331eef43e40d84e74283 (Microsoft-signiert)
Commands and RCs: xbox.js-Installationsroute → Installationsstatus Code -2147009278 (0x80073D02, "resources it modifies are currently in use"); Konsolen-Panel: kein schließbarer Konsument sichtbar; listApps zeigte auch nach früherer Batch-Installation (Code 0 für die Probe) nie ein installiertes VCLibs-Paket
Approval reference: kontingente Freigabe galt für Installation+1 WGL-Lauf des Pakets 66303b80…; der Lauf fand nicht statt (Aktivierung erneut blockiert)
Hardware/model: Xbox Series S (Dev Mode)
Log/screenshot paths: sc-console Service-Log (02:50–02:51Z: Upload+Probe-Install Code 0, Launch 0x8027025B; anschließend VCLibs-Einzelversuch 0x80073D02)
Exact first failing marker: 0x80073D02 bei der VCLibs-Appx-Installation
Changed variables: keine getestet — erneut Aktivierungspfad blockiert
Unchanged controls: alle
Next single blocker: Framework-Sideloading im Xbox Dev Mode wird durch unschließbare System-/Shell-Hintergrundprozesse blockiert (plattformseitig; die im Panel sichtbaren Apps sind nicht der Verursacher). Umgehung: App-local-CRT-Repack 0.1.0.2 — siehe probe/REPACK-0.1.0.2.md. Die vier _app-CRT-DLLs aus dem gepinnten, Microsoft-signierten VCLibs-Appx kommen ins Paket-Root, die PackageDependency entfällt. scuwpp_probe.exe selbst importiert keine _app-CRT-DLLs (verifiziert am Paket per PE-Import-Tabelle), nur die Provider-DLLs.
```

Korrekturnotiz: Die frühere Annahme dieser Session, ein schließbarer Konsument (laufende App) verursache 0x80073D02, war falsch (User-Panel leer). Der Befund wird als Dev-Mode-Plattformlimit geführt; ein Gegenbeweis (erfolgreiche Framework-Installation auf dieser Konsole) liegt nicht vor.

---

## Milestone 1d — Repack 0.1.0.2 App-local CRT (Verifikation)

```text
Milestone: PASS (Paket-Verifikation, off-device) — kein Lauf-Urteil
Scope: OFFDEVICE
Commits: a3666a5 (Manifest), Artefakte auf artifacts/wp1-probe-wgl
Package SHA-256: SCUWPP-Probe-0.1.0.2.msix 5ff129168caff893e56768673c25e12a89f1c920f5fb80777fc5fc3ac146321b (von dieser Session am Artefakt nachgeladen und selbst verifiziert: MATCH)
DLL hashes (Verifikation am entpackten MSIX):
  vcruntime140_app.dll    b8acc56e87437e2dfbb6dfac36b99ee41562da1727dbc95535c2cd8ed3a538ad (MATCH Vorgabe)
  vcruntime140_1_app.dll  db894749cf8c88fe40057bb486415ca7f7a5988e7fa593070266682a93d9d858 (MATCH Vorgabe)
  msvcp140_app.dll        40d3e4997d76ee34c3c3b276dc146b9feb8b7ac0032d2adccce1e81e481c9381 (MATCH Vorgabe)
  vccorlib140_app.dll     6a32fd0052f6bdf5376120e8c5374f554ecead0d63925ddcd1d28c132d12ca25 (MATCH Vorgabe)
  SDL3.dll / opengl32.dll / libgallium_wgl.dll / z-1.dll — unverändert gegen evidence/pe/wp0-sha256.txt (MATCH)
Commands and RCs: git clone artifacts/wp1-probe-wgl → sha256sum MSIX MATCH; unzip + grep Manifest: PackageDependency 0 Vorkommen, Version 0.1.0.2, Capabilities 0; sha256sum aller CRT-/Provider-DLLs MATCH; scuwpp_meta.txt = ff9a4d9d2d2ddce45ba35f6d4814eec26c2e8da0c8894ca7e7816b512c17b2fa (== Meldung der Hauptsession)
Approval reference: User-Freigabe „Repack mit app-local CRT"; Build durch Hauptsession (Build-RC 0, Signatur/CA ok, makemsix-Round-Trip ok)
Hardware/model: n/a (OFFDEVICE)
Log/screenshot paths: n/a
Exact first failing marker: keiner
Changed variables: nur der CRT-Auslieferungsweg + Entfernen der Manifest-Dependency (eine Variable, benannt); Probe-Binaries, Capabilities, Marker unverändert
Unchanged controls: alle übrigen; kein vulkan_dzn.dll, keine dxil.dll aus Fremdpaketen
Next single blocker: Installation + genau 1 WGL-Lauf mit Paket 5ff129168caff893e56768673c25e12a89f1c920f5fb80777fc5fc3ac146321b — wartet auf frische Freigabe
```

---

## Milestone 1e — erster Lauf 0.1.0.2 (Black Screen, Prozess-Hang)

```text
Milestone: BLOCKED (Hang; Stage wegen gepufferter Log-Datei nicht beweisbar)
Scope: XBOX
Commits: Code-Stand dc25ef8/Manifest a3666a5; Paket 0.1.0.2
Package SHA-256: 5ff129168caff893e56768673c25e12a89f1c920f5fb80777fc5fc3ac146321b
Commands and RCs: Launch SCUWPP.Probe_jgt2thyfy5ex2!App → HTTP 200 (Aktivierung erfolgreich — App-local-CRT-Behebung bestätigt); pullLogs (dynamisch, Commit 0bac1b7) → LocalState-Scan fand /SCUWPP/probe/scuwpp_probe.log, aber Download HTTP 423 ("File locked by another process"), Datei 0 Bytes; Controller-Press: keine Reaktion
Approval reference: User-Freigabe für genau 1 WGL-Lauf mit diesem Pakethash — Lauf erfolgt und wird hier bewertet
Hardware/model: Xbox Series S (Dev Mode)
Log/screenshot paths: /storage/emulated/0/XboxLogs/2026-12-26T03-48-35-143Z/ (leer; Datei gesperrt); sc-console Service-Log 03:48Z (Browse-Fund + 423)
Exact first failing marker: kein Log-Inhalt (gepuffert, Prozess hängt) — bewiesener Zustand: Prozess lebt, Fenster schwarz, Log-Handle offen, Events werden nicht verarbeitet
Changed variables: keine (0.1.0.2-Lauf; keine Config-Änderung)
Unchanged controls: alle
Next single blocker: Hang-Stage unbekannt, weil SDL_IOStream erst beim Datei-Schluss schreibt. Fix: Rebuild 0.1.0.3 mit SDL_FlushIO nach jedem Marker + expliziten Stage-Markern (window_create, context_create, first_present) — siehe probe/REPACK-0.1.0.3.md. Danach genau 1 neuer Lauf (neue Freigabe mit neuem Hash).
```

Bewertungsdisziplin: Kein GL-FAIL und kein PSO-Fehler-Behaupten — bewiesen ist nur: Aktivierung OK, Prozess läuft, keine Event-Verarbeitung, kein Log-Flush. Ob SDL_CreateWindow, GL-Kontext oder der erste Present hängt, entscheidet erst der 0.1.0.3-Lauf. Die xboxnative-#176-Warnung (GLon12: PSO-/Draw-Fehler) bleibt als Hypothese im Raum, wird hier NICHT als Ergebnis geführt.

---

## Milestone 1f — 0.1.0.3-Lauf mit vollständigem Log (WGL)

```text
Milestone: BLOCKED (result=BLOCKED stage=gamepad-wait hr=0)
Scope: XBOX
Commits: Code 0.1.0.3 (Flush+Stage-Marker), Deploy über sc-console-Job-Runner (Vibe-Brook-Public 215ac88/d5a212f)
Package SHA-256: 478973b01e9ae1faf65e30f46c7a2f89ab40e2633044413801e044cd68e6135f (Hash-Gate bestanden); Payload-Meta ffcd9481373c007672c56ae1f554da91cf3ba33bc571639f78bf1dd21247b0bb (Log package_sha256 == Meta — Log und Paket gehören zusammen)
Commands and RCs: Install State Code 0; Launch HTTP 200; EXAKT EIN Lauf, WGL/default, keine Env-Variablen, keine Capabilities, keine dxil.dll; Probe beendete sich nach 120 s Gamepad-Wartezeit sauber selbst
Approval reference: User-Anweisung an die Hauptsession mit Hash-Gate 478973b0… — genau dieser Lauf
Hardware/model: Xbox Series S (Dev Mode)
Log/screenshot paths: scuwpp_probe.log (vollständig, oben im Bericht der Hauptsession); /srv/sc-console/sc-console/jobs/screenshot-1798257821070.png (post-exit)
Exact first failing marker: gamepad id=0 opened=0 (vor gamepad wait); readback px=0,0,0,255 expected=51,102,204,255
Changed variables: 0.1.0.3 (nur Beweis-Härtung: SDL_FlushIO je Marker + Stage-Marker; keine GL-Verhaltensänderung)
Unchanged controls: Provider-Binaries, Capabilities, Manifest-Struktur, WGL-Pfad
```

### Positive Teilergebnisse (erstmals XBOX-Beleg, nicht nur OFFDEVICE)

- **Window/CoreWindow:** create ok.
- **GL-Kontext:** requested OpenGL 3.3 core → obtained **4.6 (Core Profile) Mesa 26.3.1 (git-f7979bc051)**, vendor Microsoft Corporation, renderer **D3D12 (SraKmd_arden)** — Mesa GLon12-Weg über Anforderung.
- **Shader-Gates:** probe.vs=1, probe.fs=1, probe.gs_adjacency (Triangles Adjacency)=1, probe.program=1, std140_ubo=1, probe.fbo=1 — alle kompiliert/gelinkt.
- **Present:** first_present ok, 60 Frames präsentiert, sauberer Selbst-Exit.
- **DXIL-Gate: NICHT ausgelöst** — Kontext, nir_to_dxil-Shaderübersetzung (VS/FS/GS) und Present liefen ohne jeden dxil-Fehlermarker durch. Kein dxil.dll-Blocker im GLon12-Pfad dieses Laufes.

### Benannte Restblocker (genau zwei)

1. **Gamepad im AppContainer nicht sichtbar:** `SDL_OpenGamepad(0)` → opened=0; echte Button-Presses des Users erzeugten keine Events → wait-Timeout nach 120 s → result=BLOCKED stage=gamepad-wait. Relevanz über die Probe hinaus: SC/LWJGL nutzt SDL für Input — wenn der SDL3-UWP-Fork im Container keinen Controller sieht, betrifft das auch WP3. Nächster Schritt: Gamepad-Backend des SDL3-UWP-Forks prüfen (XInput vs. GameInput vs. WinRT), ggf. SDL-Hint/Backend-Klärung; kein Speculieren über Ursache.
2. **FBO-Readback MISMATCH (0,0,0,255 statt 51,102,204,255) — primär als Probe-Bug identifiziert:** Bei GL_TRIANGLES_ADJACENCY bilden die Vertices 0, 2, 4 das Dreieck (1, 3, 5 sind Adjacency). Das Testlayout legt das tatsächliche Dreieck auf die linke Bildhälfte; der gelesene Center-Pixel (128,128) liegt außerhalb → schwarz ist geometrisch erklärbar. Der MISMATCH beweist damit KEINEN Mesa-/GLon12-Draw-Fehler. Fix: 0.1.0.4 mit Adjacency-korrektem Layout (großes Dreieck auf 0/2/4, Center überdeckt) — erst danach ist der Readback ein gültiges GL-Draw-Statement. Die Screen-Beobachtung (schwarz/purple) bleibt bis dahin ohne beweiskräftige Aussage über die Draw-Qualität.

### Korrektur zu Meilenstein 1e

Der „Hang"-Befund löst sich auf: kein Present- oder Init-Hang — die 0.1.0.2-Variante lief mit anfangs gepuffert-unauffindbarem Log durch die 120-s-Gamepad-Wartezeit; HTTP 423 galt nur solange der Prozess lebte, und Controller-Presses kamen nie als Events an (siehe Blocker 1). 1e wird hiermit als INCONCLUSIVE/BLOCKED-aufgelöst dokumentiert; 1f ist das maßgebliche Urteil.

### Urteil und Konsequenz

WP1 gesamt: **BLOCKED** (Controller-Input-Kriterium unerfüllt; Readback-Kriterium durch Probe-Bug wertlos). Kein Hardware-PASS. **Der Provider wird nicht in SC integriert** (WP3-Voraussetzung WP1 PASS nicht erfüllt). Track A (WP2) läuft unabhängig weiter.

---

## Milestone 1g — 0.1.0.4-Lauf (Gamepad gelöst, Readback FAIL persistiert)

```text
Milestone: FAIL (result=FAIL stage=readback hr=0)
Scope: XBOX
Commits: Source 4d04c97 + Manifest-Bump 7bf1f85; Paket 0.1.0.4
Package SHA-256: e4b971db867f21de4a126d41b25dce94896ef6367b707fc21ac3ee400ee371f5 (verifiziert); Payload-Meta 8419abf99d235646d09125d326c6b43260b67422cc43d6d970459d8ff918d64d (Log == Meta)
Commands and RCs: Job-Runner mit Hash-Gate bestanden; Install Code 0; Launch HTTP 200; EXAKT EIN Lauf, WGL/default
Approval reference: User-Freigabe für genau diesen Hash und 1 Lauf
Hardware/model: Xbox Series S (Dev Mode)
Log/screenshot paths: scuwpp_probe.log (vollständig, im Hauptsession-Bericht); Screenshot /srv/sc-console/sc-console/jobs/screenshot-1798258495566.png (post-exit)
Exact first failing marker: readback px=0,0,0,255 expected=51,102,204,255 (nach wie vor allen shader-status-1-Markern)
Changed variables: 0.1.0.4 (Geometrie-Layout + Gamepad-Diagnostik)
Unchanged controls: Provider-Binaries, Capabilities, WGL-Pfad
```

### Blocker 1 (Gamepad): GELOST

`gamepad joysticks=2 gamepads=1`, `opened=1`, `open_error=-`, echte Eingabe als Event
registriert (`gamepad id=2 button=0 state=1`), Probe beendete sauber. WGI liefert
Device-Statics im AppContainer. (0.1.0.3 `opened=0` war Enumerations-/Timing-bedingt,
nicht reproduzierbar.)

### Blocker 2 (Readback): FAIL persistiert — ABER zwei Probe-seitige Verdächtige bleiben

1. **GS-Index-Bug (Probe, identifiziert):** Der 0.1.0.4-Fix korrigierte nur den
   Vertex-Puffer, nicht den Geometry-Shader — der GS las weiterhin `gl_in[0..2]`
   statt `gl_in[0],[2],[4]`. Das 0.1.0.4-emittierte Dreieck hatte den Readback-Pixel
   nur exakt auf der Kante (Grenzwertfall, plausibel schwarz). 
2. **UBO-Null-Lesung (Probe-Verdacht):** `0,0,0,255` ist auch mit schwarzen Fragmenten
   (u_color=0) vereinbar — im Readback von Clear-Schwarz nicht unterscheidbar, und
   auch ein unsichtbares dunkles Dreieck auf dunklem Grund passt zur Screen-Beobachtung.

Bewertungsdisziplin: 0.1.0.4 allein beweist daher noch KEINEN GLon12-Draw-Fehler.
Andererseits war die 0.1.0.3-Geometrie (versehentlich, wegen desselben GS-Bugs mit
damaliger Vertex-Reihenfolge) tatsächlich deckend — dieser Datenpunkt spricht für
einen echten Draw-/GS-Pfad-Befund. Beide Erklärungen bleiben bis zur Diagnose-Matrix offen.

### 0.1.0.5-Diagnose-Matrix (im Source vorbereitet, Commit folgt)

Ein Lauf, drei getrennte Draw+Readback-Messungen in dasselbe FBO:
- `diag name=plain_const_noubo` — VS+FS mit konstanter Farbe, kein UBO, kein GS → isoliert den Draw-Pfad
- `diag name=plain_ubo` — VS+FS mit std140-UBO, kein GS → isoliert UBO
- `diag name=gs_ubo` — VS+GS(fix: gl_in[0],[2],[4])+FS mit UBO → Hauptpfad
Dazu: GS-Index-Fix, zweites VAO für GL_TRIANGLES-Draws, UBO-Block-Binding auch für das
UBO-Programm. Urteilslogik: PASS nur, wenn alle drei `status=ok` + Gamepad + 60 Frames.

Interpretationsmatrix für den nächsten Lauf:
- plain_const_noubo=MISMATCH → GLon12-Basis-Draw-Pfad defekt (echter Provider-Befund, keine SC-Integration, EGL-Pfad separat entscheiden)
- plain_const ok, plain_ubo=MISMATCH → UBO/std140-Pfad defekt
- beide plain ok, gs_ubo=MISMATCH → GS-Pfad defekt (kritisch für SC, da tmd.gsh GS nutzt)
- alle ok → 0.1.0.4 war Probe-Bug-artefakt; WP1 erreicht PASS, falls Gamepad + Frames erfüllt

---

## Milestone 1h — 0.1.0.5-Lauf (Crash im ersten Plain-Draw)

```text
Milestone: FAIL (Prozess-Crash vor dem ersten diag-Marker; keine diag-Ergebnisse)
Scope: XBOX
Commits: Source 34ded21; Paket 0.1.0.5
Package SHA-256: 547040784f26f31ead033db7efca19373a3d7d115770cf6b711506595050c211 (Hash-Gate bestanden); Payload-Meta 0b3c21abc426000ff8b5b9c8bbc5a387c2415fd1cd8907bf9035915a57d3e2d8 (Log == Meta)
Commands and RCs: Install Code 0; Launch HTTP 200; GENAU EIN Runner-Lauf; Kill-Versuche trafen auf toten Prozess (-2147483635) — Prozess starb vor Ablauf der Wartezeit
Approval reference: kontingente User-Freigabe für genau 1 Lauf mit Hash-Gate
Hardware/model: Xbox Series S (Dev Mode)
Log/screenshot paths: scuwpp_probe.log (endet nach probe.fbo-Marker); Screenshot /srv/sc-console/sc-console/jobs/screenshot-1798259346105.png (post-crash)
Exact first failing marker: LOG ENDET nach "shader name=probe.fbo status=1" — Crash zwischen FBO-Setup und erstem diag-Marker; fehlender erster Marker wäre diag name=plain_const_noubo stage=useprogram begin
Changed variables: 0.1.0.5 (Diagnose-Matrix: zweites VAO, plainprogram/uboprogram, erstmals Plain-Draw ohne GS)
Unchanged controls: Provider-Binaries, Capabilities, WGL-Pfad, Gamepad-, Present-, Fenster-Logik
```

### Lauf-Disziplin-Notiz

Der Runner-Lauf war freigegeben; der User startete danach manuell nach (identisches
Crash-Verhalten). Das war ein weiterer Lauf über die Freigabe hinaus — protokolliert;
zustandslose Probe, kein A/B-Messwert betroffen. Für künftige Läufe gilt weiterhin:
eine Freigabe deckt nur die genannte Laufzahl.

### Befund und Bewertung

- **Bewiesen:** Prozess-Crash (harter Tod, Autoquit) im ersten Plain-Draw-Pfad
  (GL_TRIANGLES, 3 Vertices, prog_plain, vao_tri) — dieser Pfad lief in dieser Form
  nie zuvor. Der bis dahin stabile 0.1.0.4-Pfad (GS-Programm + Adjacency-Draw) hatte
  60 Presents geschafft, wenn auch ohne sichtbares/nachlesbares Draw-Ergebnis.
- **Noch NICHT bewiesen:** welcher GL-Aufruf genau killt (glUseProgram? BindVertexArray?
  glDrawArrays? glFinish?) — die Markierung war zu grob. Ein Crash im Draw-Aufruf
  wäre ein starker GLon12-Provider-Befund; ein Crash im Setup/Bind bliebe auch
  probe-seitig erklärbar (falscher Funktionspointer wäre nur theoretisch — alle
  Aufrufe liefen in 0.1.0.4 bereits).
- Alle Shader-Gates inkl. der neuen Programme: status=1; std140_ubo main_block=0 ubo_block=0.

### 0.1.0.6-Vorbereitung (im Source, Commit folgt)

- Diagnose-Reihenfolge getauscht: **gs_ubo zuerst** (bekannt stabiler Pfad) — damit
  gibt ein Lauf selbst dann den GS-Pfad-Readback her, wenn die Plain-Draws danach craschen.
- Feinmarkierung je GL-Aufruf: stage=useprogram begin/ok, bindvao ok, clear ok,
  draw begin/ok, finish ok, readpixels ok — der Crash liegt danach auf den exakten
  Aufruf festgelegt.
- Interpretationsmatrix (0.1.0.6): draw-Crash bei plain → GLon12-Draw-Pfad-Befund
  (Provider nicht SC-integrieren); Setup-/Bind-Crash → probe-seitige Ursache prüfen;
  alle ok → 0.1.0.5-Crash war Reihenfolge-/VAO-Artefakt und WP1 kann PASS erreichen.

---

## Milestone 1i — 0.1.0.6-Lauf (Crash aufrufgenau: glFinish nach Plain-Draw)

```text
Milestone: FAIL (Prozess-Crash in glFinish nach Plain-Draw; gs_ubo komplett durchlaufen, Readback MISMATCH)
Scope: XBOX
Commits: Source a0bf3cd; Paket 0.1.0.6
Package SHA-256: 54016efed9e7f5c966515ad72bde0bff4530feab225887d178b93158db524460 (Hash-Gate bestanden); Payload-Meta 403409d95b6a2913b4420956feb0232266f3be679e2717aae72c9296432336a9 (Log == Meta)
Commands and RCs: Install Code 0; Launch HTTP 200; GENAU EIN Lauf, keine Nachstarts; Kill-Kandidat traf toten Prozess
Approval reference: kontingente User-Freigabe für genau 1 Lauf mit Hash-Gate
Hardware/model: Xbox Series S (Dev Mode)
Log/screenshot paths: scuwpp_probe.log (vollständig bis Crash); Screenshot /srv/sc-console/sc-console/jobs/screenshot-1798259953061.png (post-crash)
Exact first failing marker: letzter erreichbarer Marker "diag name=plain_const_noubo stage=draw ok"; erwartet nächster "stage=finish ok" → KILL in/an glFinish unmittelbar nach dem Plain-Draw (GL_TRIANGLES, 3 Vertices, prog_plain, vao_tri)
Changed variables: 0.1.0.6 (nur Feinmarkierung + Diagnose-Reihenfolge; keine GL-Verhaltensänderung)
Unchanged controls: Provider-Binaries, Capabilities, WGL-Pfad
```

### Beweislage (aufrufgenau)

1. **KILL-Punkt:** glFinish nach dem ersten Plain-Draw (ohne GS). useprogram/bindvao/
   clear/draw überlebten alle (Marker ok). NICHT der Draw, NICHT Setup/Bind.
2. **GS-Pfad komplett stabil:** gs_ubo durchlief useprogram→bindvao→clear→draw→finish→
   readpixels vollständig — derselbe glFinish-Aufruf, dieselbe Codezeile, nach GS-Draw
   ohne Crash. Der Unterschied ist allein der GL-Pipeline-State → **treiberseitiger
   Defekt im GLon12-Stack (Mesa 26.3.1, D3D12/SraKmd_arden)** bei Flush eines
   Nicht-GS-Rasterisierungspfads. Probe-seitig nicht erklärbar (identische Aufrufe).
3. **gs_ubo-Readback: MISMATCH (0,0,0,255)** — Draw+Readback überleben, Ergebnis
   bleibt schwarz; UBO-Null-Lesung vs. Draw-leer bleibt in diesem Pfad unresolved
   (plain_const_noubo hätte das geklärt, crashte im Finish davor).
4. plain_ubo wurde nicht erreicht. Alle Shader-Gates status=1.

### Urteil WP1 (WGL-Pfad)

**FAIL mit exakt benannter Stage** — der dokumentierte WGL-Fehlschlag im Sinne des
Bauauftrags (Abschnitt 7, Testfolge-Ziffer 2) liegt vor:
- Kontext/Capabilities: ok (GL 4.6 core)
- Shader-Gates: ok
- Present: ok (0.1.0.4)
- Draw-/Flush-Pfad: **harter Prozess-Crash** (glFinish nach Plain-Draw); GS-Pfad-Draw
  liefert schwarz
- Damit: KEIN PASS, Provider (Mesa 26.3.1 WGL/GLon12 in dieser Kombination mit
  SDL3-UWP 3.4.22-1) wird **nicht in SC integriert**.

### Nächster Schritt gemäß Bauauftrag

EGL/GLES-3.2-Messung (SDL_VIDEO_FORCE_EGL=1, SCUWPP_PROBE_PATH=egl) als zweite
Testfolge-Ziffer — nur nach dokumentiertem WGL-Fehlschlag, der hiermit vorliegt.
Repack 0.1.0.7: gleiche Source (a0bf3cd), zusätzlich libEGL.dll + libGLESv2.dll im
Paket; GLES-Pfad hat keine Geometry-Shader (Probe loggt probe.gs_adjacency SKIPPED);
Diagnose-Matrix läuft mit prog (VS+FS, GL_TRIANGLES). Kein vulkan_dzn.dll.

---

## Milestone 1j — EGL-Lauf-Vorbereitung BLOCKIERT (Env-Mechanismus fehlt) + Lösung Option B

```text
Milestone: BLOCKED (aufgelöst durch Option B; Lauf nicht verbraucht)
Scope: OFFDEVICE (Analyse) / XBOX (Launch-API-Verifikation durch Hauptsession)
Commits: Paket 0.1.0.7-egl gebaut (8300d4b178ccb442718f61c286a999efdd2b0aa66d9113da27d64059a0ba6121, Payload-Meta 08ad495d…aa1), Manifest-Bump dbd7d95
Commands and RCs: Build-RC 0; Launch-API-Recherche: /api/taskmanager/app kennt nur appid+package — kein Env-Mechanismus im Xbox Dev Mode (WDP-Referenz + Xbox-One-Research-Wiki, durch Hauptsession verifiziert)
Approval reference: kontingente EGL-Lauf-Freigabe NICHT verbraucht (kein Start)
Hardware/model: n/a
Exact first failing marker: keiner — Lauf zu Recht nicht gestartet
Changed variables: keine
Unchanged controls: alle; 0.1.0.7-egl-Paket bleibt unverändert liegen
Next single blocker: EGL-Auswahlkanal in die Probe — Option B (Meta-Datei) umgesetzt, siehe unten
```

### Option B umgesetzt (Source-Änderung, freigabepflichtig — Commit folgt)

- Die Xbox-Dev-Mode-Launch-API bietet keinen Env-Mechanismus (verifiziert); die
  Env-basierte Pfadwahl der Probe wäre auf der Konsole nie aktivierbar gewesen.
- `SDL_HINT_VIDEO_FORCE_EGL` existiert im gepinnten SDL 3.4.22
  (`SDL_hints.h:3827`, verifiziert am SDL3-UWP-Quellstand) — das Hint-Äquivalent
  der Env-Variable.
- Source-Änderung (minimal, Syntax-Check RC 0):
  1. `scuwpp_meta.txt` (bereits paketintegraler, hash-gedeckter Kanal) kann jetzt
     eine Zeile `path=egl` enthalten.
  2. Die Probe liest sie in `load_meta()` und setzt bei `egl` vor `SDL_Init`
     `SDL_SetHint(SDL_HINT_VIDEO_FORCE_EGL, "1")` (plus SDL_Log-Marker als Beleg).
  3. `run_probe()` wählt den Pfad über die Meta-Variable statt über die Env.
- Vorteil: Die Lauf-Variable ist die Meta-Zeile im signierten Paket — hash-gedeckt,
  testbar, kein Dev-Portal-Env nötig. Default bleibt `wgl` (ohne Meta-Zeile).

---

## Milestone 1k — 0.1.0.8-Lauf INKONSEQUENT (Meta-Parsing-Bug; WGL statt EGL)

```text
Milestone: INCONCLUSIVE als EGL-Messung (Lauf war unbeabsichtigt WGL); WGL-Crash-Reproduktion: bestätigt
Scope: XBOX
Commits: Source f997a11; Paket 0.1.0.8-egl
Package SHA-256: c5a7b39e46ae008e0c238f8737f7c5517384bb155387f17d320201a525141444 (Hash-Gate bestanden); Payload-Meta 2038700bd31a1630894b8235406b6b800ddd3673d6ffd10852361882e2cac073 (Log == Meta; Meta wurde gelesen)
Commands and RCs: Install Code 0; Launch HTTP 200; GENAU EIN Lauf; keine Env-Variablen (korrekt, da nicht setzbar)
Approval reference: kontingente EGL-Freigabe wurde für einen unbeabsichtigt-WGL-Lauf verbraucht; Antrag auf Übertragung auf den korrigierten Build (analog 0.1.0.2-Präzedenzfall)
Hardware/model: Xbox Series S (Dev Mode)
Log/screenshot paths: scuwpp_probe.log (path=wgl-Sequenz, identisch zu 0.1.0.6); Screenshot /srv/sc-console/sc-console/jobs/screenshot-1798260520825.png
Exact first failing marker: (als WGL-Lauf) identisch zu 1i: Kill nach "plain_const_noubo stage=draw ok", erwartet "finish ok"
Changed variables: unbeabsichtigt keine (Meta-Parsing-Bug ließ path=wgl-Default wirken)
Unchanged controls: alle; Provider-Binaries, Capabilities
```

### Ursachen (beide probe-seitig, beide identifiziert und gefixt)

1. **Meta-Parsing-Bug (f997a11):** `sscanf(contents, "path=%15s", …)` matcht nur am
   Stringanfang; die `path=`-Zeile steht nach `package_sha256=` in Zeile 2 und wurde
   nie gelesen. `g_probe_path` blieb `wgl`. — Fix: zeilenweises Parsing
   (String-Zerlegung an \n, sscanf pro Zeile).
2. **Hint-Timing-Bug (bei der Fix-Review zusätzlich entdeckt):** Der Hint wurde erst
   NACH `SDL_Init(SDL_INIT_VIDEO)` gesetzt — `WINRT_CreateDevice` liest
   `SDL_HINT_VIDEO_FORCE_EGL` aber bereits während `SDL_Init(VIDEO)`
   (`SDL_winrtvideo.cpp:271`, am gepinnten SDL-Quellstand verifiziert). Selbst mit
   korrektem Parsing hätte EGL also nie gegriffen. — Fix: `load_meta()` + Hint-Setzung
   vor `SDL_Init`; Beleg-Marker (`meta path=… hint_video_force_egl=…`) erst nach
   Öffnen der Log-Datei via `marker()` (der 0.1.0.8-Hint-Marker lief über SDL_Log und
   konnte prinzipbedingt nie im Datei-Log erscheinen — dritter Bug, mitgefixt).

### Wert des Laufs: WGL-Crash-Reproduktion

Die 0.1.0.8-Ausführung reproduziert den 0.1.0.6-Befund EXAKT (2 Läufe, 2 Pakete,
identischer Kill-Punkt nach `plain_const_noubo stage=draw ok`): der glFinish-Crash
nach Plain-Draw ist damit **deterministisch bestätigt**. Der Befund 1i
(GLon12-Defekt, WGL-Pfad FAIL) wird dadurch repro-belegt; am Urteil ändert das nichts.

### Nächster Schritt

Rebuild 0.1.0.9-egl mit dem korrigierten Parsing + Hint-Timing (Source-Commits folgen);
EGL-Freigabe-Übertragung beantragt. Erwartete Log-Sequenz des 0.1.0.9-egl-Laufs:
`meta path=egl hint_video_force_egl=1` → `context requested=OpenGLES 3.2` →
GS SKIPPED → Diagnose-Matrix ohne GS.

---

## Milestone 1l — 0.1.0.9-egl-Lauf (echter EGL-Lauf; Kontext scheitert) — WP1-ENDURTEIL

```text
Milestone: FAIL (EGL: eglCreateContext schlägt fehl; WGL: deterministischer glFinish-Crash + schwarzer Readback)
Scope: XBOX
Commits: Source a6a97b2; Paket 0.1.0.9-egl
Package SHA-256: bac83d4b7b9b9d82746c88915807b76990eed9af4cd027d9e93f010e12356cdc (Hash-Gate bestanden); Payload-Meta 202373ddd840abe9b86032b604fdaccf8736fa54edb97ffd7e3d44ab76d1e19d (Log == Meta)
Commands and RCs: Install Code 0; Launch HTTP 200; GENAU EIN Lauf, keine Nachstarts
Approval reference: übertragene EGL-Freigabe (User), genau dieser Hash
Hardware/model: Xbox Series S (Dev Mode)
Log/screenshot paths: scuwpp_probe.log (vollständig); Screenshot /srv/sc-console/sc-console/jobs/screenshot-1798261148474.png
Exact first failing marker: context requested=OpenGLES 3.2 obtained=NONE … "Could not create EGL context (call to eglCreateContext failed, reporting an error of EGL_SUCCESS)" → result=FAIL stage=context hr=0
Changed variables: path=egl (Meta-Zeile im hash-gedeckten Paket; Beweiskriterium erfüllt: requested=OpenGLES 3.2, path=egl, hint_video_force_egl=1)
Unchanged controls: Provider-Binaries, Capabilities, Layout
```

### WP1-ENDURTEIL (SDL3-UWP 3.4.22-1 + Mesa-UWP 26.3.1, Xbox Series S Dev Mode)

**FAIL — der Provider wird nicht in SC integriert.** Beide GL-Pfade vermessen:

| Pfad | Kontext | Shader | Draw/Flush | Readback | Present | Urteil |
|---|---|---|---|---|---|---|
| WGL/GL 3.3 core→4.6 | ok (GLon12/D3D12, SraKmd_arden) | alle Gates ok inkl. GS Triangles Adjacency | **deterministischer Prozess-Crash in glFinish nach Plain-Draw (2× reproduziert, aufrufgenau)** | schwarz (gs_ubo MISMATCH 0,0,0,255) | 60× ok (0.1.0.4) | FAIL |
| EGL/GLES 3.2 | **fehlgeschlagen** (eglCreateContext, Fehlercode EGL_SUCCESS — keine Fehlerursache geliefert) | n/a (kein Kontext) | n/a | n/a | n/a | FAIL |

- DXIL-Gate: über alle Läufe nie ausgelöst (kein dxil.dll-Fehlermarker) — kein DXIL-Blocker im GLon12-Pfad.
- Gamepad: gelöst (WGI im AppContainer, echte Eingabe als Event registriert).
- Konsistenz mit der Vorwarnung jobucaldas/xboxnative#176 (GLon12: Kontexte ja, PSO-/Draw-Fehler).
- Nicht behauptet: kein Hardware-PASS irgendeiner Stufe; keine Ursache für EGL_SUCCESS-Meldung (hypothetisch Surface-/Backend-Verfügbarkeit — unbelegt, offen); die `0xc0000374`-Heap-Frage ist WP2-Thema und von WP1 unberührt.

### Konsequenzen

1. WP3-Voraussetzung „WP1 PASS für den SDL3-UWP/Mesa-UWP-Provider" ist **nicht erfüllt**; der Provider wird nicht integriert. Für WP3 bleibt als Alternative der Test des vorhandenen Tiramisu-SDL/GL-Wegs (Bauauftrag Abschnitt 9: ausdrücklich zuerst testbar; roher SDL3.dll-Swap bleibt verboten).
2. WP2 (SC-Stabilitäts-A/B, `scuwpp_serial_unpack`) ist vom WP1-FAIL nicht blockiert und ist der nächste aktive Track.
3. Keine „endlosen Provider-Wechsel" (Randbedingung 9): Weitere Provider-Binaries nur mit benanntem technischen Grund und separater Freigabe.

---

## Milestone WP2-Prep — SC-Stabilitäts-A/B vorbereitet (off-device, keine ISO-Läufe)

```text
Milestone: PREP COMPLETE (A/B-fähig; kein Lauf ausgeführt — ISO-Freigabe ausstehend)
Scope: host/ (SC ab5dfe5 + Tiramisu bc7dc3a)
Commits: Branch vibe/scuwpp-wp0-7a77fc; serial-Jar aus Patch 0001-scuwpp_serial_unpack + Flag-Hoist
Jar SHA-256 normal:  f6bd71b91efd5a7f2679ca10640b2f63bc11671a474c53a80ee99626a4c89e4a (Referenz, unverändert)
Jar SHA-256 serial: 8d2407da158858f2ba6a9decd386b6f17db4c8aade0311f875a8401d92bd1835 (Basis-Parität: ab5dfe5+use-existing-files+serial)
MSIX SHA-256:       1bad8abe903a7f92d5902c86d30b0329216a70747fcca3f3835fea3acdf4cf4c (v0.2.54.68 Release-Asset, gegen SHA256SUMS verifiziert, unangetastet)
Commands and RCs: gradlew jar → BUILD SUCCESSFUL RC 0 (Temurin 25.0.5.1); Applier-Clean-Check RC 0
Changed variables: genau eine pro Lauf — Jar-Inhalt unter festem Classpath-Namen (normal/serial)
Unchanged controls: MSIX .68, Updater/Discord/Audio/Graphics an, kein Existing-Files-Shortcut, keine Allocator-Änderung
```

Entscheidungen: A=(a) .68-CI-Build wiederverwenden, nur JAR-Swap (Empfehlung Dirigent);
B=(a) zwei Jars, serial mit auf true gehoistetem Flag — dokumentierte Abweichung, da kein
Env/-D-Mechanismus im Dev Mode (WP1 1j/1l). Korrektur zum Auftrag: das Referenz-"normal"-Jar
enthält den use-existing-files-Patch (Default false, inert); das serial-Jar wurde auf exakt
dieser Basis gebaut, damit die A/B-Variable pro Lauf eindeutig bleibt. Details, Ablauf und
PASS/STOPP-Kriterien: `evidence/wp2/wp2-ab-prep.md`. ISO-Läufe erst nach Freigabe des
Dirigenten (fester Hash, Laufzahl, Reihenfolge); der Agent liest keine ISO.

### WP2-Prep Nachtrag — Class-Stufen-Parität verifiziert (Commit folgt)

Der Ein-Variablen-Anspruch wurde byte-verifiziert: serial-Jar (v2, SHA-256
`aed03d9c45c9b46f1031627fb9413aadfcf8537a75de4dd6f52acc0eebec8809`, replaces v1
`8d2407da…`) vs. deploytes normal-Jar (`f6bd71b9…`): 1588 Einträge, **genau eine
Differenz — `legend/core/GameEngine.class`**. Erforderlich war die Replikation der
Referenz-Build-Metadaten in `Version.java` (BUILD=1816, HASH=ab5dfe5-existing-files,
CHANNEL=release, TIMESTAMP=null; aus dem Referenz-Classfile rekonstruiert), da diese
Konstanten per Inlining in 7 Classfiles stehen. Details: `evidence/wp2/wp2-ab-prep.md`.
