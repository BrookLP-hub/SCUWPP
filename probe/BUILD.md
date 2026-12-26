# SCUWPP probe — build & package (for the user-controlled automation)

Voraussetzungen auf der Build-Maschine: Visual Studio mit UWP-Workload (Windows SDK),
SDL3-UWP `release-uwp-3.4.22-1` ZIP (SHA-256 siehe `EVIDENCE.md`), Mesa-UWP `26.3.1` ZIP
(SHA-256 siehe `EVIDENCE.md`).

## Schritte

1. Entpacke beide ZIPs (Hashes vorher prüfen: siehe `evidence/pe/wp0-sha256.txt`).
2. Kompiliere `probe/src/scuwpp_probe.cpp` gegen die SDL3-UWP-Header/libs:
   x64, `/MT` (statisches CRT vermeidet `_APP`-CRT-DLL-Fragen; falls `/MD`:
   `_APP`-VCRT-DLLs mitpaketieren), Subsystem-Entry über `SDL3.lib` + `vccorlib140_app`.
   SDL-Defines: `#define SDL_MAIN_USE_CALLBACKS 1` **vor** dem Include von `SDL3/SDL_main.h`
   (der Header stellt das Define nicht bereit). Die vier Callbacks
   (`SDL_AppInit/SDL_AppEvent/SDL_AppIterate/SDL_AppQuit`) sind implementiert;
   `SDL_AppQuit` ist ein verpflichtendes Noop fuer den UWP-SDL3-Fork.
3. Paket-Layout (GL-Pfad, WGL-Lauf — KEIN `vulkan_dzn.dll`):

```text
scuwpp_probe.exe
SDL3.dll                       (aus SDL-UWP.zip/bin)
opengl32.dll                   (aus 26.3.1.zip/bin)
libgallium_wgl.dll             (aus 26.3.1.zip/bin)
z-1.dll                        (aus 26.3.1.zip/bin)
Assets/logo.png                (Manifest-Assets)
appxmanifest.xml               (aus probe/, keine Capabilities)
scuwpp_meta.txt               (neu erzeugt, siehe unten)
```

EGL-Lauf (nur nach dokumentiertem WGL-Fehlschlag) zusätzlich: `libEGL.dll`, `libGLESv2.dll`;
Umgebung für diesen Lauf: `SDL_VIDEO_FORCE_EGL=1` und `SCUWPP_PROBE_PATH=egl`.

4. Erzeuge `scuwpp_meta.txt` mit einer Zeile:
   `package_sha256=<SHA-256 des finalen .msix/.appx>` (nach dem Signing einzusetzen und
   danach neu zu signieren oder als Content-Datei vor dem Signing mit endgültigem Hash
   des signierten Pakets — Praktikabelstes: Hash des Appx-Inhalts
   (Ordner-Hash der entpackten Payload) in die Datei schreiben; entscheidend ist, dass
   Probe-Log und Deployment-Doku denselben Hash zeigen.)
5. Signing/Deployment/Xbox-Lauf nur über die vom User gesteuerte Automatik, nach
   frischer Freigabe mit genanntem Hash.

## Marker (Auszug aus dem Bauauftrag, Abschnitt 7)

```text
SCUWPP_PROBE package_sha256=<hash>
SCUWPP_PROBE sdl=<revision> mesa=26.3.1 path=<wgl|egl>
SCUWPP_PROBE context requested=<...> obtained=<...>
SCUWPP_PROBE vendor=<...> renderer=<...> version=<...>
SCUWPP_PROBE shader name=<...> status=<...>
SCUWPP_PROBE frame index=60 present=ok readback=<wert>
SCUWPP_PROBE gamepad id=<...> button=<...> state=<...>
SCUWPP_PROBE result=<PASS|FAIL|BLOCKED> stage=<...> hr=<...>
```

PASS erfordert: Kontext + Capabilities, alle Probe-Shader kompiliert/gelinkt
(WGL-Pfad inkl. GS mit Triangles Adjacency), 60 präsentierte Frames, korrekter
Pixel-Readback, echte Gamepad-Eingabe, sauberer Exit, gesicherte Hashes/Logs/Screenshot.
Ein Clear Screen allein ist kein PASS.
