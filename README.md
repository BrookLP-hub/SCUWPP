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

## Milestone status

| Milestone | Current evidence | Hardware status |
|---|---|---|
| Spike 1: UWP shell, embedded JVM, W^X/C2 | Packages `0.1.28.0` and `0.1.29.0` passed | **Console-verified** on physical Series S |
| Spike 2: real engine headless bootstrap + disc reader | Previous MSIX Linux smoke passed; new ISO/BIN/CUE patch passed 6 synthetic Linux checks and exact-JAR engine smoke; Windows CI pending | Not console-verified |
| Spike 3: D3D11 presentation and `Windows.Gaming.Input` | Windows CI release `spike1-9d46e55`, package `0.1.32.0` | Not console-verified |
| Spike 4: non-XAML SDL3-UWP + Mesa desktop GL | **Windows CI-verified:** release `spike4-b87a6b5`, package `0.1.4.0`; MSIX asset scan passed; see [spike4/README.md](spike4/README.md) | Not console-verified |
| Spike 5: isolated OpenAL Soft WASAPI tone | UWP/WASAPI configure passed; static-CRT build is being iterated; Xbox fix `c14554f` confirmed in the pinned source; see [spike5/README.md](spike5/README.md) | Not built or console-verified |

The renderer choice and its limits are recorded in
[docs/renderer-direction.md](docs/renderer-direction.md). The next graphics
probe tests actual desktop GL 3.3 Core creation and required features; it does
not assume ANGLE can run upstream shaders.

Runtime disc handling is documented in [engine/README.md](engine/README.md).
The new reader accepts raw 2352-byte MODE1/MODE2 data, 2048-byte ISOs, and CUE
sheets with companion BINs. User images belong in `LocalState\isos`; the smoke
test logs their detected layout read-only and never packages images or
extracted assets.

The autoloop has not completed a deployment round since `spike1-ecae739`.
Newer artifacts must be treated as **not deployed** until a new console log set
proves otherwise; manual Device Portal sideload instructions are in the spike
READMEs.

Hard rules for this repo:
- No *Legend of Dragoon* ROMs, ISOs, BINs, or extracted assets ever get
  committed or packaged. Disc images are supplied by the user at runtime.
- No code copied from `veroxsity/JavaUWP` (custom license, reference only);
  no `xanstomper/Tiramisu` (OpenGL excluded from its scope anyway).
- Every "works" claim must state its verification level.
