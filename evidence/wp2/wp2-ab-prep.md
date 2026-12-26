# WP2 — SC-Stabilitäts-A/B Vorbereitung (off-device, keine ISO-Läufe)

Stand: 2026-12-26, Branch `vibe/scuwpp-wp0-7a77fc`
Submodule: `host/severed-chains` @ `ab5dfe5ba6d4c07464a2f0e67985b9e77e2f7bdb`,
`host/tiramisu` @ `bc7dc3a02e436f7b4e1cdcc314b0c3643cd6dea2` (beide initialisiert).

## Entscheidung A — MSIX-Basis: (a) Wiederverwendung des .68-CI-Builds

Der auf der Konsole installierte Build `Xan.Tiramisu_0.2.54.68` ist der CI-Build von
genau `bc7dc3a`. Der Release-Asset-Download wurde gegen die release-eigene
`SHA256SUMS` verifiziert:

```text
Tiramisu.msix (v0.2.54.68 Release-Asset)
SHA-256: 1bad8abe903a7f92d5902c86d30b0329216a70747fcca3f3835fea3acdf4cf4c
Quelle: Release v0.2.54.68, SHA256SUMS-Eintrag ./Tiramisu.msix — MATCH
```

Der MSIX-Inhalt ist im A/B **unangetastet** (kein Signatur-/Provenance-Sprung, keine
zusätzliche Variable). Der A/B-Toggle läuft ausschließlich über den Java-Classpath:
`sc-console/game-artifact.js` kopiert den Jar-Inhalt unter dem festen Dateinamen
`lod-game-ab5dfe5ba6d4c07464a2f0e67985b9e77e2f7bdb.jar` in den ROM-Ordner
(`games/severedchains`). Kein frischer Sandbox-Paket-Rebuild, daher kein
`tools/build-test.sh`-Lauf; `agent/ci-baseline` unberührt.

## Entscheidung B — Varianten-Toggle: (a) zwei Jars, serial mit gehoistetem Flag

WP1-Evidenz (Milestone 1j/1l): im Dev Mode gibt es keinen Env- bzw. `-D`-Mechanismus.
Der Patch-Toggle (`Boolean.getBoolean`/`getenv`) ist auf der Konsole nicht aktivierbar.
Daher serial-Variante mit auf `true` gehoistetem Flag — **dokumentierte Abweichung**
gegenüber dem Patch (nur die Initialisierung des `static final`-Feldes):

```java
- Boolean.getBoolean("scuwpp_serial_unpack") || System.getenv("SCUWPP_SERIAL_UNPACK") != null;
+ // SCUWPP WP2 serial variant: flag hoisted to true (no -D/env mechanism on console dev mode).
+ true;
```

Sonst identischer Patch-Stand (bedingtes `thread.join()` direkt nach `thread.start()`,
vor Mod-Scan/Boot, Audio und `RENDERER.init()`). Da `static final boolean = true`,
inlined javac die Konstante; die `if`-Log- und join-Sequenz bleibt vollständig im
Bytecode (per `strings`/`javap` am Classfile verifiziert: beide
`scuwpp_serial_unpack`-Logmarker vorhanden).

## Wichtiger Korrektur-Befund zur "normal"-Variante

Der Auftrag nannte das Referenz-Jar "unpatched". Verifikation des Classfiles:
Das Referenz-Jar in `Vibe-Brook-Public/sc-console/artifacts/` enthält den
**use-existing-files-Patch** (`Config.useExistingFiles`/`setUseExistingFiles`,
Default `false`). Damit die A/B-Varianten sich pro Lauf in **genau einer** Variable
unterscheiden, wurde das serial-Jar auf Basis-Parität gebaut:
`ab5dfe5 + use-existing-files-Patch + serial-Patch`. Der use-existing-files-Patch ist
in beiden Varianten identisch vorhanden und inert (`use_existing_files=false` in der
Config; **kein Existing-Files-Shortcut** im A/B — normaler ISO-Rebuild).

## Artefakte und Hashes

```text
normal  (Referenz, bereits deploybar):
  Vibe-Brook-Public/sc-console/artifacts/lod-game-ab5dfe5ba6d4c07464a2f0e67985b9e77e2f7bdb.jar
  SHA-256: f6bd71b91efd5a7f2679ca10640b2f63bc11671a474c53a80ee99626a4c89e4a
  (nicht neu gebaut — unverändert der Referenz-Hash aus patches/README.md)

serial (WP2, neu gebaut, in diesem Repo: evidence/wp2/serial/):
  lod-game-ab5dfe5ba6d4c07464a2f0e67985b9e77e2f7bdb.jar (gleicher Dateiname, Drop-in)
  SHA-256: aed03d9c45c9b46f1031627fb9413aadfcf8537a75de4dd6f52acc0eebec8809

MSIX (unangetastete A/B-Basis):
  Tiramisu.msix v0.2.54.68 (Release-Asset, verifiziert gegen SHA256SUMS)
  SHA-256: 1bad8abe903a7f92d5902c86d30b0329216a70747fcca3f3835fea3acdf4cf4c
```

