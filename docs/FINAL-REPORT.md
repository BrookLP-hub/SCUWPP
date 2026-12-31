# SCUWPP — preliminary final report

**Date:** 2026-12-31
**State:** paused research port; not a playable release
**Cleaned source baseline:** `1beca72`
**Upstream engine pin:** `f69e89944bf299c98938e96949c3c6f362853d94`

## 1. Scope and verification boundary

This report closes the current investigation and preserves a useful baseline for a later resumption. It does not declare the game playable.

The cleaned branch consolidates source and documentation from `1beca72`, removes redundant diagnostic material, and changes build/signing hygiene. It does **not** intentionally change game-engine behavior. The cleanup branch itself has received static checks only; it has not been rebuilt in Windows CI or run on Xbox.

Historical results remain attached to their exact tags. In particular:

- `[CI/Windows]` runs `52493191074` and `52493191106` succeeded at `1beca72` **before** this cleanup. They built the Spike-1 and Spike-4 packages, including the then-new dynamic OpenAL integration.
- `[Xbox]` results below belong to older, explicitly named packages. The current audio-enabled source has not had an Xbox boot run.
- `[CI/Linux]` results quoted in the historical evidence were not rerun during this cleanup.

## 2. What was achieved

| Milestone | Result | Verification |
| --- | --- | --- |
| UWP activation and readable logging | Non-XAML/C++/WinRT hosts activated and wrote diagnostics to `LocalState`; a LAN log sidecar was also implemented | **[Xbox]** `spike1-a500042` and later Spike-4 tags |
| Embedded Java | Corretto 25 loaded from the package, JNI worked, Java wrote to `LocalState`, and W^X/C2 JIT passed | **[Xbox]** `spike1-a500042` |
| Memory governor | Dev Home game mode exposed a 5120 MB cap | **[Xbox]** `spike1-a500042`; this is not a total native-commit measurement |
| Real headless engine | Upstream `GameEngine.start()`, core mods, configuration and Noop renderer completed | **[Xbox]** `spike1-a500042`, `spike4-850ef80` |
| Native graphics | Minimal Mesa/DXIL offscreen/default-FBO draws, presentation and a complete frame loop passed | **[Xbox]** `spike4-c61b8f9` |
| Desktop-GL subset | Basic VBO/attributes, adjacency geometry, UBO, R32UI integer texturing and sRGB passed with expected pixels | **[Xbox]** `spike4-0958e59`; LogicOp excluded |
| Java/LWJGL boundary | Packaged JVM and LWJGL natives loaded; Java created an SDL window and GL 3.3 Core context and completed swap calls | **[Xbox]** `spike4-69c4c93` |
| Real upstream SDL path | `SdlPlatformManager`, `SdlWindow`, `GlApi`, gamepad enumeration and platform-loop callbacks ran | **[Xbox]** `spike4-850ef80` |
| Real renderer initialization | With 15 hash-verified external runtime files, all six upstream shader programs compiled/linked and `RenderEngine.init()`/`GPU.init()` completed thousands of frames | **[Xbox]** `spike4-8c77442`; readback remained black without game content |
| Runtime disc boot | Four user standalone 2352-byte BINs were recognized; real extraction and ScriptPatcher completed; upstream `Ttle` reached `title-ready` and 120 title frames | **[Xbox]** `spike4-0f701b9`; non-black center readback `25,16,89,255`, two automation screenshots |
| Isolated audio API | OpenAL Soft selected WASAPI, created device/context and completed a generated tone through PLAYING→STOPPED | **[Xbox]** `spike5-ab4e307`; `AUDIBLE=NOT_VERIFIED` |
| Current dynamic engine audio | Dynamic UWP/WASAPI OpenAL, import/export checks and atomic-wait CRT packaging were added | **[CI/Windows]** `1beca72`; **[Inspected]** source/report; no Xbox result |

The four-disc boot took about 65 seconds from launch to collected pass. During extraction the Java heap reached approximately 2.009 GB with `-Xmx2G`, later falling to about 55 MB after collection. These are JVM heap observations, not a measurement against the full 5120 MB native/graphics governor.

## 3. What remains unverified or unresolved

1. **Visible title and gameplay.** `0f701b9` reached the real title state and captured screenshots, but independent human confirmation of the visible title is still pending. New Game, a playable scene, saving, and sustained gameplay were not tested.
2. **Current engine audio.** The audio-enabled source after `0f701b9` has no Xbox run. No human heard the isolated Spike-5 tone or engine audio. Streaming, mixing, suspend/resume and spatial audio remain untested.
3. **Controller acceptance.** Enumeration and input changes passed, but deliberate title-menu navigation, gameplay response and rumble were not verified.
4. **Disc-format coverage.** Four standalone BINs worked. Real commercial ISO and CUE+BIN extraction layouts were not separately proven on Xbox; synthetic reader checks are not a substitute.
5. **Graphics gaps.** LogicOp remains `NOT_TESTED` after an isolated stop. `SetWindowPosition` is unsupported but was nonfatal in the recorded runs. Full dependency closure for every gameplay path is unproven.
6. **Modding.** Core mods loaded in the real bootstrap, but desktop mod compatibility as a general feature was not validated.
7. **Stability.** Long sessions, suspend/resume, memory growth over time and failure recovery were not systematically tested.
8. **Cleanup build.** The revised JNI include paths, secret-only signing and manual workflows have not yet been executed by Windows CI.

