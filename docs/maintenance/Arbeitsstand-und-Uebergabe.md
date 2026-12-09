# Salamander 5.2 – aktueller Entwicklungsstand und Übergabe

> Konsolidierter Stand: 09.12.2026, Ausgangs-HEAD `af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d`. Alle historischen Originale sind byteidentisch im [Archivindex](archiv/INDEX.md) erhalten. Kein neuer Laufzeitnachweis, keine Statusaufwertung. A12 regelt die laufende verlustfreie Pflege.

**Release: NO-GO.** Dokumentationsänderungen sind kein neuer Build-/Testbeleg. Produktstand des jüngsten Worker-Fixes: `600f71a11b777ef91b9c14b90123f61dca1c84f5`. Der tatsächliche Parent-HEAD `c0f7ea2363079d14f677d90a7b77a70787a1888d` dokumentiert zusätzlich die jüngsten GUI-Filter-RED/GREEN-Nachweise; Beginn der Konsolidierung auf `af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d`. Vor Fortsetzung tatsächlichen HEAD prüfen.

## 1. Unverzichtbare Lesereihenfolge

1. [`Anforderungen.md`](../../Anforderungen.md): wörtliche Nutzervorgaben A0–A12.
2. [`AGENTS.md`](../../AGENTS.md): verbindliche Architektur-, Sicherheits-, TDD-, Git- und Arbeitsregeln.
3. **Diese Datei**: letzte belegte Ergebnisse, unmittelbarer Anschluss und Sperren.
4. [`Testluecken-und-Abnahmeplan-5.2.md`](Testluecken-und-Abnahmeplan-5.2.md): **einzige maßgebliche Aufgaben-/Gap-Liste** mit stabilen IDs, Prioritäten und Abnahmebedingungen.
5. [`Entwicklungsjournal.md`](Entwicklungsjournal.md): dauerhafte Entscheidungen und jüngste Nachweise; ältere Historie ausschließlich bei Bedarf aus dem Archiv laden.
6. [Code-Audit und Maßnahmenkatalog](Code-Audit-und-Massnahmenkatalog-5.2.md) – Aufgabenindex, passende Audit-IDs und geprüfte Quell-SHA lesen.
7. Je nach Auftrag: [Legacy-Find-UTF16-Migration](Legacy-Find-UTF16-Migration.md), [Unicode-LongPath-Implementation](Unicode-LongPath-Implementation.md), [Plugin-Inventar](Plugin-Inventar-und-Testmatrix-5.2.md), [Release-Gates](../../tools/release/Release-5.2-Gates.md), [WIC-Migration](../pictview-wic-migration.md).

**Zu Beginn immer den tatsächlichen Branch, `git status`, HEAD, Quellcode und vorhandene CI-Ergebnisse lesen.** Historische Aussagen sind keine automatisch aktuellen Tatsachen. Chatarchive 01–12 und `Master-Prompt.odt` wurden für die Erstkonsolidierung ausgewertet; die daraus abgeleiteten dauerhaften Regeln stehen in `AGENTS.md`, die Produktvorgaben unverändert in `Anforderungen.md` und die Entwicklungsgeschichte im Journal. Archiv-PDFs sind historische Kontextquellen, keine aktuelle technische Autorität.

## 2. Produkt und zwingende Invarianten