### Class-Stufen-Verifikation: serial-Jar vs. deploytes normal-Jar

Vollständiger Eintrags- und Bytevergleich (1588 Dateien) zwischen dem serial-Jar und dem
Referenz-Jar: **genau eine Differenz — `legend/core/GameEngine.class`** (der serial-Patch
inkl. Flag-Hoist). Alle übrigen 1587 Einträge byte-identisch. Voraussetzung dafür war die
Replikation der Build-Metadaten des Referenz-Jars in `Version.java`
(`BUILD="1816"`, `HASH="ab5dfe5-existing-files"`, `CHANNEL="release"`, `TIMESTAMP=null` —
Werte aus dem Referenz-Classfile `legend/core/Version.class` rekonstruiert), da diese
`static final`-Konstanten per Inlining in 7 Classfiles
(GameEngine, RenderEngine, SelfUpdater, Updater, Version, Main, Ttle) stehen. Ohne diese
Parität hätten die Varianten eine zweite, rein metadaten-bedingte Differenz gehabt
(serial v1, Hash `8d2407da…`, damit obsolet).

## Build

- JDK: Temurin 25.0.5.1+2 (x64 Linux, Adoptium-Tarball; kein apt-JDK verfügbar).
- `GITHUB_SHA=ab5dfe5ba6d4c07464a2f0e67985b9e77e2f7bdb ./gradlew jar --no-daemon -Pos=linux`
  → **BUILD SUCCESSFUL, RC 0** (Gradle 9.1.0). Jar-Name dadurch identisch zum
  Classpath-Eintrag.
- Patches im Build: `0001-scuwpp_serial_unpack.patch` (18 Zeilen, `git apply --check` OK,
  Clean-Check des Appliers RC 0) + Flag-Hoist + `severed-chains-use-existing-files.patch`
  (Basis-Parität zum Referenz-Jar).
- Der gepatchte Code verbleibt im privaten Repo (AGPLv3/PoC-Randbedingung); kein Push
  des serial-Jars in das öffentliche Vibe-Brook-Public.

## Geplanter Ablauf (nach ISO-Lauf-Freigabe des Dirigenten; Agent liest keine ISO)

1. Reihenfolge: zuerst 2× normal (Baseline-Reproduktion `0xc0000374`, TID/16-Byte-
   StringTable::intern vor RENDERER.init()), danach 2× serial. Pro Variante: genau
   2 kontrollierte Läufe, zwischen den Läufen voller ISO-Rebuild (kein Existing-Files-
   Shortcut, `use_existing_files` bleibt false).
2. Jar-Deploy je Variantengruppe: Inhalt unter dem festen Dateinamen in den
   ROM-Ordner; normal = `f6bd71b9…`, serial = `8d2407da…`. Vor jedem Lauf
   Hash-Verifikation des deployten Jars. MSIX unverändert (`1bad8abe…`).
3. Keine Parallel-Änderungen (Updater/Discord/Audio/Graphics an), keine
   Allocator-Änderung, kein Env.
4. PASS/STOPP-Kriterien wie `host/WP2.md`: PASS = ISO-Rebuild + Script-Patching
   abgeschlossen, Hauptthread erreicht RENDERER.init()/Fenster/GL-Versuch, kein
   terminaler `0xc0000374`, kein neuer unhandled AV, Logs zeigen die tatsächliche
   Reihenfolge. Kein Reproduzieren oder gleiches Fehlen beider Varianten →
   BLOCKED/INCONCLUSIVE. Ein serieller Pass beweist nur Fehlervermeidung in diesen
   Läufen, nicht die Ursache.

## Offene Punkte für den Dirigenten

- Freigabe der ISO-Läufe (fester Hash, Laufzahl, Reihenfolge) beim User einholen.
- Kenntnisnahme: "normal"-Jar ist der ab5dfe5+use-existing-files-Build (Default off),
  nicht der blanke ab5dfe5-Stand; serial-Jar wurde auf exakt dieser Basis gebaut,
  sodass die einzige Variable der serial-Patch (inkl. Flag-Hoist) bleibt.
