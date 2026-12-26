# SCUWPP — DECISIONS.md

Verbindliche Richtung (freigegeben vom User, Basis des Bauauftrags):

- **Privater Wiederverwendungs-PoC.** Tiramisu-Komponenten unter MIT wiederverwenden, Severed Chains (AGPLv3) privat anpassen, aktuelle SDL3-UWP-/Mesa-UWP-Binaries technisch prüfen.
- **Nein:** JavaUWP-Code, öffentliche Forks/Releases, Clean-Room-Neubau eines allgemeinen JVM-/UWP-Hosts, C++/Rust-Neuschreibung von SC.
- Ziel ist **Severed Chains auf Xbox**, nicht die Rettung von Tiramisu um jeden Preis.
- Repository: `BrookLP-hub/SCUWPP` (privat, verifiziert via GitHub API am 2026-12-26). Default-Branch `main` existiert (nicht leer). Task-Branch: `vibe/scuwpp-wp0-7a77fc`.

## Struktur

```text
host/       SC-spezifisches Tiramisu-Derivat und minimale SC-Launch-Profile (WP2/WP3)
probe/      unabhängiger nativer CoreWindow-/SDL-/Mesa-Probe (WP1)
evidence/   Logs, Screenshots, Hashes, Commands und Urteile
licenses/   Provenance und Notice-Texte aller reused Komponenten
```

`host/` und `probe/` sind strikt getrennt: Ein Grafikfehler wird nie als JVM-Fix verkauft und umgekehrt.

## Verbindliche Pins (Abschnitt 4 des Bauauftrags, verifiziert 2026-12-26)

| Komponente | Pin | Verifikation |
|---|---|---|
| Severed Chains | `Legend-of-Dragoon-Modding/Severed-Chains` @ `ab5dfe5ba6d4c07464a2f0e67985b9e77e2f7bdb`, AGPLv3 | zu klonen in WP2 (host/) |
| Tiramisu Head | `beb12f486d9a6d97c7700d81085bd7fa36b74bae`, MIT | Commit existiert lokal im Session-Clone (verifiziert) |
| Tiramisu Code-Pin | `bc7dc3a02e436f7b4e1cdcc314b0c3643cd6dea2`, MIT | Commit existiert lokal im Session-Clone (verifiziert) |
| SDL3-UWP | `XboxEmulationHub/SDL3-UWP` @ `a26646c48035f9829a9395a8b5fc8a048f5274b3`, Tag `release-uwp-3.4.22-1`, Zlib | Version-String im Binary: `SDL-3.4.22-release-3.4.22-18-ga26646c48` |
| SDL-ZIP | SHA-256 `f4c22b3c091b71aebe07812bb14f520305b01ab4ea351ece35859b798df60743` | **MATCH** (Download 2026-12-26) |
| Mesa-UWP | `XboxEmulationHub/mesa-uwp` @ `f7979bc051a6620167a6034cb279bac28aeadcb7`, Tag `26.3.1` | Version-String im Binary: `Mesa 26.3.1 (git-f7979bc051)` |
| Mesa-ZIP | SHA-256 `fa21af753668225f1d7c6f180e51f3f1066a5bf01a5a8bb9e6f97e9186d2b083` | **MATCH** (Download 2026-12-26) |
| LWJGL | `3.4.3`; desktop `SDL3.dll` = SDL `3.4.14`, SHA-256 `292406def58d7771919eeae8d55a79d1b42657c8e0176b0602eb97ee796786c9` | Pin übernommen; Verifikation gegen das tatsächlich genutzte Gast-Artefakt in WP2 |
| xboxnative #176 | `jobucaldas/xboxnative` issue 176 | Nur Referenz/Warnung; kein Code (GPL) |
| uwp_gl_sample | `worleydl/uwp_gl_sample` | Nur technische Referenz; Manifest, `runFullTrust`, alte SDL2-/Mesa-Binaries, ungeklärte Codelizenz werden **nicht** übernommen |
| JavaUWP | `veroxsity/JavaUWP` | **Keine Codequelle**, wird nicht kopiert |

