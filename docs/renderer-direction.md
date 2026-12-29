# Renderer and platform direction

Status labels used throughout this project:

1. **Inspected** — source or binary artifact examined.
2. **CI-verified** — built or tested on Linux/Windows CI.
3. **Console-verified** — observed on physical Xbox Series S Dev Mode hardware.

## Upstream audit (inspected)

Severed Chains is pinned at `f69e89944bf299c98938e96949c3c6f362853d94`.
`SdlWindow.java` first requests desktop OpenGL 3.3 Core and then OpenGL ES
3.2; the tree therefore has both renderer paths. Desktop shaders are runtime
files under `gfx/shaders/*.vsh`, `*.gsh`, and `*.fsh`, not files bundled in the
upstream Git tree. TMD and Battle TMD use geometry shaders. Desktop rendering
also uses adjacency primitives, UBOs, integer textures, and optional GL 4.3 /
`GL_KHR_debug` features behind capability checks.

The GLES path is not an ANGLE drop-in. `ShaderManager.transpileShader()` uses
native shaderc and then SPIRV-Cross to produce GLSL ES 3.20. Choosing ANGLE
would therefore be an explicit renderer/toolchain port. SDL3-UWP also excludes
its EGL implementation for Xbox One/Series and rejects OpenGL in XAML mode.

## Selected renderer and probe scope

Use **SDL3-UWP + Mesa-UWP WGL in a non-XAML CoreWindow app**. This matches the
upstream LWJGL 3.4.3 SDL3 bindings and preserves the original desktop GL
shaders and desktop mod path. Spike 3's XAML `SwapChainPanel` remains an
isolated D3D11 presentation/input probe, not the final OpenGL window.

The separate Spike 4 package tests:

- SDL/WinRT initialization and a non-XAML window;
- explicit GL 3.3 Core context creation;
- `GL_VERSION`, GLSL version, profile, vendor, renderer, and extensions;
- a small original-style vertex/fragment shader and presented frames;
- geometry shader compilation/linking;
- UBO, integer texture, LogicOp, and sRGB capability checks;
- SDL gamepad presence and observed input changes.

These are platform probes, not Severed Chains rendering. The complete
[`spike4-c61b8f9` hardware run](console/2026-12-29-spike4-c61b8f9-complete/README.md)
verified minimal offscreen/default-FBO draws, presentation, 6758 draw-loop
frames, input changes, two captured screenshots, and a final marker. The user
reported a triangle and controller-driven color changes for this minimal probe.
The subsequent [`spike4-e1bdf4e` hardware run](console/2026-12-29-spike4-e1bdf4e/README.md)
verified basic VBO/attribute draws, six-vertex adjacency geometry, UBO tinting,
and R32UI integer texture sampling before isolating a `LOGIC-flush-start` stop.
[`spike4-0958e59`](console/2026-12-29-spike4-0958e59/README.md) then completed
with all enabled features PASS, including exact sRGB pixel `188,137,225,255`,
3993 minimal-loop frames, input PASS, and a final marker. LogicOp remains
`NOT_TESTED` after its isolated hang. The enabled native path is ready for real
renderer integration; a presented frame or frame count alone is still not proof
of visible output or gameplay.

## Dependency and license boundaries

SDL3-UWP release `release-uwp-3.4.22-1` is zlib-licensed. Mesa-UWP release
`26.3.1` has component-specific licenses; applicable notices are included with
the probe. Prebuilt dependencies are downloaded and hash-checked by CI, not
committed as binaries. The Mesa package contains `opengl32.dll`, `libgallium_wgl.dll`, and `z-1.dll`.
`spike4-c61b8f9` additionally stages the pinned Microsoft-signed `dxil.dll`
from `worleydl/uwp-dep` commit `0ec87d2406b47743772e2787654275a6f6c0e284`,
SHA-256 `0daf173c97c81641632976de55ff6a7a5259799f34a2bc46edc9d71386f38053`.
CI verifies its hash and Authenticode signature and packages the Microsoft
DirectX Shader Compiler license. The minimal hardware draw/present passes
without `dxcompiler.dll`; that optional diagnostics library is not included.
The complete dependency closure for the full engine remains unverified.

SDL/Mesa import the Store CRT (`*_APP.dll`). The probe manifest declares the
Microsoft VCLibs framework dependency. CI prefers the Microsoft SDK framework
package and otherwise uses a pinned `14.0.33519.0` package only after verifying
its SHA-256 and Microsoft Authenticode signer. No desktop CRT DLL is renamed or
substituted for a Store CRT DLL.

OpenAL Soft is a separate isolated WASAPI milestone. The selected source
`f27113ef16e91bb384e0bd68b1ff87717f85b334` contains Xbox fix
`c14554f4afaadf6e551026297c1905d9aa3ae3fd` (verified as an ancestor), which
guards `__wargv == nullptr` in `GetProcBinary()`.

## Evidence and asset rules

No Legend of Dragoon ISO, BIN, CUE, ROM, extracted asset, shader, mod, or other
game content is included in Git or any MSIX. User-supplied images remain a
runtime concern under `LocalState\isos`. Tiramisu is not used as code or as a
runtime path. `veroxsity/JavaUWP` is not copied. CI success and Linux smoke
tests are never labeled as Xbox verification.
