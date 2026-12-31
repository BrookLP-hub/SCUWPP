# Evidence index

The cleaned tree keeps eight focused evidence sets. Full historical logs and packages remain available through the named Git tags/releases; duplicate raw logs are not copied into this branch.

| Area | Tag/package | retained evidence | Verification and limits |
| --- | --- | --- | --- |
| JVM, headless engine, native D3D/input | [`spike1-a500042`](console/2026-12-29-autoloop-a500042/README.md), `0.1.39.0` | README, result files, JVM/input excerpts, engine log | **[Xbox]** APIs passed; no commercial disc, visible-game, audio, rumble or gameplay claim |
| Minimal native DXIL draw/present | [`spike4-c61b8f9`](console/2026-12-29-spike4-c61b8f9-complete/README.md), `0.1.12.0` | README and final GL result | **[Xbox]** 6758 native probe frames; triangle/controller color change was user-reported |
| Enabled desktop-GL features | [`spike4-0958e59`](console/2026-12-29-spike4-0958e59/README.md), `0.1.14.0` | README and exact feature results | **[Xbox]** basic/geometry/UBO/integer/sRGB passed; LogicOp not tested |
| Java/LWJGL SDL | [`spike4-69c4c93`](console/2026-12-29-spike4-69c4c93-java-sdl/README.md), `0.1.19.0` | README, GL result, host excerpt and OpenJDK warning | **[Xbox]** JVM/native loading, GL 3.3 Core and 60 Java swaps; not full engine rendering |
| Real upstream engine SDL/GL API | [`spike4-850ef80`](console/2026-12-29-spike4-850ef80-engine-sdl/README.md), `0.1.21.0` | README, result files and engine/host excerpts | **[Xbox]** real bootstrap/window/GlApi and 120 callbacks; missing font and `SetWindowPosition` limitations retained |
| Full renderer initialization | [`spike4-8c77442`](console/2026-12-29-spike4-8c77442-renderer-pass-15/README.md), `0.1.24.0` | README, build info, automation summary, GL result and engine log | **[Xbox]** 15 external files, six shader programs, 4160 frames; black readback expected without game content |
| Four-disc extraction and title state | [`spike4-0f701b9`](console/2026-12-29-spike4-0f701b9-disc-boot/README.md), `0.1.25.0` | README, automation summary, filtered engine lines and complete GL result | **[Xbox]** four standalone BINs, extraction/ScriptPatcher/`Ttle`, 120 title frames; visible title and gameplay not independently confirmed |
| Isolated WASAPI/OpenAL API | [`spike5-ab4e307`](console/2026-12-29-spike5-ab4e307/README.md), `0.1.6.0` | README, audio result, OpenAL and host logs | **[Xbox]** device/context/tone API passed; no human listening result |

## Latest source revision after those hardware runs

`1beca72` added the dynamic engine-audio integration and atomic-wait CRT packaging. Windows CI runs [`52493191074`](https://github.com/BrookLP-hub/SCUWPP/actions/runs/52493191074) and [`52493191106`](https://github.com/BrookLP-hub/SCUWPP/actions/runs/52493191106) succeeded at that revision. **No Xbox run of `1beca72` is claimed.** The subsequent cleanup branch has not been built.

## Supplementary historical evidence not duplicated here

- [`spike4-7d5d529`](https://github.com/BrookLP-hub/SCUWPP/releases/tag/spike4-7d5d529): first hash-provisioned 14-file renderer pass; superseded by the retained 15-file `8c77442` regression.
- [`spike4-e1bdf4e`](https://github.com/BrookLP-hub/SCUWPP/releases/tag/spike4-e1bdf4e): isolated the LogicOp stop; retained `0958e59` records the enabled-feature result with LogicOp skipped.
- [`spike4-467d2b9`](https://github.com/BrookLP-hub/SCUWPP/releases/tag/spike4-467d2b9): missing-runtime-file and `LocalState` path diagnosis.
- Historical WP0/WP1 refs document the separate Tiramisu/WGL/EGL route and its failures. They are not evidence for or against the later Spike-4 package except where a direct, controlled comparison is explicitly described.