- **Natives C++/Win32-Programm, kein Godot/C#-Projekt**. Originale 5.0-UI, Bedienung, Ressourcen und Funktionen erhalten; keine Eigenersatz-Dialoge oder stillen Reduktionen (A0).
- Durchgängige **echte UTF-16-Dateiidentität**, auch bei nicht in ANSI/ACP darstellbaren Zeichen, Namenskollisionen, Unicode-Kombinationszeichen und Surrogatpaaren; keine verlustbehafteten Best-Fit-Ersatzpfade oder unberechtigte Dateiaktionen (A1).
- Langpfade und UNC durch **Hauptprogramm und sämtliche Plugins**, nicht nur in Hilfsbibliotheken (A2); `CFileData`, Plugin-SDK, alte ABI und Win32-/CRT-Grenzen kompatibel halten.
- Visual Studio 2026, `src/vcxproj/salamand.sln`, Debug/Release, x86/x64 soweit vorhanden (A3).
- `manage.cmd` bei jeder **relevanten** Build-/Test-/Release-Änderung mitpflegen; `--update` nicht ungefragt ausführen, `--build`, `--build-delta`, `--build-clean`, `--test`, `--test-all`, `--setup` semantisch erhalten (A4).
- Release-7z/Installer ohne Buildmüll, aber vollständig lauffähig auf sauberer VM (A5).
- `Strg+F` öffnet unverändert **ursprüngliches `IDD_FIND`** mit Advanced, Filtern, Regex, Verlauf, Duplikaten und Ergebnisaktionen; separate Unicode-Find-Funktion ersetzt es nicht (A6).
- PictView verwendet **WIC**, keine Wiederbelebung proprietärer PVW32-Konverter; echte Format-/Host-Abnahme offen (A7).
- Für Änderungen: **Analyse → reproduzierbarer RED-Test → minimale GREEN-Änderung → Refactor → echte Tests → Ergebnis/Tracker/Journal im selben Commit**. Bestehende Tests nur bei nachweisbar veraltetem Vertrag ändern; nie zur Kaschierung eines Produktfehlers.

## 3. Zuletzt tatsächlich belegte Ergebnisse

| Nachweis | Quellstand / Ergebnis | Grenze |
| --- | --- | --- |
| Standardregression `manage.cmd --test` | `600f71a11b777ef91b9c14b90123f61dca1c84f5`, 99/99 Planplätze GREEN (09.12.), Worker-I/O-DACL mit unverändertem Test GREEN; kein separat ausgegebener numerischer Manager-Exit | keine vollständige GUI-/Privilegien-/Dateisystemmatrix |
| Delta-Build Debug/Release x64 | `ecf8be78f368df018f021a5c076b5ded71885fe4`, GREEN, später expliziter Exit 0 bestätigt | kein Full-/Clean-Build oder Paketnachweis |
| GUI SavedUnicodeCopyAttributes und SavedUnicodeCopySecurity | `f833e1d3fa58ef88def895394b9e5e9c22adb920`, Release und Debug je 2/2 GREEN, Exit 0, kein FAIL/SKIP | kleine reguläre Dateien; nicht gesamte rekursive/privilegierte ACL-, Owner-Recovery- oder Dateisystemmatrix |
| GUI-Filter Release | KeepEmpty, SkipEmpty, PreserveTime, Attributes PASS; IgnoreAds-Fixture RED→GREEN (isoliert); DirectoryStreams RED, Korrektur unverified | 5/18 vollständig belegt; DirectoryStreams scheitert an PowerShell-Streaminventarisierung, zwölf weitere Fälle nicht ausgeführt; kein Produktfehler nachgewiesen |
| Historische Vollregression | 04.12.2026, 458/0/0 (historischer Quellstand) | keine Freigabe für heutige SHA |

Vollständige Nachweise einschließlich Logs, Hashes, Varianten, Assertions und Restrisiken: [Journal](Entwicklungsjournal.md). Historische Zwischenstände: [Archivindex](archiv/INDEX.md).

## 4. Aktive Fehler und nächste konkrete Arbeit

**Vorrang (A11):** AUD-WORKER-0003/0005 / A0-01 / UP-04 / UP-06 / QA-01 / QA-03 / MGMT-03. CopyAttrs, CopySecurity und Worker-I/O-DACL für ausgeführte Fixtures GREEN; Release-Filter fünf von 18 Fällen belegt. IgnoreAds-Fixture RED→GREEN (unabhängiger nativer W-Streamhelper). DirectoryStreams (Fall 006/018) RED auf `e44214ea`: F5-Baumkopie, Bytes, Quellintegrität und erste ADS-Prüfungen GREEN, unabhängige PowerShell-Streaminventarisierung am existierenden langen Zielverzeichnis scheitert. Korrektur `6b5449768c5a59d2a4db4b5d5ac4e14691e5d19d` verwendet im konkret fehlgeschlagenen Test den bereits verifizierten unabhängigen nativen W-Helper; unveränderte fachliche Assertions, kein Produktcode geändert, kein neuer Windows-GREEN. Vollständige Nachweise im [Journal](Entwicklungsjournal.md). Keine Gap-ID geschlossen.

