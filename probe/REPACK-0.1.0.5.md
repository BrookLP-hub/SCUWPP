# SCUWPP-Probe Repack 0.1.0.5 — Draw-Diagnose-Matrix (ein Lauf, drei Messungen)

Source liegt fertig auf vibe/scuwpp-wp0-7a77fc (Commits nach 7bf1f85), off-device
syntax-geprüft (g++ -Wall -fsyntax-only gegen SDL3-3.4.22-Header, RC 0).

## Enthaltene Änderungen (Diagnostik, keine Provider-Änderung)

1. GS-Index-Fix: `gl_in[0],[2],[4]` statt `[0],[1],[2]` (0.1.0.4 hatte nur den
   Vertex-Puffer korrigiert, nicht den GS — Readback-Pixel lag auf der Dreieckskante).
2. Zweites VAO/VBO (3 Vertices) für die GL_TRIANGLES-Draws ohne GS.
3. Zwei zusätzliche Programme: probe.plainprogram (VS+FS konstant, kein UBO/GS),
   probe.uboprogram (VS+FS mit UBO, kein GS); UBO-Block-Binding für beide UBO-Programme.
4. Drei getrennte Draw+Readback-Messungen in dasselbe FBO mit Markern:
   `diag name=plain_const_noubo px=… status=ok|MISMATCH`
   `diag name=plain_ubo px=… status=…`
   `diag name=gs_ubo px=… status=…`
5. Urteilslogik: result=PASS nur bei allen drei ok + Gamepad-Eingabe + 60 Frames.

## Paket

Version → 0.1.0.5, sonst identisch zu 0.1.0.4 (app-local CRT, keine Capability,
keine PackageDependency, gleiche Provider-Binaries). scuwpp_meta.txt neu, signen,
SHA256SUMS.txt auf artifacts/wp1-probe-wgl. Rückmeldung: Paket-SHA-256 + Build-RC.
Lauf danach über Job-Runner mit Hash-Gate; genau 1 WGL-Lauf (neue Freigabe, neuer Hash).
