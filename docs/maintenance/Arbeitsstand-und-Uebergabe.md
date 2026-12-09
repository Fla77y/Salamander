# Salamander 5.2 – aktueller Entwicklungsstand und Übergabe

> A12, dritte Konsolidierung vom 09.12.2026 auf `1843580624d305e4bcacda886956630e282da6c6`. Originale im [Archivindex](archiv/INDEX.md); keine Statusänderung, kein neuer Laufzeitnachweis.

**Release: NO-GO.** Jüngster Worker-Produktstand: `600f71a11b777ef91b9c14b90123f61dca1c84f5`. Test-SHAs siehe unten; vor Fortsetzung tatsächlichen HEAD prüfen. Dokumentationsänderungen sind kein Laufzeitnachweis.

## 1. Unverzichtbare Lesereihenfolge

1. [`Anforderungen.md`](../../Anforderungen.md): wörtliche Nutzervorgaben A0–A12.
2. [`AGENTS.md`](../../AGENTS.md): verbindliche Architektur-, Sicherheits-, TDD-, Git- und Arbeitsregeln. Zusätzlich [`Master-Prompt-C++.md`](../../Master-Prompt-C++.md) vollständig lesen.
3. **Diese Datei**: letzte belegte Ergebnisse, unmittelbarer Anschluss und Sperren.
4. [`Testluecken-und-Abnahmeplan-5.2.md`](Testluecken-und-Abnahmeplan-5.2.md): **einzige maßgebliche Aufgaben-/Gap-Liste** mit stabilen IDs, Prioritäten und Abnahmebedingungen.
5. [`Entwicklungsjournal.md`](Entwicklungsjournal.md): dauerhafte Entscheidungen und jüngste Nachweise; ältere Historie ausschließlich bei Bedarf aus dem Archiv laden.
6. [Code-Audit und Maßnahmenkatalog](Code-Audit-und-Massnahmenkatalog-5.2.md) – Aufgabenindex, passende Audit-IDs und geprüfte Quell-SHA lesen.
7. Je nach Auftrag: [Legacy-Find-UTF16-Migration](Legacy-Find-UTF16-Migration.md), [Unicode-LongPath-Implementation](Unicode-LongPath-Implementation.md), [Plugin-Inventar](Plugin-Inventar-und-Testmatrix-5.2.md), [Release-Gates](../../tools/release/Release-5.2-Gates.md), [WIC-Migration](../pictview-wic-migration.md).

**Zu Beginn tatsächlichen Branch, `git status`, HEAD, relevante Quellen und CI-Ergebnisse prüfen.** Historische Aussagen sind keine aktuellen Tatsachen.

## 2. Produkt und zwingende Invarianten

A0–A12, AGENTS.md und Master-Prompt-C++.md unverändert und vollständig beachten; dauerhafte projektspezifische Architekturentscheidungen im [Journal](Entwicklungsjournal.md). Keine Testabschwächung, kein unautorisierter Eingriff.

## 3. Zuletzt tatsächlich belegte Ergebnisse

