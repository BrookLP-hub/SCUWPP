# SCUWPP

Experimental UWP x64 host for running **Severed Chains** (*The Legend of Dragoon*) on **Xbox Series X|S Developer Mode**.

> **Status: research port, not a playable game release.** The cleaned source snapshot is derived from `1beca72`. Hardware claims apply only to the individual tags listed below; they are not blanket claims about the current branch. The latest dynamic engine-audio integration was built in Windows CI at `1beca72`, but has not been run on Xbox. The cleanup changes themselves have only been statically checked.

## Start here

- [Preliminary final report](docs/FINAL-REPORT.md) — achieved milestones, limits, retired approaches, and next steps
- [Evidence index](docs/EVIDENCE.md) — the retained Xbox and CI evidence
- [Lessons for future projects](docs/LESSONS-LEARNED.md) — reusable technical and process guidance
- [Renderer direction](docs/renderer-direction.md) — architecture and known graphics limitations
- Build and operation: [Spike 1](spike1/README.md), [Spike 4](spike4/README.md), [Spike 5](spike5/README.md), [engine](engine/README.md)

## Verified highlights

| Area | Evidence | Verification boundary |
| --- | --- | --- |
| UWP shell, Corretto 25, W^X/C2 JIT, headless engine and native input | `spike1-a500042` | **Xbox-verified** for those APIs; no commercial disc or gameplay claim |
| Minimal Mesa/DXIL draw and presentation | `spike4-c61b8f9` | **Xbox-verified** native probe; visible triangle/color change was user-reported |
| Desktop-GL feature subset | `spike4-0958e59` | **Xbox-verified** for enabled probes; LogicOp remains untested |
| Java/LWJGL SDL and real upstream engine SDL path | `spike4-69c4c93`, `spike4-850ef80` | **Xbox-verified** API paths, not full game rendering |
| Real `RenderEngine.init()` with external runtime files | `spike4-8c77442` | **Xbox-verified**; black readback without game content |
| Four user-supplied standalone BINs, extraction, ScriptPatcher and title state | `spike4-0f701b9` | **Xbox-verified** engine milestone; independent visible-title confirmation and gameplay remain open |
| Isolated OpenAL Soft/WASAPI tone API | `spike5-ab4e307` | **Xbox-verified** API path; audible output was not human-verified |
| Dynamic OpenAL engine integration | `1beca72` | **Windows CI build only**; no Xbox run of this source revision |

Verification labels used in this repository:

- **[Inspected]** — source, package, license, or log examined.
- **[CI/Linux] or [CI/Windows]** — built or tested off device.
- **[Xbox]** — observed on physical Xbox Series S Dev Mode hardware at the named tag.

A frame counter, `Present`, `AL_PLAYING`, `INPUT=CONNECTED`, or automation `ok=true` is never sufficient proof of visible output, audible sound, controller-driven gameplay, or rumble.

## Build and release policy

The three Windows workflows are **manual milestones**, not push-triggered release factories. They require these Actions secrets:

- `SCUWPP_PFX`: base64-encoded signing PFX
- `SCUWPP_PFX_PASSWORD`: its password

The build generates the public `SCUWPP-dev.cer` from that PFX. `publish_release` defaults to `false`; enable it only for an intentional, reviewed release. Local builds require `SCUWPP_PFX_PATH` and `SCUWPP_PFX_PASSWORD`. The manifest publisher is currently `CN=SCUWPP Dev`, so a replacement certificate must use that subject or the manifests must be updated deliberately.

The historical development signing key was publicly committed on older refs. **Treat it as compromised and do not reuse it.** Older refs and releases are historical evidence and are not cleaned by this branch.

## Hard rules

- Never commit or package *Legend of Dragoon* ROMs, ISOs, BINs, CUEs, extracted assets, runtime `gfx`, mods, videos, or other game content. Users supply disc images and runtime data under `LocalState`.
- The cleaned source tree contains no `veroxsity/JavaUWP` code and no Tiramisu code/runtime. The separate historical WP0 refs explored a Tiramisu-based route; that route is not carried forward here.
- Preserve upstream and third-party license notices. Engine patches correspond to AGPLv3 upstream source; dynamic OpenAL releases include corresponding source, and the static audio probe includes a relink package.
- Every claim must name its verification level and exact tag/package. CI success is not Xbox verification.
