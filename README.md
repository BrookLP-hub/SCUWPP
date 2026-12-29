# SCUWPP

Severed Chains (Legend of Dragoon) on Xbox Series X|S Developer Mode — UWP x64 port.

Status: **Spike 1 is built on Windows CI and partially console-verified on a
physical Xbox Series S in Dev Mode.** App activation, the 5120 MB Game Mode
memory cap, and the W^X/JIT instruction probe passed on hardware on
2026-12-28. The embedded Corretto 25 JVM still does not load; current builds
isolate packaged CRT dependency loading with per-DLL logs. See
[spike1/README.md](spike1/README.md) for the current milestone, its build /
deploy / test instructions, and the honest verification state
(inspected / built / console-verified).

Latest testable artifact: [spike1-22161db](https://github.com/BrookLP-hub/SCUWPP/releases/tag/spike1-22161db),
package `0.1.28.0`. Windows CI run `52417588066` passed and the packaged
manifest was inspected; the CRT-preload build is **not console-verified**.

Hard rules for this repo:
- No *Legend of Dragoon* ROMs, ISOs, BINs, or extracted assets ever get
  committed or packaged. Disc images are supplied by the user at runtime.
- No code copied from `veroxsity/JavaUWP` (custom license, reference only);
  no `xanstomper/Tiramisu` (OpenGL excluded from its scope anyway).
- Every "works" claim must state its verification level.
