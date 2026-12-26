# probe/ — unabhängiger nativer Grafik-Probe (WP1)

Kein JVM, keine Spieldateien, keine SC-Abhängigkeiten. Getrennt von `host/`, damit ein Grafikfehler nie als JVM-Fix verkauft wird.

- Native UWP-App mit **`SDL_RunApp`** (nicht `SDL_WinRTRunApp`).
- Binaries: ausschließlich offizielles SDL3-UWP `3.4.22-1` und Mesa-UWP `26.3.1` (Hashes in `EVIDENCE.md`).
- Capabilities: keine (`runFullTrust`, `broadFileSystemAccess`, `expandedResources` ausdrücklich nicht). Jede zusätzliche Capability braucht benannten technischen Grund + Freigabe.
- Paketiert werden nur die GL-Pfad-DLLs: `SDL3.dll`, `opengl32.dll`, `libgallium_wgl.dll`, `z-1.dll`; EGL-Pfad zusätzlich `libEGL.dll`, `libGLESv2.dll`. **Kein** `vulkan_dzn.dll`.
- Eine Variable pro Lauf: erst WGL/default OpenGL 3.3 core; EGL/GLES 3.2 nur nach dokumentiertem WGL-Fehlschlag.
- Marker-Log gemäß Abschnitt 7 des Bauauftrags (`SCUWPP_PROBE …`).

Status: Source-Erstellung aussteht; Xbox-Läufe erst nach Gate-0-Freigabe.
