# SCUWPP

Severed Chains (Legend of Dragoon) on Xbox Series X|S Developer Mode — UWP x64 port.

Status: **Spike 1 is fully console-verified on a physical Xbox Series S in Dev
Mode with package `0.1.28.0`.** App activation, the 5120 MB Game Mode memory
cap, W^X, packaged CRT and `jvm.dll` loading, `JNI_CreateJavaVM`, the Java
workload, tier-4/C2 compilation, and Java writes to `LocalState` all passed.
See [spike1/README.md](spike1/README.md) for the milestone and verification
state (inspected / built / console-verified).

Console-verified artifact: [spike1-22161db](https://github.com/BrookLP-hub/SCUWPP/releases/tag/spike1-22161db).
Evidence: [scuwpp.log](spike1/docs/console/2026-12-29/scuwpp.log),
[jit.log](spike1/docs/console/2026-12-29/jit.log), and
[spike1-result.txt](spike1/docs/console/2026-12-29/spike1-result.txt).

The Homedroid autoloop is also **end-to-end console-verified** with package
`0.1.29.0` ([spike1-ecae739](https://github.com/BrookLP-hub/SCUWPP/releases/tag/spike1-ecae739)):
it downloaded and installed the MSIX, launched the app, and retrieved all three
logs. Automated-run evidence: [scuwpp.log](docs/console/2026-12-29-autoloop/scuwpp.log),
[jit.log](docs/console/2026-12-29-autoloop/jit.log), and
[spike1-result.txt](docs/console/2026-12-29-autoloop/spike1-result.txt).

Hard rules for this repo:
- No *Legend of Dragoon* ROMs, ISOs, BINs, or extracted assets ever get
  committed or packaged. Disc images are supplied by the user at runtime.
- No code copied from `veroxsity/JavaUWP` (custom license, reference only);
  no `xanstomper/Tiramisu` (OpenGL excluded from its scope anyway).
- Every "works" claim must state its verification level.
