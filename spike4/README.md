# Spike 4 — SDL3-UWP, Mesa desktop GL, JVM/LWJGL and real engine probes

Spike 4 is the main integration host: non-XAML SDL3-UWP, Mesa desktop OpenGL on D3D12 with DXIL, embedded Corretto, LWJGL, real upstream engine bootstrap/renderer/boot probes, and dynamic OpenAL Soft/WASAPI integration.

**Verification is tag-specific.** Native GL, Java/LWJGL, real engine SDL, renderer initialization and the silent four-disc title-state boot passed on physical Xbox hardware at the tags in the [evidence index](../docs/EVIDENCE.md). The current dynamic engine-audio source at `1beca72` was built in Windows CI but has not run on Xbox. See the [preliminary final report](../docs/FINAL-REPORT.md) before interpreting any result.

## Probe modes

`LocalState\scuwpp-probe-mode.txt` is read before `GameEngine` class initialization:

- No file: `render` — real `RenderEngine.init()` and `GPU.init()` on the real SDL window, with per-shader diagnostics, frame markers and first-frame readback.
- `sdl`: real headless `GameEngine.start()` plus upstream `SdlPlatformManager`, `SdlWindow` and `GlApi` clear-loop fallback.
- `boot`: real `GameEngine.start()`, `Unpacker.unpack()`, ScriptPatcher and upstream title state.

The native host sets both process CWD and Java `user.dir` to `LocalState`. This is required because NIO, `RandomAccessFile` and STB did not resolve relative paths identically in rehearsal.

In current source, engine OpenAL and the legacy sound thread are enabled by default. An empty `LocalState\scuwpp-audio-disabled.txt` restores the silent fallback used by the hardware-verified `0f701b9` boot. `LocalState\scuwpp-audio-listen-ms.txt` selects a 0–120000 ms listening window; the default is 60 seconds. `LocalState\scuwpp-boot-timeout-ms.txt` can override the bounded disc wait from 0 to 3600000 ms.

Updater, Discord, FFmpeg intro and opening FMV remain probe-only disabled paths. Opus remains enabled for XA conversion and performs a real encode check.

## External runtime data

No runtime game content is committed or packaged. For `render` mode, provision these files from the user's own pinned Severed Chains runtime into GL Probe `LocalState`, preserving relative paths:

```text
gfx\fonts\default.json
gfx\fonts\default.png
gfx\shaders\simple.vsh      gfx\shaders\simple.fsh
gfx\shaders\copy.vsh        gfx\shaders\copy.fsh
gfx\shaders\post.vsh        gfx\shaders\screen.fsh
gfx\shaders\standard.vsh    gfx\shaders\standard.fsh
gfx\shaders\tmd.vsh         gfx\shaders\tmd.gsh   gfx\shaders\tmd.fsh
gfx\shaders\battle_tmd.vsh  gfx\shaders\battle_tmd.fsh
```

For `boot`, place user-supplied images in `LocalState\isos` and provision the complete required runtime set (`gfx`, `lang`, `patches`, `mods` and related files). The hardware-verified `0f701b9` run used four standalone 2352-byte BINs and 25 scanned key runtime files. Real ISO and CUE+BIN layouts remain separate verification items.

## Build

The workflow [`.github/workflows/spike4-build.yml`](../.github/workflows/spike4-build.yml) runs manually on `windows-latest`. Configure `SCUWPP_PFX` and `SCUWPP_PFX_PASSWORD` as described in the [root README](../README.md#build-and-release-policy), then select **Run workflow**. `publish_release=false` produces artifacts without creating a release.

Local Windows builds use the same required environment variables:

```powershell
$env:SCUWPP_PFX_PATH = "C:\path\to\replacement-signing.pfx"
$env:SCUWPP_PFX_PASSWORD = "<password>"
& spike4\scripts\build-windows.ps1 `
  -RepoRoot (Get-Location) `
  -OutDir "$PWD\spike4\build\layout" `
  -PackageBuild 1
```

Outputs include:

- `spike4/build/SCUWPPGLProbe.msix` and generated public `SCUWPP-dev.cer`
- Microsoft VCLibs framework package
- `probe-build-info.txt` with exact dependency pins and asset-scan result
- `openal-dll-inspection.txt` and exact `openal-soft-source.tar.gz`

The build verifies pinned SDL3-UWP, Mesa, DXIL, Corretto, LWJGL and OpenAL artifacts; checks DXIL/Microsoft signatures; rejects prohibited imports and bundled game content; and packages third-party notices under `licenses/`. The manifest publisher is `CN=SCUWPP Dev`; use a replacement certificate with that subject or update the manifest deliberately.

## Deploy and logs

Install the VCLibs framework, generated public CER and MSIX through Device Portal, then launch **SCUWPP GL Probe** only. Do not kill Dev Home, the dashboard or unrelated apps to resolve framework installation errors.

Collect from GL Probe `LocalState`:

- `scuwpp.log`
- `scuwpp-gl-result.txt`
- `scuwpp-gl-extensions.txt`
- `engine.log`
- `stderr.log`
- `openal-soft.log` when engine audio is enabled

Important markers include `SCUWPP-RENDER-INIT-PASS`, `SCUWPP-RENDER-PASS`, `SCUWPP-BOOT-PASS`, `SCUWPP-SDL-HOST-PASS`, and the final `=== SCUWPP Spike 4 GL end:` marker. Read the individual values: automation success does not imply every feature passed.

Known limits: LogicOp is `NOT_TESTED`; `SetWindowPosition` is unsupported but was nonfatal; the current dynamic engine-audio path and audible output lack Xbox verification; independent visible-title confirmation and gameplay remain open.

Third-party provenance and license notes are in [spike4/licenses/README.md](licenses/README.md).
