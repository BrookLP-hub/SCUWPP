# SCUWPP-Probe Repack 0.1.0.6 — Crash-Feinlokalisation + sichere Reihenfolge

Source fertig auf vibe/scuwpp-wp0-7a77fc (Commit folgt), off-device syntax-geprüft
(g++ -Wall -fsyntax-only gegen SDL3-3.4.22-Header, RC 0).

## Änderungen (nur Diagnostik/Evidenz, keine Provider-Änderung)

1. Diagnose-Reihenfolge: gs_ubo (bekannt stabil) → plain_const_noubo → plain_ubo.
   Ein Crash in den Plain-Draws kostet dann nicht mehr den GS-Pfad-Readback.
2. Feinmarkierung je GL-Aufruf innerhalb jeder diag-Messung:
   stage=useprogram begin/ok, stage=bindvao ok, stage=clear ok,
   stage=draw begin/ok, stage=finish ok, stage=readpixels ok.
   Der letzte erreichbare Marker benennt den killenden Aufruf exakt.

## Paket

Version → 0.1.0.6, sonst identisch zu 0.1.0.5 (app-local CRT, keine Capability,
keine PackageDependency, gleiche Provider-Binaries). scuwpp_meta.txt neu, signen,
SHA256SUMS.txt auf artifacts/wp1-probe-wgl. Rückmeldung: Paket-SHA-256 + Build-RC.
Lauf über Job-Runner mit Hash-Gate; GENAU EIN WGL-Lauf (neue Freigabe, neuer Hash).
Keine manuellen Nachstarts ohne neue Freigabe (Lauf-Disziplin, siehe EVIDENCE 1h).