| Nachweis | Quellstand / Ergebnis | Grenze |
| --- | --- | --- |
| Volltest `--build --test-all --setup` | `41ea5e749798d6dd43c1c0f0402d74a48041f942`, Rebuild Debug/Release, 564/17/0 von 581 (09.12.) | RED; 6 separate Gates; Setup-Abschluss nicht belegt; [Journal](Entwicklungsjournal.md#nachweis-2026-12-09-volltest-red) |
| Standardregression `manage.cmd --test` | `600f71a11b777ef91b9c14b90123f61dca1c84f5`, 99/99 Planplätze GREEN (09.12.), Worker-I/O-DACL mit unverändertem Test GREEN; kein separat ausgegebener numerischer Manager-Exit | keine vollständige GUI-/Privilegien-/Dateisystemmatrix |
| Delta-Build Debug/Release x64 und PictView-Gegenläufe | `b1b36e1fec689b911b2f2c2f03ce99cf640f0749`, beide Delta-Builds GREEN, 8/8 Debug-Managerplätze und isoliertes Find ViewPictView 1/1 GREEN | kein Full-/Clean-Build, kein neuer Release-GUI-/Paketnachweis; [Journal](Entwicklungsjournal.md#nachweis-2026-12-09-pictview-green) |
| GUI SavedUnicodeCopyAttributes und SavedUnicodeCopySecurity | `f833e1d3fa58ef88def895394b9e5e9c22adb920`, Release und Debug je 2/2 GREEN, Exit 0, kein FAIL/SKIP | kleine reguläre Dateien; nicht gesamte rekursive/privilegierte ACL-, Owner-Recovery- oder Dateisystemmatrix |
| GUI-Filter Release/Debug | Volltest `41ea5e74` je 15/18 PASS; gezielte sechs Gegenläufe auf `0bb29fe51bb6a38d4bf8b9b3ea16f2d90df48bbf` 6/6 PASS, kumulativ je 18/18 | Kein integrierter Volltest; positive/gemischte reguläre F5-Selektion und vollständige Legacy-/Worker-Parität nicht nachgewiesen; [Journal](Entwicklungsjournal.md#nachweis-2026-12-09-filter-gegenlauf) |
| Dokumentationskonsolidierung | `a4798ea362f93075b17659624661955aebecc5ad`: Kontinuität und Gap-Tracker PASS; [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-09-a12-directory-streams) | Strukturprüfung, keine Produktabnahme; keine separaten numerischen Exitcodes |
| Historische Vollregression | 07./08.12.2026, zweimal 528/0/0 (`7b201fba`, `199eb9d2`), je 494 nicht erhöhte GUI-Starts; [Nachweise](Entwicklungsjournal.md#nachweis-2026-12-08-volltest-ab) | frühere Produktstände, kein neuer Volltest; äußerer Exitcode nicht separat belegt |
| Privilegiertes Archiv-Gate | 08.12., `424c2a9a`, 3/0/0 auf produkt-/testgleichem Stand zu `199eb9d2`; [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-08-volltest-ab) | kein Audit-SACL-Erhalt ohne zugewiesenes Privileg belegt; erneute Abnahme auf integriertem Stand offen |
| GUI-Zuverlässigkeit A/B | Release `ce999990` RED (AfterPrelude 2 FAIL, Abbruch); danach Debug `0238a1a8` 6/6 PASS; [Nachweise und Entscheidung](Entwicklungsjournal.md#nachweis-2026-12-08-volltest-ab) | Release-Gegenlauf/Sentinel-Ursache offen; Nutzer hat Sonderdiagnose zurückgestellt |

Vollständige Nachweise einschließlich Logs, Hashes, Varianten, Assertions und Restrisiken: [Journal](Entwicklungsjournal.md). Historische Zwischenstände: [Archivindex](archiv/INDEX.md).

## 4. Aktive Fehler und nächste konkrete Arbeit

**Vorrang (A11):** Sechs Filter-REDs isoliert GREEN (36/36 kumulativ), acht Debug-PictView-REDs sowie Find ViewPictView GREEN auf `b1b36e1fec689b911b2f2c2f03ce99cf640f0749` ([Nachweis](Entwicklungsjournal.md#nachweis-2026-12-09-pictview-green)). 14/17 ursprüngliche Manager-REDs behoben; kein neuer integrierter Volltest. Drei verbleibende REDs: Legacy-Find Baseline je Release/Debug (Mappingfehler-Injektion: 2 statt 1 Treffer), Renamer Debug AdvancedClipboardExportOriginal (Timeout exakte Clipboard-Publikation).

**Nächster Schritt:** Debug-Baseline RED auf `4d46b066` (Exit 1); direkte Fixture-Prüfung bestätigt vorhandene Unicode-Datei und fehlenden Trace. Zweite isolierte Diagnose vor Inhaltsentscheidung und nach MapViewOfFile; Trace-Ablage aus überprüfter GUID-Fixture abgeleitet, nicht aus untersuchtem TEMP/Trace-Flag. [Journal](Entwicklungsjournal.md#nachweis-2026-12-09-find-map-diagnose-stufe2). Alle Salamander-Instanzen regulär schließen, nicht erhöhte Konsole:

```powershell
git pull --ff-only origin bugfix/v5.2
if ($LASTEXITCODE -ne 0) { throw 'Fast-forward fehlgeschlagen' }
$binary = & .\tools\release\tests\Build-IsolatedGuiTest.ps1 -Configuration Debug -OutputName isolated-legacy-find
$temp = [IO.Path]::GetTempPath()
$before = @(Get-ChildItem -LiteralPath $temp -Directory -Filter 'OpenSal-GuiLong-*' | ForEach-Object FullName)
$previousTrace = $env:OPENSAL_GUI_FIND_MAP_TRACE
try {
    $env:OPENSAL_GUI_FIND_MAP_TRACE = '1'
    pwsh -Sta -NoProfile -File .\tools\release\tests\Test-SalamanderGui-LongPaths.ps1 -SalamanderExe $binary -IsolatedConfiguration -LegacyFindScenario Baseline -KeepFixture
    $code = $LASTEXITCODE
    Get-ChildItem -LiteralPath $temp -Directory -Filter 'OpenSal-GuiLong-*' |
        Where-Object { $_.FullName -notin $before } |
        ForEach-Object {
            foreach ($name in 'find-map-enumeration.txt','find-map-diagnostic.txt') {
                $log = Join-Path $_.FullName "process-temp\$name"
                if (Test-Path -LiteralPath $log -PathType Leaf) {
                    Write-Host $name
                    Get-Content -LiteralPath $log
                } else { Write-Host "Missing: $name" }
            }
        }
    Write-Host "Baseline exit: $code"
} finally { $env:OPENSAL_GUI_FIND_MAP_TRACE = $previousTrace }
```

Danach gezielte Ursachenbehebung und Entfernung der temporären Instrumentierung; nur beide Baseline-REDs gegenprüfen. Renamer separat. Keine Änderung der Assertions oder Mappingentscheidung. Session-Adapter --check PASS auf `921e3a24`; Filter/isolierte Find-Gruppe weiterhin BLOCKED im Session-Runner. Weitere Worker-/Kollisions-/Metadaten-/Clipboard-, rekursive/privilegierte ACL-/Owner-Recovery-/EFS-/Dateisystemmatrix, Legacy-Parität und sämtliche separaten Release-Gates bleiben offen. Release NO-GO.

**Weitere offene Arbeitsbereiche:** [Abnahmeplan](Testluecken-und-Abnahmeplan-5.2.md) und [Auditindex](Code-Audit-und-Massnahmenkatalog-5.2.md) führen sämtliche verbleibenden Aufgaben und Restrisiken. Die neuen Arbeitsstandsblöcke der Einzelkarten trennen belegte Teilfälle, verbleibende Grenzen und nächsten Prüfauftrag.

- [UP-03](abnahme-details/UP-03.md): ZIP-/7z-Kollisionen nur im belegten x64-Umfang GREEN; offene W-Mutations-/Recovery-, fremde Dateisystem- und Sicherheitsgrenzen; insbesondere [7z-Restnachweise](audit-details/AUD-PLUGIN-7Z-0002.md) und [Renamer-Dateioperationen](audit-5.2/Renamer-Operationen.md).
- Original-Find/SDK, PictView (13 registrierte Formate, echte Host-/WIC-, x86-/Legacy-Parität) und Renamer-Regeln/Undo gemäß zugehörigen Gap-/Auditkarten fortführen. Paketierung, Clean-Build, VM/Installer, Signing und abschließende Release-Gates bleiben offen. Nutzerentscheidung 03.12.: weitere VM-Versuche bis zur Produktkorrektur und Automatisierung zurückgestellt; keine Freigabe daraus ableiten.
- **Nutzerentscheidung 08.12. (Clipboard):** sporadische Clipboard-Fehler bei regulären Folgetests beobachten statt weiterer isolierter Wiederholungsserien; produktive Arbeit fortsetzen. Release-A/B-RED und Sentinel-Ursache bleiben offen ([Originalentscheidung](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2486)). Keine Wiederholungsserie ohne Ursachenanalyse; neuer konkreter Renamer-RED bleibt offen.

## 5. Build, Tests, Sicherheitsvorkehrungen

```powershell
git status --short
git branch --show-current
git rev-parse HEAD
pwsh -NoProfile -File .\tools\release\tests\Test-DevelopmentContinuity.ps1
pwsh -NoProfile -File .\tools\release\tests\Test-TestGapTracker.ps1
````

Keine pauschale Wiederholung bereits belegter unabhängiger Läufe bei Fehlern. Buildroot `.Build/`, keine persönlichen Pfade. Nur test-eigene GUID-Registry, TEMP und Clipboard; keine fremden Prozesse beenden oder Benutzerdaten verändern. Der Manager wartet vor GUI-Tests auf reguläres Schließen vorhandener Salamander-Instanzen. A4/A8/A10/A11 gelten vollständig.

## 6. Übergabe zwischen ChatGPT und Codex

Aktuelle Anforderungen, AGENTS, Masterprompt, diese Übergabe, den kompakten Abnahmeplan, das Journal und den Auditindex lesen; ausschließlich betroffene Detailkarten und historische Belege bei Bedarf nachladen. Seit der zweiten A12-Konsolidierung direkt die einzelne Gap-/Audit-ID-Datei öffnen; die bisherigen Themenpfade sind kurze Gruppenindizes mit unveränderten ID-Ankern. Die vollständigen historischen Fundstellen sind über genaue Zeilenbereiche und byteidentische [Originale](archiv/INDEX.md) erschlossen. A12: bei jeder Pflege selbstständig konsolidieren/rotieren, Originale und IDs bewahren, keine redundanten Vollprotokolle. Repositoryzugriff und tatsächliche Laufzeitverifikation bleiben erforderlich.