DXIL-Referenz des Fremdprojekts: DXC `v1.8.2505.1` (aus `jobucaldas/xboxnative/deps.pin`). **Keine Kompatibilitätszusage** für Mesa `26.3.1`; DXIL bleibt ein separater Gate (siehe EVIDENCE.md).

## License-Gates

- **Tiramisu** (MIT): Wiederverwendung von Komponenten im privaten `host/`-Derivat zulässig; Third-Party-Notices von Tiramisu werden mitgeführt.
- **Severed Chains** (AGPLv3): private Anpassungen im privaten Repo; kein Verbreitungsversprechen. Bei jeder späteren Distribution gelten AGPLv3-Source-Pflichten — hier: privater PoC, keine Distribution.
- **SDL3** (Zlib): Notice unter `licenses/sdl3-uwp/`.
- **Mesa** (core MIT): per-file-Provenance beachten; das offizielle `26.3.1.zip` und das Upstream-Repo `mesa-uwp` (Branch `uwp-26.3.1`) enthalten **keine Top-Level-LICENSE-Datei** — dokumentierte Lücke, siehe `licenses/mesa/NOTICE.md`. Vor jeglicher Distribution müssen vollständige per-file-Notices erstellt werden.
- **OpenJDK/Corretto** (GPLv2 + Classpath-Exception): Notizen zu third-party/source/trademark sind Teil von `licenses/` (Referenz; Laufzeit wird aus Tiramisu übernommen, nicht neu verteilt).
- **xboxnative** (GPL): nur Referenz (Issue #176, `deps.pin`); **kein Code kopieren**.
- **JavaUWP**: überhaupt nicht kopieren.

## Harte Randbedingungen (Kurzfassung, verbindlich)

1. Privat bleiben; kein öffentliches Repo/Release/upstream PR/Issue/Kommentar; kein GitHub-Repo durch den Agenten.
2. Vor jedem Push (auch Doku) und vor jedem Xbox-Lauf/Aktion: frische Freigabe mit Branch, Commits, Package-SHA-256, Laufzahl/-art.
3. Kein Agent öffnet/liest/listet Spieldateien (ISOs/BINs/Archive). Nur öffentliche Quellen/Binaries, Logs und Metadaten.
4. Keine Tunnel, öffentlichen Freigaben, alternativen Credentials, Netzwerk-Workarounds, kein manueller `workflow_dispatch`.
5. Tiramisu-Derivate: ausschließlich `tools/build-test.sh` als Gate; niemals `build-test-cached.sh`; ein Build pro Worktree; `agent/ci-baseline` unangetastet.
6. Tiramisu PR #8, `Vibe-Brook-Public` PR #21 und fremde Branches bleiben unberührt.
7. Kein JavaUWP-Code; keine AI-Commits/Issues/PRs bei SDL-/Mesa-Upstream.
8. Pro Hardware-A/B genau eine Variable ändern; keine spekulativen Allocator-Ersatzimplementierungen.
9. Keine Secrets; `sc-console/config.json` nicht unnötig lesen.

## Urteilsdisziplin

- Jedes Ergebnis ohne Xbox-Hardware-Lauf ist zwingend `Scope: OFFDEVICE` und niemals ein Hardware-PASS.
- `0xc0000374` in `.68` trat bei `StringTable::intern` (16-Byte-Allokation, TID 2828) **vor** `RENDERER.init()` auf; der Schreiber der Korruption ist unbekannt. Ein Grafikwechsel ist keine behauptete Fehlerbehebung.
- Clear-Screen, Export-Coverage oder Off-Device-Läufe sind kein PASS. Bei FAIL/BLOCKED: exaktes Stage/HRESULT, kein Provider-Verkauf, Track A läuft unabhängig weiter.
