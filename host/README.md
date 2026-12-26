# host/ — SC-spezifisches Tiramisu-Derivat (WP2/WP3)

- Basis: Tiramisu Head `beb12f486d9a6d97c7700d81085bd7fa36b74bae` / Code `bc7dc3a02e436f7b4e1cdcc314b0c3643cd6dea2` (MIT) und Severed Chains `ab5dfe5ba6d4c07464a2f0e67985b9e77e2f7bdb` (AGPLv3) — Klon erfolgt in WP2.
- Ausschließlicher Build-Gate für abgeleitete Tiramisu-Worktrees: `tools/build-test.sh`. **Nie** `build-test-cached.sh`. Ein Build pro Worktree. `agent/ci-baseline` unangetastet.
- Kein JavaUWP-Code, keine Tiramisu-PR-#8-/Vibe-Brook-Public-PR-#21-Berührung.
- Geplante minimale SC-Änderungen (WP3) und die diagnostische Änderung `scuwpp_serial_unpack` (WP2) siehe Bauauftrag Abschnitte 8–9.

Status: leer bis WP2.