**Nächster Schritt:** Nur der isolierte Release-Gegenlauf (nicht erhöhte Konsole, alle Salamander-Instanzen regulär schließen):

```powershell
git pull --ff-only origin bugfix/v5.2
pwsh -NoProfile -File .\tools\release\tests\Invoke-IsolatedLongPaths.ps1 -Configuration Release -Scenario SavedUnicodeRecursiveDirectoryStreams
$LASTEXITCODE
```

Erst nach GREEN zwölf verbleibende Release-Szenarien in ursprünglicher Manager-Reihenfolge (ReadOnlyIndexing, TargetIdentity, SelfCopy, FileAttributesDefault/Preserve, DirectoryCompressionDefault/Preserve, FileCompressionDefault/Preserve, SecurityDefault/Preserve, SavedUnicodeCopyFilter) über den isolierten Runner; bei erstem FAIL stoppen. Danach vollständige Debug-Filtergruppe (`manage.cmd --test-gui-saved-unicode-copy-filter --debug`), übrige gespeicherte Optionen (Ignore ADS, Speed, Start on Idle), große Worker-Kopie, Transfer/Kollision und Langpfad-Clipboard jeweils Debug/Release (`--test-gui-large-unicode-copy`, `--test-gui-unicode-transfer`, `--test-gui-long-clipboard` und übrige tatsächlich registrierte Selektoren). Anschließend vollständige Abnahme `--test-all` und separate Pflicht-Gates einschließlich `--test-privileged`; beide Test-Runner gemäß A10 berücksichtigen, Session-Runner blockiert Filtergruppe ausdrücklich. Weiterhin offen: rekursive/privilegierte ACL-/Owner-Recovery-/EFS-/Dateisystemmatrix, Zielidentität und restliche Worker-/Legacy-Parität. Exakte Grenzen in [Worker-Audit](audit-details/WORKER.md) und [UP-04](abnahme-details/UP.md#up-04). Release NO-GO.

**Weitere offene Arbeitsbereiche:**

- ZIP-/7z- und Plugin-W-Identität, W-Mutationen/Recovery und externe Archiver: [UP-03](abnahme-details/UP.md#up-03), [Auditindex](Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-zip-0001); die historische Mehrfachkollisionsmatrix ist bereits für die konkret belegten x64-Fälle GREEN, nicht pauschal wieder offen.
- PictView/WIC: jüngste Funktions-/DPI-/GIF-/Original-UI-Teilarbeiten und x64-Builds; keine vollständige Codec-/Host-/x86-/Legacy-Paritätsabnahme. [WIC-01…07](abnahme-details/WIC.md), [PictView-Audit](audit-details/PLUGIN-PICTVIEW.md).
- Originalsuche, SDK-103, Renamer, übrige Plugins und Unicode-/Langpfadgrenzen: [FIND](abnahme-details/FIND.md), [UP](abnahme-details/UP.md), [Auditindex](Code-Audit-und-Massnahmenkatalog-5.2.md). Historische Fehler nicht ohne Abgleich mit jüngeren Nachweisen als aktuell übernehmen.
- Full-Buildmatrix, A/B-Originalverhalten, GUI-Flakiness, Paket-/Installer-/Clean-VM-/Signatur- und Release-Gates bleiben offen bzw. teilbelegt: [Abnahmeplan](Testluecken-und-Abnahmeplan-5.2.md); kein GO.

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

Aktuelle Anforderungen, AGENTS, Masterprompt, diese Übergabe, den kompakten Abnahmeplan, das Journal und den Auditindex lesen; ausschließlich betroffene Detailkarten und historische Belege bei Bedarf nachladen. A12: bei jeder Pflege selbstständig konsolidieren/rotieren, Originale und IDs bewahren, keine redundanten Vollprotokolle. Repositoryzugriff und tatsächliche Laufzeitverifikation bleiben erforderlich.
