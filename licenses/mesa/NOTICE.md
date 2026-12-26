# Mesa-UWP Notice

- Quelle: https://github.com/XboxEmulationHub/mesa-uwp @ `f7979bc051a6620167a6034cb279bac28aeadcb7`, Tag `26.3.1`.
- Offizielles Binärpaket: `26.3.1.zip`, SHA-256 `fa21af753668225f1d7c6f180e51f3f1066a5bf01a5a8bb9e6f97e9186d2b083` (verifiziert 2026-12-26).
- Mesa core steht überwiegend unter MIT; Mesa nutzt jedoch per-file-Lizenzierung (MIT, MIT/X11, SGI-Free-B, Khronos-Lizenzen u.a., vgl. Upstream `docs/license.html`).
- **Lücke (benannt):** Weder das `26.3.1.zip` noch das `mesa-uwp`-Repo (GitHub-License-Feld: `null`) enthalten eine Top-Level-LICENSE-/Notice-Datei.
- Konsequenz für diesen privaten PoC: Nutzung dokumentiert, kein Vertrieb. **Vor jeder Distribution** müssen vollständige per-file-Notices für die konkret verwendeten Mesateile (mindestens GLon12/gallium-WGL-Pfad) erstellt werden.
- `vulkan_dzn.dll` wird für den OpenGL-Probe nicht benötigt und nicht paketiert.
- DXIL: siehe EVIDENCE.md WP0 Befund 6; keine `dxil.dll` im Paket; dynamische DXC-/DXIL-Referenzen; DXC `v1.8.2505.1` (Fremdprojekt-Referenz) ist keine Kompatibilitätszusage.