## 4. Retired approaches and dead ends

- **WP0/Tiramisu route:** historical WP0 refs explored a Tiramisu-based host and a separate native provider probe. That route is not carried into the cleaned source tree. Its WGL probe recorded a reproducible `glFinish` crash and its EGL probe failed context creation on the tested packages.
- **Do not conflate WP0 with Spike 4:** the later, separate non-XAML Spike-4 host with its pinned DXIL dependency passed specific WGL/desktop-GL probes. That is useful later evidence, but not an A/B proof that it fixed every WP0 failure and not a retroactive WP0 pass. LogicOp remains open in the later path too.
- **ANGLE/GLES:** not selected. The upstream GLES route requires its own shader-transpilation path, while the desktop route needs geometry shaders and other desktop-GL features. WP0 EGL also failed on hardware.
- **Wine/Linux UWP cross-build:** abandoned in favor of native MSVC/Windows SDK on `windows-latest` after toolchain setup consumed multiple iterations.
- **`veroxsity/JavaUWP`:** not copied; its custom license does not permit the intended public redistribution.
- **WP2 serial-unpack A/B:** preparation only, with no hardware conclusion. Its binary JAR, submodule pointers and repeated repack instructions are not carried into the cleaned snapshot.
- **Repeated diagnostic packages/logs:** consolidated into eight evidence sets. Historical tags and releases remain available for audit rather than being deleted.

## 5. Cleanup performed

- Replaced the placeholder root README with a status-oriented entry point.
- Consolidated the latest source instead of leaving the useful work only on a long spike branch.
- Did not carry forward `HANDOFF.md`, `PROGRESS_LOG.md`, `EXPERIMENT_LOG.md`, the large autoloop patch, repeated repack guides, intermediate console runs, duplicate Spike-1 logs, empty stderr files, extension-list duplicates, or phone-local screenshot path lists.
- Retained eight focused evidence directories with final markers, important excerpts, build information and explicit limitations.
- Removed copied JNI headers. Builds now use headers from the hash-pinned Corretto archive and package its license/legal notices.
- Carried forward no PFX, CER, JAR, MSIX, APPX, disc image, extracted runtime asset, or other binary release artifact.
- Removed the committed-PFX fallback. Signing now requires `SCUWPP_PFX_PATH` and `SCUWPP_PFX_PASSWORD` locally or the corresponding Actions secrets; the public CER is generated during the build.
- Made workflows manual and made `publish_release=false` the default, preventing routine pushes from creating more releases.
- Added ignore rules for build outputs, private keys and common disc-image formats.

## 6. License, secret and asset audit

**[Inspected]** The cleaned tree retains the upstream AGPLv3 license and corresponding engine patches, SDL/Mesa/LWJGL/Opus/OpenAL notices, dynamic OpenAL corresponding-source packaging, and the static Spike-5 relink-package workflow. Corretto legal notices are copied at build time. No JavaUWP code is present, and no Tiramisu code/runtime is present in this cleaned snapshot.

**[Inspected]** No PFX, JAR, MSIX, APPX, ISO, BIN, CUE or ROM file is present in the cleaned tree. The only PNGs are the four application icons under `spike1/Assets`. Runtime game content remains external to Git and the MSIX.

**Security follow-up:** older public refs contain a development PFX and hardcoded signing password. Treat that identity as compromised, generate a replacement key, and configure the new Actions secrets. This branch does not rewrite or delete historical refs. The repository also has no root license for original SCUWPP host code; the owner should choose one explicitly before inviting external reuse rather than having a license invented during cleanup.

## 7. Recommended next milestones

1. **Reproduce the cleaned build:** configure a replacement signing identity, manually run all three Windows workflows without publishing, inspect their asset/import/export checks, and record new artifact hashes.
2. **Run the current audio-enabled boot on Xbox:** use user-supplied runtime files and discs, collect `LocalState` logs and screenshots, and obtain explicit visible-title and heard/not-heard results.
3. **Reach New Game/first playable scene:** require deliberate controller navigation, a human-visible result, and separate rumble verification.
4. **Close format and graphics gaps:** test real ISO and CUE+BIN layouts, investigate LogicOp or document an unsupported path, and address or accept the `SetWindowPosition` limitation.
5. **Validate the actual product goals:** desktop mods, saves, long-run stability, suspend/resume, memory behavior and audio streaming.

Until those steps pass, the accurate summary is: **substantial platform and engine milestones reached on physical Xbox hardware, including a four-disc title-state boot; full playable game, current engine audio, and general modding support not yet verified.**
