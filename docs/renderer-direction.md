# Renderer and platform direction

## Verification labels

1. **[Inspected]** — source, binary, package or log examined.
2. **[CI/Linux] / [CI/Windows]** — built or tested off device.
3. **[Xbox]** — observed on physical Xbox Series S Dev Mode hardware at the named tag.

## Upstream requirements

Severed Chains is pinned at `f69e89944bf299c98938e96949c3c6f362853d94`. Its desktop path requests OpenGL 3.3 Core and uses runtime shaders under `gfx/shaders`, including geometry shaders for TMD and Battle TMD, adjacency primitives, UBOs, integer textures and capability-dependent newer GL features.

The GLES path is not an ANGLE drop-in: upstream uses native shaderc and SPIRV-Cross for its transpilation route. Selecting ANGLE/GLES would therefore be a separate renderer/toolchain port and could lose required desktop features.

## Selected direction

The cleaned source uses **SDL3-UWP + Mesa-UWP WGL in a non-XAML app**, with the pinned Microsoft-signed **DXIL** dependency. This matches the LWJGL 3.4.3 SDL binding direction and preserves the upstream desktop-GL shader/mod path. Spike 1's XAML D3D11 `SwapChainPanel` remains an isolated presentation/input probe, not the final OpenGL window.

Retained hardware evidence:

- [`spike4-c61b8f9`](console/2026-12-29-spike4-c61b8f9-complete/README.md): minimal offscreen/default-FBO draws, presentation, 6758 native probe frames and input changes. The visible triangle/controller-driven color change was user-reported for this minimal probe only.
- [`spike4-0958e59`](console/2026-12-29-spike4-0958e59/README.md): basic VBO/attributes, adjacency geometry, UBO, R32UI integer texturing and sRGB passed with exact pixels; 3993 frames and input PASS. **LogicOp remains `NOT_TESTED`** after the separately recorded stop.
- [`spike4-69c4c93`](console/2026-12-29-spike4-69c4c93-java-sdl/README.md): packaged JVM/LWJGL natives, Java SDL window, GL 3.3 Core capabilities and 60 Java swap calls.
- [`spike4-850ef80`](console/2026-12-29-spike4-850ef80-engine-sdl/README.md): real upstream engine bootstrap, `SdlPlatformManager`, `SdlWindow`, `GlApi` and 120 platform-loop callbacks.
- [`spike4-8c77442`](console/2026-12-29-spike4-8c77442-renderer-pass-15/README.md): 15 external runtime files, all six upstream shader programs, full renderer/GPU initialization and 4160 frames. Readback was black because no game content was loaded.
- [`spike4-0f701b9`](console/2026-12-29-spike4-0f701b9-disc-boot/README.md): four user standalone BINs, real extraction/ScriptPatcher and upstream title state with non-black readback. Independent visible-title confirmation and gameplay remain open.

A presented frame or frame count alone is not proof of visible output or gameplay.

## Relationship to the retired WP0 route

Historical WP0/WP1 refs explored a separate Tiramisu-based host/provider route. Its WGL probe recorded a reproducible `glFinish` crash and its EGL probe failed context creation on the tested packages. That route is not carried into the cleaned source tree.

The later Spike-4 host and its DXIL dependency passed the specific probes above. This is **not** a controlled A/B proof that Spike 4 fixed every WP0 failure, and it does not retroactively turn WP0 into a pass. LogicOp also remains unresolved in the later path. Keep these evidence sets distinct in future comparisons.

## Dependency and license boundaries

SDL3-UWP `release-uwp-3.4.22-1` is zlib-licensed. Mesa-UWP `26.3.1` has component-specific licenses; its notice inventory is retained. Dependencies are downloaded and hash-checked at build time rather than committed as binaries.

The pinned DXIL binary comes from `worleydl/uwp-dep` commit `0ec87d2406b47743772e2787654275a6f6c0e284`, SHA-256 `0daf173c97c81641632976de55ff6a7a5259799f34a2bc46edc9d71386f38053`. CI verifies its hash and Microsoft Authenticode signature and packages the DirectX Shader Compiler license. `dxcompiler.dll` is optional diagnostics and is not packaged.

SDL/Mesa use the Store CRT (`*_APP.dll`); the probe declares the Microsoft VCLibs framework dependency. No desktop CRT DLL is renamed or substituted for a Store CRT DLL. Full dependency closure for every gameplay path remains unverified.

OpenAL Soft is pinned at `f27113ef16e91bb384e0bd68b1ff87717f85b334`, including Xbox fix `c14554f4afaadf6e551026297c1905d9aa3ae3fd`. Spike 5 tested the isolated WASAPI API on Xbox; current dynamic engine audio at `1beca72` is Windows-CI-built only.

## Asset and provenance rules

No Legend of Dragoon ISO, BIN, CUE, ROM, extracted asset, runtime shader, mod, image, video or other game content is included in the cleaned Git tree or intentionally packaged. User-supplied images and runtime data remain under `LocalState`.

The cleaned source tree contains no Tiramisu code/runtime and no `veroxsity/JavaUWP` code. Historical WP0 refs are separate and are not carried forward. CI success and Linux smoke tests are never labeled as Xbox verification.
