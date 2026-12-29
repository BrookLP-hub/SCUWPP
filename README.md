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

The Homedroid autoloop is **end-to-end console-verified** through package
`0.1.38.0`. It selects new releases by date, acquires the FIFO Xbox lock,
installs with Device Portal `Code: 0`, launches the app, and retrieves the
result files without manual intervention.

The [0.1.33.0 evidence](docs/console/2026-12-29-autoloop-4648530/README.md)
showed the missing-`Event` class error. The
[0.1.34.0 evidence](docs/console/2026-12-29-autoloop-00010c5/README.md)
confirms that the explicit 58-JAR classpath fixed all three tested classes, then
exposed an `AccessDeniedException` for `jre\conf\security\java.security`.

Later physical-Xbox runs rejected three workarounds:

- `af7933d` / `0.1.35.0`: changing `java.home` at runtime did not change the
  JDK's cached startup value; the same `toRealPath()` failure remained.
- `b010e80` / `0.1.36.0`: the recursive writable-JRE copy failed on its first
  `CopyFile2` (`gle=0`) before Java started. The copy approach was removed.
- [`0d1a18c` / `0.1.37.0`](docs/console/2026-12-29-autoloop-0d1a18c/README.md):
  an extended-length `\\?\` JRE path was normalized and failed at the same
  `WindowsLinkSupport.getRealPath()` call. This path approach was also removed.

The current build pins **Corretto `25.0.5.1.2`** with a SHA-256 check. Its
inspected `Security.java` contains the upstream
[JDK-8352728 fix](https://github.com/openjdk/jdk/commit/7e1051bfcc01aad538376c86354e16e25d2eaf7a):
`SecPropLoader` no longer calls `toRealPath()`.

**Physical-Xbox result:** [`spike1-24154df` / package `0.1.38.0`](docs/console/2026-12-29-autoloop-24154df/README.md)
passed the real headless engine bootstrap (`SCUWPP-ENGINE-PASS`) with the
built-in mods and no-op renderer. The exact packaged app JARs also pass on
Linux. This is not yet gameplay, desktop-GL rendering, audio, or commercial
disc-extraction verification.

Earlier automated-run evidence: [scuwpp.log](docs/console/2026-12-29-autoloop/scuwpp.log),
[jit.log](docs/console/2026-12-29-autoloop/jit.log), and
[spike1-result.txt](docs/console/2026-12-29-autoloop/spike1-result.txt).

## Milestone status

| Milestone | Current evidence | Hardware status |
|---|---|---|
| Spike 1: UWP shell, embedded JVM, W^X/C2 | Package `0.1.38.0` reports Corretto `25.0.5.1`, W^X PASS, Java PASS, and JIT PASS | **Console-verified** on physical Series S |
| Spike 2: real engine headless bootstrap + disc reader | Xbox `0.1.38.0`: `SCUWPP-ENGINE-PASS`; six synthetic disc checks PASS, `userReaders=0`; exact-JAR Linux smoke also PASS | **Headless engine console-verified; commercial extraction/gameplay not verified** |
| Spike 3: D3D11 presentation and `Windows.Gaming.Input` | Xbox `0.1.38.0`: D3D PASS, 1363 frames; stick and B-button changes observed, `INPUT=PASS`; possible B/Back ended logging before the native END marker; visual output not verified | **D3D/input changes console-verified; complete probe run and visuals pending** |
| Spike 4: non-XAML SDL3-UWP + Mesa desktop GL | **Windows CI-verified:** release `spike4-b87a6b5`, package `0.1.4.0`; MSIX asset scan passed; see [spike4/README.md](spike4/README.md) | Not console-verified |
| Spike 5: isolated OpenAL Soft WASAPI tone | **Windows CI-verified:** release `spike5-ab4e307`, package `0.1.6.0`; relink ZIP and imports inspected; see [spike5/README.md](spike5/README.md) | Not console-verified; no listening result |

The renderer choice and its limits are recorded in
[docs/renderer-direction.md](docs/renderer-direction.md). The next graphics
probe tests actual desktop GL 3.3 Core creation and required features; it does
not assume ANGLE can run upstream shaders.

Runtime disc handling is documented in [engine/README.md](engine/README.md).
The new reader accepts raw 2352-byte MODE1/MODE2 data, 2048-byte ISOs, and CUE
sheets with companion BINs. User images belong in `LocalState\isos`; the smoke
test logs their detected layout read-only and never packages images or
extracted assets.

The latest completed autoloop SHA is `24154df`; its physical-Xbox evidence is
linked above. Manual Device Portal sideload instructions are in the spike
READMEs. Spike 4 and Spike 5 still require separate hardware tests.

Hard rules for this repo:
- No *Legend of Dragoon* ROMs, ISOs, BINs, or extracted assets ever get
  committed or packaged. Disc images are supplied by the user at runtime.
- No code copied from `veroxsity/JavaUWP` (custom license, reference only);
  no `xanstomper/Tiramisu` (OpenGL excluded from its scope anyway).
- Every "works" claim must state its verification level.
