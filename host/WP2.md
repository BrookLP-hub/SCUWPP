# host/ — WP2: SC-Stabilitäts-A/B (Vorbereitung)

## Pins (Submodule)

- `host/severed-chains` @ `ab5dfe5ba6d4c07464a2f0e67985b9e77e2f7bdb` (AGPLv3)
- `host/tiramisu` @ `bc7dc3a02e436f7b4e1cdcc314b0c3643cd6dea2` (MIT; Code-Pin)
  — Head-Pin `beb12f48…` ist dokumentiert; für abgeleitete Worktrees gilt ausschließlich `tools/build-test.sh` als Gate, **nie** `build-test-cached.sh`, ein Build pro Worktree, `agent/ci-baseline` unangetastet.

## SCUWPP-Änderungen an SC

Da SC ein öffentliches Repo ist und der PoC privat bleibt, liegt die SC-Änderung als
Patch im privaten Repo, nicht als Commit im Submodule:

- `patches-scuwpp/0001-scuwpp_serial_unpack.patch` — genau **eine** diagnostische Änderung:
  `GameEngine.SC`-Start (thread.start() → Mod-Scan → Audio → RENDERER.init()):
  bei aktivem Flag wird direkt nach `thread.start()` ein `thread.join()` ausgeführt,
  erst danach Mod-Scan/Boot, Audio und `RENDERER.init()`.
  Aktivierung: `-Dscuwpp_serial_unpack` oder `SCUWPP_SERIAL_UNPACK=1` (Umgebung).
  Keine gleichzeitig deaktivierten Updater-/Discord-/Audio-/Graphics-Änderungen im selben A/B,
  kein Existing-Files-Shortcut, keine Allocator-Änderung.
- Anwenden: `host/apply-scuwpp-patches.sh` (prüft sauberes `git apply`).

## A/B-Plan (Läufe nur nach frischer Freigabe)

- Baseline-Reproduktion: **normaler ISO-Rebuild** (nicht Existing Files), Referenz `.68`:
  `0xc0000374` auf TID 2828 bei einer 16-Byte-StringTable-Allokation vor `RENDERER.init()`
  (Referenz, kein neues Ergebnis). Der Agent liest keine ISO; die vom User gesteuerte
  Automatik liest ISO-Eingaben erst nach ausdrücklicher Freigabe für genau einen kontrollierten Lauf.
- Ziel: zwei aufeinanderfolgende kontrollierte Läufe pro Variante (normal / serial) mit
  identischer Paket-Hash; ein einzelner Pass ist nur ein Hinweis.
- PASS: ISO-Rebuild + Script-Patching abgeschlossen; Hauptthread erreicht
  `RENDERER.init()`/Fenster-/GL-Versuch; kein terminaler `0xc0000374`, kein neuer
  unhandled AV; Logs zeigen die tatsächliche Reihenfolge.
- Keine Reproduktion oder gleiches Fehlschlagen beider Varianten → `BLOCKED`/`INCONCLUSIVE`,
  kein Root-Cause-/Fix-Behaupten. Ein serieller Pass beweist nur, dass die Änderung
  in diesen Läufen den Fehler vermied.
