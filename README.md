# SCUWPP

Severed Chains (Legend of Dragoon) on Xbox Series X|S Developer Mode — UWP x64 port.

Status: **Phase 0 audit complete, Spike 1 (UWP shell + log sidecar + embedded
Corretto 25 JIT) written, not yet built or console-verified.** See
[spike1/README.md](spike1/README.md) for the current milestone, its build /
deploy / test instructions, and the honest verification state
(inspected / built / console-verified).

Hard rules for this repo:
- No *Legend of Dragoon* ROMs, ISOs, BINs, or extracted assets ever get
  committed or packaged. Disc images are supplied by the user at runtime.
- No code copied from `veroxsity/JavaUWP` (custom license, reference only);
  no `xanstomper/Tiramisu` (OpenGL excluded from its scope anyway).
- Every "works" claim must state its verification level.
