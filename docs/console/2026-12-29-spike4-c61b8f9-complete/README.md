# Spike 4 `c61b8f9` — complete automatic Xbox run

**Verification: physical Xbox Series S Dev Mode hardware, 2026-12-29.** This is a complete 90-second automation run of the same MSIX as the earlier partial run. It verifies the minimal native probe and the deployment/log pipeline, not Severed Chains engine rendering or gameplay.

- Release: `spike4-c61b8f9`, package `0.1.12.0`.
- MSIX SHA-256: `a190b0408b61d13de6af805b4a2fdcb30acb6df1fee0fc98fa5e23db1239dc38`.
- Windows CI run for the package: `52455911893` (successful).
- `sc-console` deployment: merge commit `daeb6d862c73b897ff6fc995c71c2239444e6ab9` from [Vibe-Brook-Public PR #60](https://github.com/BrookLP-hub/Vibe-Brook-Public/pull/60).
- Launch: `2026-12-29T05:32:47.306Z`; automation result: `2026-12-29T05:34:23.706Z`.
- Homedroid evidence: `XboxLogs/2026-12-29T05-34-23-392Z/`.
- Earlier partial run: historical `spike4-c61b8f9` tag/release; only the complete run is duplicated in this cleaned tree.

## Automation result

- `ok=true`, `completedTag=spike4-c61b8f9`, `retries=0`.
- Steps completed: framework in-use skip, MSIX installation, app launch, and `Logs und Resultdateien gesichert`.
- Both scheduled screenshots were captured:
  - `scuwpp-spike4-c61b8f9-1798522387314.png`
  - `scuwpp-spike4-c61b8f9-1798522427629.png`
- `scuwpp.log`, `scuwpp-gl-result.txt`, `scuwpp-gl-extensions.txt`, and empty `stderr.log` were retrieved.
- The screenshot HTTP-500 path did not occur in this hardware run. Its nonfatal behavior is covered by the local Linux/Node regression test; the full `sc-console` suite passed 116/116 tests. No CI checks are configured for that repository.

## Hardware result

```text
=== SCUWPP Spike 4 GL end: context=PASS present=PASS clear-only=0 draw-loop=1 basic=NOT_TESTED geometry=NOT_TESTED ubo=NOT_TESTED integer=NOT_TESTED logicop=NOT_TESTED srgb=NOT_TESTED input=PASS frames=6758 (native probe; not engine rendering) ===
```

Additional exact results include:

- `DXIL_LOAD=PASS gle=0`, `GL_CONTEXT=PASS`, `SHADER_MINIMAL=PASS`.
- `STAGE_A=PASS`, `STAGE_B1=PASS`, `B1_PIXEL=25,102,178,255`.
- `STAGE_B2M=PASS`, `B2M_PIXEL=51,153,204,255`.
- `STAGE_P0=PASS`, `STAGE_P1=PASS`, `STAGE_P2=PASS`, `PRESENT=PASS`.
- `CLEAR_ONLY=0`, `DRAW_LOOP=1`, `FRAME_STAGE=frame-1-complete`, `FRAMES=6758`.
- `GAMEPADS=1`, `INPUT=PASS`; the log contains observed stick/input changes.
- `stderr.log` is empty.

The user separately reported **“Dreieck + Farbwechsel”** while operating the stick/buttons during the minimal probe. This is a **user-reported visible triangle and controller-driven color change**, not an independent screenshot analysis. It applies only to this native minimal probe.

## Retained files and scope

The cleaned tree retains this README and `scuwpp-gl-result.txt`; complete raw logs remain attached to the historical tag/release.

`SHADER_BASIC`, `GEOMETRY_SHADER`, `UBO`, `INTEGER_TEXTURE`, `LOGIC_OP`, and `SRGB` remain `NOT_TESTED`. This run does not verify upstream Severed Chains shaders, real engine rendering, commercial disc extraction, audio, rumble, mods, or gameplay. The subsequent `0958e59` run enabled those desktop-GL feature tests; later tags covered real renderer integration.
