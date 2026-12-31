# SCUWPP engine integration

This directory builds an asset-free bootstrap and diagnostic probes around the actual **Severed Chains** engine. It is not a playable game release.

## Source and license

- Upstream: [Legend-of-Dragoon-Modding/Severed-Chains](https://github.com/Legend-of-Dragoon-Modding/Severed-Chains)
- Pinned commit: [`f69e89944bf299c98938e96949c3c6f362853d94`](upstream-commit.txt)
- License: GNU Affero General Public License v3; see [UPSTREAM-LICENSE-AGPLv3.txt](UPSTREAM-LICENSE-AGPLv3.txt)
- Explicit runtime JAR allowlist: [runtime-jars.txt](runtime-jars.txt)

`scripts/build-engine.ps1` fetches the pinned source, verifies the commit, applies patches in this order, adds the probe sources/logging configuration, builds classes and the allowlisted runtime classpath, and scans the resulting JAR for prohibited assets and desktop native binaries:

1. `patches/scuwpp-headless.patch`
2. `patches/scuwpp-disc-images.patch`
3. `patches/scuwpp-renderer-probe.patch`
4. `patches/scuwpp-boot-probe.patch`

The upstream license, SCUWPP patches and source notice are copied into the build's `licenses/` output as corresponding source material.

No upstream `gfx`, runtime `patches`, `files`, `isos`, mods, ROMs, disc images, videos, images or extracted game assets are copied into this directory or intentionally packaged. The engine JAR contains Java classes and upstream source resources needed by the mod loader; users supply runtime game data separately under `LocalState`.

## Probe coverage

- `scuwpp.EngineSmoke` exercises the real mod loader/core mods and Noop renderer and writes `scuwpp-engine-result.txt` plus `engine.log`.
- `scuwpp.DiscImageSmoke` generates six synthetic images at runtime for raw MODE1, raw MODE2, ISO and CUE combinations, then deletes them. It can inspect user-supplied ISO/BIN/CUE files read-only. Synthetic checks do not prove commercial-disc compatibility.
- The renderer patch adds real `RenderEngine.init()`/`GPU.init()` probes, frame callbacks and per-shader compile/link diagnostics.
- The boot patch adds the real `GameEngine.start()` / Unpacker / ScriptPatcher / title-state path, bounded stage markers, Opus checks and optional engine-audio initialization. Desktop defaults remain unchanged when SCUWPP properties are absent.

## Verification

Historical **[CI/Linux]** rehearsals applied all four patches, compiled with Corretto 25, passed six synthetic reader checks, compiled/linked all six upstream shader programs with external runtime files, and exercised renderer/SDL/audio-null paths. These tests were not rerun during the 2026-12-31 cleanup.

Historical **[CI/Windows]** runs built the pinned engine and packages, including dynamic OpenAL integration at `1beca72` (runs `52493191074` and `52493191106`).

Historical **[Xbox]** results are tag-specific: headless engine at `spike1-a500042`, real SDL/GL API at `spike4-850ef80`, renderer initialization at `spike4-8c77442`, and four-standalone-BIN extraction/ScriptPatcher/title state at `spike4-0f701b9`. The current audio-enabled source has not run on Xbox.

See the [evidence index](../docs/EVIDENCE.md) and [preliminary final report](../docs/FINAL-REPORT.md) for exact markers, package versions and limitations. No result here claims visible gameplay, audible output, rumble or general desktop-mod compatibility.
