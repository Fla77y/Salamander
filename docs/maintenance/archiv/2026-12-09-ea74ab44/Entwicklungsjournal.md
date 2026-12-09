# Salamander 5.2 - chronologisches Entwicklungsjournal

> A12, dritte Konsolidierung vom 09.12.2026 auf `1843580624d305e4bcacda886956630e282da6c6`. Originale im [Archivindex](archiv/INDEX.md); keine Statusänderung, kein neuer Laufzeitnachweis.

> Append-only für Einträge; bei Bedarf abgeschlossene Teile unverändert rotieren, niemals historische Einträge stillschweigend ändern. Archivierte Originale sind nicht Teil der Pflichtlektüre. Die ursprüngliche Konsolidierung am 2026-11-24 beruht auf Chat 01 bis Chat 12; Quellenqualität und dauerhafte Entscheidungen bleiben erhalten.

## Quellenqualität und Nachvollziehbarkeit

Erstkonsolidierung 2026-11-24: Chat 01–10 bildbasierte PDFs (OCR-/Lesefehler möglich), Chat 11–12 extrahierbarer Text. Bei strittigen Details Originalseite und Git-Nachweis vergleichen; keine privaten Pfade/Dumps neu aufnehmen. [Vollständige Quellenregeln](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/Entwicklungsjournal.md?plain=1#L7-L24).

## Entscheidungsregeln

**R-01 – Benutzeraufträge erhalten:** Arbeite eigenständig und gründlich an
autorisierten Aufgaben, wiederhole RED/GREEN/Review/Verifikation, frage nicht
unnötig nach und verliere beim Chatwechsel keinen offenen Punkt. Für neue
Sitzungen den aktuellen Branch und die Quellen erneut prüfen.

**R-02 – Originalfunktionen erhalten:** A0–A7 haben Vorrang: Original-UI,
Tastatur, Konfiguration, vollständiger Legacy-Suchdialog, Plugin-ABI, echte
Unicode-/Langpfadidentität, WIC-PictView und saubere Release-Pakete.
Stille Einschränkungen oder Ersatzimplementierungen sind unzulässig.
Ausnahmen nur bei ausdrücklichem Auftrag, wie SalMon→WER.

**R-03 – TDD und Testintegrität:** Aus `Master-Prompt.odt` und den mehrfach
wiederholten Benutzeraufträgen: Analyse → fachlich fehlschlagender RED-Test →
kleine GREEN-Korrektur → Refactor → AAA-/Negativtests → realer Build/GUI-Test.
Tests nie einfach umdefinieren oder kürzen, um PASS zu erzeugen. Einen
veralteten Vertrag zuerst mit dem ursprünglichen beabsichtigten Verhalten
abgleichen; Korrekturen begründen. Alle unabhängigen Fehler sammeln, Risiken
durch GUI-, Registry-, Clipboard- und Dateizugriffe begrenzen.

**R-04 – Architektur/Korrektheit:** Tatsächliches Projekt ist natives
C++/Win32 ohne MFC, **nicht** Godot/C#. KISS, Clean Code, klare Ownership,
RAII wo kompatibel, kompakte nachvollziehbare Methoden, Schutz von API/ABI
und Bestandsverhalten. Englische C++-Namen/Kommentare, deutsche Ergebnisse,
korrekte Fehlerbehandlung, kein unbelegter Build-PASS.

**R-05 – Toolchain/Steuerung:** Visual Studio 2026; `manage.cmd` bei
Build-/Test-/Release-Änderungen eigenständig pflegen. Besonders `--update`
(nur mit Autorisierung), `--build`, `--build-delta`, `--build-clean`,
`--test`, `--test-all`, `--setup`. Nur `bugfix/v5.2` als
regelmäßigen Entwicklungsbranch nutzen, sofern der Nutzer nicht ausdrücklich
etwas anderes bestimmt. Fremde Worktrees/Änderungen nicht überschreiben.

**R-06 – Ehrlicher Status:** Implementiert ≠ statisch geprüft ≠ lokal
ausgeführt ≠ alle Konfigurationen/Plugins/VM bestanden. Ungetestete Lücken
bleiben offen. Keine Speicherung persönlicher Logdetails oder ungeprüfter
Dumps im Repository. Die lokale Testumgebung liegt beim Nutzer; abgelegte
User-Logs sind externe Nachweise, keine automatisch versionierten Artefakte.

**R-07 – Dauerhaftes Protokoll:** Nach jedem autorisierten Auftrag
(1) hier datierten Eintrag ergänzen, (2) betroffene stabile Gap-IDs im
zentralen Abnahmeplan aktualisieren, (3) den kompakten Übergabestand
aktualisieren, (4) `manage.cmd`-/Test-Registry bei Bedarf anpassen.
Zusammengehörige Änderungen im selben autorisierten Commit/PR. Journal
niemals stillschweigend umschreiben; Korrekturen als neue datierte Zeile.

## Zentrale Architekturentscheidungen (auch künftig gültig)

| ID | Entscheidung und Begründung | Source / Bezug |
| --- | --- | --- |
| D-01 | VS 2026 + bestehende MSBuild-/Sln-/Pluginstruktur, keine frei erfundene Projektmigration | Chat 01, 02; A3; `src/vcxproj/` |
| D-02 | Native **UTF-16/W**-Pfade als Identität, ANSI nur exakt und kontrolliert, sonst fail-closed; Namenskollisionen verhindern | Chat 02–04, 09, 12; A1/A2; `src/common/` |
| D-03 | Bestehendes `CFileData`-/Plugin-SDK-/`COperation`-Layout beibehalten; W-Identität über Adapter/Sidecars, Worker und überprüfte Grenzen führen | Chat 09–12; UP-02/04 |
| D-04 | Originalen `IDD_FIND`/Strg+F weiterentwickeln, keine vereinfachte Ersatz-GUI; Alt+Shift+F7 ist ein separater Unicode-Find-Pfad | Chat 05, 09–12; A0/A6 |
| D-05 | PictView über WIC; 13 registrierte Extensions als Testinventar, separate echte Host-/WIC-Codecmatrix, keine proprietären PVW32-Konverter | Chat 06–08, 11; A7 |
| D-06 | GUI-Tests in eigenen Salamander-Prozessen mit GUID-Registry, TEMP, kontrollierter Zwischenablage, eigenen Fixtures, geprüften HWNDs und Bounded-Timeouts. Keine globalen ungesicherten Eingaben oder fremden Prozesskills | Chat 02–04, 10–12; QA-03 |
| D-07 | Große Unicode-F5/F6-Transfers über vorhandenen Hintergrund-Worker mit Fortschritt/Pause/Abbruch; bei F6 Quell-/Zielidentität, kein stilles Überschreiben oder Löschen vor Datenintegritätsprüfung | Chat 11–12; UP-04 |
| D-08 | SalMon-Upload/Crash-Dialoge auf ausdrücklichen Benutzerauftrag entfernt und WER für Crashanalyse vorgesehen; lokale Dumps nur Opt-in | Chat 10; `WER-Local-Crash-Dumps.md` |
| D-09 | Debug-/Release-/x86-/x64-/Pluginmatrix plus Clean-VM-/Installer-Abnahme als Release-Gates; erfolgreicher Testlauf ist keine vollständige Releasefreigabe | Chat 07–12; A0–A7 |
| D-10 | Buildroot standardmäßig `<Repository>/.Build/`, gitignoriert; Verzeichniswechsel darf inkrementelle Builds nicht unnötig komplett erzwingen | aktueller Chat 24.11.; A4 |
| D-11 | `--test-all` führt unabhängige Testfälle sequenziell trotz FAIL weiter; Bericht enthält PASS/FAIL/SKIP, Zeit, Fehlergrund und JSON; bei unsicheren Voraussetzungen keine GUI-Aktion; Gesamtlauf bleibt FAIL | aktueller Chat 24.11.; MGMT-02/03 |
| D-12 | About-Dialog zeigt Debug/Release + x86/x64 und EXE-Dateiänderungszeit; dieser Zeitstempel ist kein unveränderlicher PE-Buildnachweis; tatsächliche GUI-Darstellung gesondert prüfen | aktueller Chat 24.11.; A0 |
| D-13 | Kein neuer Sprint-/Issue-Tracker: die 35 stabilen Gap-IDs des bestehenden Abnahmeplans bleiben einzige maßgebliche To-do-Liste; Journal enthält **Historie**, Übergabe **Momentaufnahme** | Auftrag 24.11.2026 |

## Chronologie

Die bisherige Chronologie einschließlich aller Einträge vom 09.12.2026 wurde **unverändert rotiert**, nicht umgeschrieben. [Vollständiges Journal](archiv/2026-12-09-18435806/Entwicklungsjournal.md) · [Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/Entwicklungsjournal.md). Ältere Archive über [Archivindex](archiv/INDEX.md). Aktuelle Ergebnisse und offene Schritte ausschließlich in der [Übergabe](Arbeitsstand-und-Uebergabe.md).

<a id="nachweis-2026-12-09-directory-streams-green"></a>

[Originalnachweis: nachweis-2026-12-09-directory-streams-green](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/Entwicklungsjournal.md?plain=1#L109-L111).

Wortgetreu aus dem rotierten Original wieder in den aktiven Nachweis aufgenommen (09.12., Qualitätssicherung):

**09.12.2026 – Isolierter GUI DirectoryStreams-Gegenlauf GREEN (AUD-WORKER-0003/0005; A0-01 / UP-04 / UP-06 / QA-01 / QA-03 / MGMT-03).** Nutzerprotokoll: Fast-forward `e44214ea..c0f7ea23`, Teststand `c0f7ea2363079d14f677d90a7b77a70787a1888d` (lokaler HEAD nicht separat ausgegeben); Remote bei Auswertung nach zwischenzeitlicher A12-Konsolidierung `a4798ea362f93075b17659624661955aebecc5ad`, nur Dokumentation/Anforderung 12 geändert. `Invoke-IsolatedLongPaths.ps1 -Configuration Release -Scenario SavedUnicodeRecursiveDirectoryStreams`: isolierter x64-Neubau, Exit 0, kein FAIL/SKIP, GUID-Profil, nicht erhöht, GUI 4416 ms, 8 erfolgreiche Waits, Timingreport `227f09ba830b424daa1eb93510455554.json`. Native Streaminventarisierung aus `6b544976` bestätigt gefüllte und leere ADS samt exakten Bytes und Anzahl an allen drei Quell-/Zielverzeichnispaaren (Wurzel, tiefer Unicode-Langpfad, leeres Verzeichnis) sowie regulären Datei-ADS; Baum-/Byte-/Quellassertions und Clipboard-Cleanup GREEN. Fixture-RED→GREEN belegt. Produktcode unverändert, keine neue Test-/Runneränderung, kein eigener Windows-/CI-Lauf. Release-Filtergruppe kumulativ 6/18 GREEN; zwölf nicht ausgeführt. Keine Gap-ID geschlossen, Release NO-GO. A11: Restfälle 007–018 in Manager-Reihenfolge gemäß [Übergabe](Arbeitsstand-und-Uebergabe.md), bei erstem FAIL stoppen; anschließend Debug-Filtergruppe.

<a id="nachweis-2026-12-09-a12-directory-streams"></a>

[Originalnachweis: nachweis-2026-12-09-a12-directory-streams](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/Entwicklungsjournal.md?plain=1#L113-L115).

Wortgetreu aus dem rotierten Original wieder in den aktiven Nachweis aufgenommen (09.12., Qualitätssicherung):

**09.12.2026 – A12-Dokumentationsprüfungen und erneuter DirectoryStreams-Gegenlauf GREEN (A8/A11/A12; AUD-WORKER-0003/0005; A0-01 / UP-04 / UP-06 / QA-01 / QA-03 / MGMT-03).** Nutzertranskript 28.985 Bytes, SHA-256 `7ae069a2fd65d8553ab11e1f39a4af7b3961d679c510359eb2b3dd23dc72fea2`: Fast-forward `c0f7ea23..a4798ea3`, Quellstand `a4798ea362f93075b17659624661955aebecc5ad` laut Pull (lokaler HEAD/Arbeitsbaum nicht separat ausgegeben). Unveränderte Originalskripte `Test-DevelopmentContinuity.ps1` und `Test-TestGapTracker.ps1` melden PASS, einschließlich 35 stabiler Gap-IDs und Negativprüfungen; keine separat ausgegebenen numerischen Exitcodes. Danach `pwsh -NoProfile -File .\tools\release\tests\Invoke-IsolatedLongPaths.ps1 -Configuration Release -Scenario SavedUnicodeRecursiveDirectoryStreams`: isolierter x64-Neubau, Exit 0, 89 PASS-Zeilen, kein FAIL/SKIP, GUID-Profil, nicht erhöht, Zielpanel 394 UTF-16-Einheiten, GUI 4224 ms, acht erfolgreiche Waits, Timingreport `468eec42753d448d816604b4d581d315.json`. Exakte Baum-/Byte-/Namens-/Quellassertions, sechs vollständige Verzeichnis-Streaminventare (drei Quell-/Zielpaare mit gefülltem/leeren ADS), reguläre Datei-ADS/Inventar, keine zusätzlichen Ziele/Stagingbäume und Clipboard-Cleanup GREEN. Dieser zusätzliche Lauf ist vom vorherigen 4416-ms-Lauf zu unterscheiden; kein zusätzlicher Planfall, weiterhin 6/18 Release-Filterfälle belegt. Remote bei Auswertung `d792d7cc2a20a376ea2a88f62919c93d9b36c317`, paralleler Nachweiscommit bleibt unverändert erhalten. Keine Produkt-/Test-/Runneränderung, kein eigener Windows-/CI-Lauf, keine Gap-ID geschlossen, Release NO-GO. A11: nur die zwölf noch nicht ausgeführten Release-Fälle gemäß Übergabe, bei erstem FAIL stoppen; anschließend Debug-Gruppe.

**09.12.2026 – Dritte A12-Dokumentationskonsolidierung (Nutzerauftrag; ausschließlich Dokumentation).** Ausgangs-HEAD `1843580624d305e4bcacda886956630e282da6c6`. Historische Journalchronologie unverändert rotiert; frühere Nachweisanker verweisen auf exakte Originalzeilen. Zentrale Gap-Liste auf Status/Priorität und direkte ID-Verträge reduziert, vollständige bisher zentrale Abnahmekriterien wortgetreu in die zugehörigen Einzelkarten übernommen; Audit-Ränge und Zustände unverändert. Historische Nachweislisten in betroffenen Karten verdichtet, ältere Migrations-/Audit-Themenberichte als Abschnittsindizes mit unveränderlichen Originalen erschlossen. Anforderungen, Masterprompt, AGENTS.md, Produkt-, Test- und Buildcode unverändert. Kein neuer Laufzeitnachweis, keine Gap-Schließung, Release NO-GO. Nächster Schritt unverändert: zwölf noch nicht ausgeführte Release-Filterfälle laut Übergabe, zuvor unveränderte Strukturprüfungen. Archividentitäten, Gap-Überschriften, Audit-Zeilen, Nachweisanker, Release-Checkboxen und Folge-Testbefehle statisch geprüft; PowerShell/Windows hier nicht verfügbar, Originalskripte nicht ausgeführt.

**09.12.2026 – Gezielte Qualitätssicherung der A12-Konsolidierung (Nutzerauftrag; Dokumentation).** Ausgangs-HEAD `5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e`. 35 Gap-Einzelkarten und 37 führende Audit-Einträge mit Arbeitsstands-/Restrisikoblöcken erschlossen, fachliche Renamer-Unterbefunde direkt verlinkt; bisherige Abnahmeverträge, historische Texte, Archive und führende Prioritäten/Zustände erhalten. Wesentliche zuvor zu weit verdichtete Ergebnisse und Nutzerentscheidungen im aktiven Kontext wiederauffindbar gemacht. Kein neues Produkt-/Testergebnis, keine Statusaufwertung. Release NO-GO; zwölf verbleibende Release-Filterfälle unverändert nach den Strukturprüfungen laut Übergabe. Die folgenden Originalbelege beziehen sich auf ihre jeweiligen historischen Quellstände, nicht auf den neuen Dokumentationscommit.

<a id="nachweis-2026-12-08-volltest-ab"></a>

**Wieder erschlossene Originalnachweise vom 07./08.12.2026:**

- Standard-Volltest `--test-all`: 528/0/0 auf `7b201fbaf089c3731c13f09a2c89aeb0f63b763b`, Log `manage-20261207-223050-991-ec486b.log`, 49:14.479, mit opt-in Diagnose; [Original einschließlich SHA-256 und Trace-Grenzen](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2450), [Trace-Auswertung](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2454).
- Zweiter Volltest: 528/0/0 auf `199eb9d208bf87e97ffb8eb86d678b0c2999ea29`, Log `manage-20261207-233036-653-7f9d37.log`, 48:37.391, keine ClipboardTrace-Zeilen. Zusammen 1056/1056 Planplätze, je 494 nicht erhöhte GUI-Starts, keine separat belegten äußeren numerischen Exitcodes oder JSON-Prüfung; sporadische Publikation nicht abschließend erklärt. [Original](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2458).
- Privilegiertes Archiv-Gate `--test-privileged` 3/0/0 auf `424c2a9a1d01fd1437fca8165f31fdc5e827674b` (produkt-/testgleich zu zweitem Volltest), Log `manage-20261208-002329-913-ad077d.log`, 8,724 s. Owner/Group direkt und Kindtoken ohne SeSecurityPrivilege, Audit-SACL Collision/Replacement PASS; kein Nachweis für SACL-Erhalt bei nicht zugewiesenem Privileg. Äußerer numerischer Exitcode/JSON nicht separat belegt. [Original](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2462).
- A/B Debug auf `674706f3` 6/6 [Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2466); Release auf `32299181` 4/6 PASS, 2 FAIL [Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2470); erneut RED auf `ce999990e2015e36897a771c523281ee3795d062` (Isolated 1/AfterPrelude 1 PASS, AfterPrelude 2 FAIL, weitere Läufe abgebrochen/nicht begonnen, keine Summary.csv) [Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2482). Nach ANSI-Erwerbsretry Debug auf `0238a1a86ad0748aafe92bcb9db7392138bace82` 6/6 Exit 0, drei korrelierte Refresh-Aufschübe, sechs Sentinel-Warnungen mit bestehenden Retries; Ursache nicht nachgewiesen, Release-Gegenlauf offen [Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2484). **Nutzerentscheidung:** weitere isolierte Clipboard-Serien zurückgestellt, reguläre Folgetests beobachten, Produktarbeit fortsetzen; kein Test abgeschwächt und Release-A/B nicht abgenommen [Original](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2486).

**Direkte Nachweiswege 09.12.2026:** [Standardregression 99/99](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/Entwicklungsjournal.md?plain=1#L95) · [Delta-Build](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/Entwicklungsjournal.md?plain=1#L97) · [CopyAttributes/CopySecurity](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/Entwicklungsjournal.md?plain=1#L99) · [IgnoreAds RED/GREEN](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/Entwicklungsjournal.md?plain=1#L101) / [Gegenlauf](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/Entwicklungsjournal.md?plain=1#L103) · [DirectoryStreams RED](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/Entwicklungsjournal.md?plain=1#L105) · [DirectoryStreams GREEN](#nachweis-2026-12-09-directory-streams-green) · [Strukturprüfungen und erneuter GREEN-Lauf](#nachweis-2026-12-09-a12-directory-streams).

<a id="nachweis-2026-12-09-volltest-red"></a>

**09.12.2026 – Volltest RED und gezielte Korrektur zweier nachgewiesener Testfehler (A11; AUD-WORKER-0003/0005, UP-04/UP-06, A0-01, QA-01/03, MGMT-03).** Nutzertranskript `manage-20261209-124137-179-cc2163.log`, `--build --test-all --setup`, sauberer Quellcheckout `41ea5e749798d6dd43c1c0f0402d74a48041f942`, Windows 10.0.26300, PowerShell 7.7.0, MSBuild 18.12.3, x64 Debug/Release, alle angeforderten Environment-Voraussetzungen erfüllt. Rebuild, 32 Hilfeprojekte, 11 SFX-Sprachpakete und gepinntes UnRAR 7.2.7 erfolgreich. 581 Planplätze: 564 PASS, 17 FAIL, 0 SKIP, 01:04:26.409; Manager meldet fehlgeschlagene Testabnahme, äußerer numerischer Exit nicht separat ausgegeben; Setup-Abschluss nicht belegt, sechs weitere Gates ausdrücklich offen. Strukturelle Kontinuitäts-/35-Gap-Prüfungen PASS. Fehler: Debug PictView Initialisierung + sechs F3-Formate + UnicodeLongPath (8; CRT RTC#1), Legacy Find Release/Debug (2 Managerplätze, beide Baseline Mappingfehler erwartet 1 statt 2 Treffer; Debug ViewPictView zusätzlich Timeout/CRT-Dialog), je zwei rekursive Dateikompressionsfälle (4) und SavedUnicodeCopyFilter (2), Debug Renamer AdvancedClipboardExportOriginal (1, Timeout exakte Text-/Sequenzpublikation). Je 15/18 Filterfälle PASS. FileCompression bricht jeweils nach erfolgreichen Datei-/Byte-/Kompressions-/ReadOnly-/Zeit-/ADS-Byteassertions bei `Get-Item -Stream` auf vorhandenem Langpfad ab; derselbe Providerdefekt ist aus IgnoreAds/DirectoryStreams bekannt. Ausschließlich Inventarisierung auf vorhandenen unabhängigen W-Helfer umgestellt; Anzahl 2 und alle übrigen Assertions bleiben erhalten. SavedUnicodeCopyFilter konfiguriert eine ausschließlich nicht passende Namensmaske; der ursprüngliche erwartete Legacy-Engine-Unsupported-Dialog ist durch native W-Maskenauswertung in `src/fileswn8.cpp` überholt: Einzel-/Batch-Ablehnung ohne Veröffentlichung bleibt fachlich unverändert, exakte unterschiedliche Meldungen geprüft. Driver-Blob-Pin im Session-Runner synchronisiert, Filtergruppe weiterhin isoliert/BLOCKED, Manager/Registry unverändert geprüft. Kein Produktcode geändert, keine sonstigen Tests angepasst, kein eigener Windows-/CI-Gegenlauf; sämtliche sechs Korrekturen unbestätigt, restliche REDs nicht behoben, keine Gap-ID geschlossen. Gezielte Gegenläufe und weitere Arbeit gemäß [Übergabe](Arbeitsstand-und-Uebergabe.md); Release NO-GO.

<a id="nachweis-2026-12-09-filter-gegenlauf"></a>

**09.12.2026 – Sechs isolierte Filter-Gegenläufe GREEN und erneute Testvertragsprüfung (AUD-WORKER-0003/0005; UP-04/06, QA-01/03, MGMT-03).** Nutzertranskript 143651 Bytes, SHA-256 `8225993c505869d0e0857ae49d81bdb686431bfc8ccc55b50bb710c3324ab1ed`; Fast-forward `41ea5e74..0bb29fe5`, Teststand `0bb29fe51bb6a38d4bf8b9b3ea16f2d90df48bbf` laut Pull (lokaler HEAD/Arbeitsbaum nicht separat ausgegeben). `Invoke-IsolatedLongPaths.ps1` je Release/Debug x64 mit `SavedUnicodeRecursiveFileCompressionDefault`, `SavedUnicodeRecursiveFileCompressionPreserve`, `SavedUnicodeCopyFilter`, isolierte Buildpfade, GUID-Profile, nicht erhöht. Alle sechs vollständigen Fälle ohne FAIL/SKIP, Schleife mit Exitcode-Abbruchprüfung durchlaufen, letzte numerische Exitcodes nicht separat ausgegeben. GUI-Timing (ms/Report-ID, in Befehlsreihenfolge): Release 3131/`081e2f2a34e1452789f42e9974c425a6`, 3228/`7dd332289fe447d5bc3d6fb7e1447f36`, 4621/`2ecdae2c86ca42658c28a5ced89a03a5`; Debug 3347/`997c55cfce6f4d5e8f8864a6b6f10033`, 3569/`4cea00cbab1544899dfe2688e1e3af45`, 4822/`42155ad7140e4e67a5dd4a8082de24e6`; jeweils Clipboard-Snapshot restauriert/STA beendet. Kompression/ReadOnly/LastWrite/ADS-Bytes und -Anzahl (je vier Quell-/Zieldateien pro Fall), vollständige Baum-/Byteassertions, kein Extra-Staging; Einzel-/Zweifach-F5 ausgeschlossen, Quellbytes unverändert, leeres Ziel. Kumulativ je 18/18 Filterplätze (15 frühere PASS plus 3 Gegenläufe pro Variante), kein neuer integrierter Volltest. Erneuter Auditabgleich auf Nutzerfrage: alte/neue Testquellen und `src/fileswn8.cpp` geprüft; die native ADS-Inventarisierung ersetzt allein die fehlerhafte Providerabfrage bei Sollzahl 2. Der Produktcommit `9cd2a5eb05c0676fa224c0445a092831f3dffb25` (08.12.) hatte pauschale Filterablehnung bereits durch native Maskenauswertung ersetzt; [Auditvertrag](audit-details/AUD-WORKER-0003.md#aud-worker-0003) benennt explizit das unveränderte fachliche Soll statt des historischen Unsupported-Texts. Die Dialogassertion ist damit veraltet, keine Änderung der Daten-/Ausschlussassertions. Positive und gemischte reguläre Selektion, vollständiger Originaldialog, weitere Masken-/Advanced-/Worker-Parität bleiben offen; kein vollständiger Produktnachweis aus dem Negativfall. Elf Manager-REDs weiterhin offen; keine Gap-ID geschlossen. Nur Dokumentation in diesem Auftrag geändert; keine neuen Tests/Produktänderungen, kein eigener Windows-/CI-Lauf, Session-Adapterprüfung noch offen. Nächster Schritt [Übergabe](Arbeitsstand-und-Uebergabe.md). Release NO-GO.

<a id="nachweis-2026-12-09-session-check"></a>

**09.12.2026 – Session-Adapterprüfung PASS; PictView-Diagnose (MGMT-03, WIC-02, QA-03).** Nutzerprotokoll: Fast-forward `0bb29fe5..921e3a24`, `pwsh -NoProfile -File .\\manage-gui-session.ps1 --check` auf `921e3a24506b2da8f1970ff1a7d73c3157c4e351` laut Pull (lokaler HEAD/Arbeitsbaum und numerischer Exit nicht separat ausgegeben). Renamer-Helfer parsebar; synthetische PASS/FAIL/BLOCKED-Status, JSON-Zähler und Prozessidentitäten korrekt; stdout/stderr inklusive Schlusszeilen und Worker-Exitcode, LF/CRLF sowie fehlende/mehrdeutige Adapteranker PASS; Adapter parsebar, Renamer 124, 7-Zip 25, ZIP-Mutationsfälle 4; exakte Renamer-Planselektion für Default-/Einzel-/Doppelvarianten und --test-all PASS. Keine reale GUI-Ausführung; Filtergruppe weiterhin isoliert/BLOCKED. PictView-Startpfad statisch bis InitViewer/LoadConfiguration und WIC-Optionspublikation geprüft: `pictview.cpp:359` verengt gepacktes uint64 ohne Maske auf DWORD, potenzieller RTC#1-Kandidat, aber nicht als Ursache der gemeldeten Initialisierung bestätigt. Hosttest beendet den eigenen Prozess bei Fehlerdialog, deshalb separate manuelle Debug-Reproduktion/Callstack vor Produktänderung; keine Teständerung, kein eigener Windows-/CI-Lauf, elf RED-Plätze offen, keine Gap-Schließung. [Übergabe](Arbeitsstand-und-Uebergabe.md). Release NO-GO.

<a id="nachweis-2026-12-09-pictview-rtc-fix"></a>

**PictView RTC#1, 09.12.2026:** Nutzerdebugger lokalisierte `WicBitmapPresenter.cpp:28`; Produktkorrektur durch COLORREF-Byteextraktion ohne SDK-Makroverengung, Tests unverändert. [Vollständiger unveränderter Nachweis](archiv/2026-12-09-8d00d2db/Entwicklungsjournal.md#nachweis-2026-12-09-pictview-rtc-fix).

<a id="nachweis-2026-12-09-pictview-green"></a>

**PictView RED→GREEN, 09.12.2026:** sauberer HEAD `b1b36e1f`, Delta-Build Debug/Release, 8/8 Debug-Managerplätze (Plugininitialisierung, sechs F3-Formate, UnicodeLongPath) und isoliertes Find ViewPictView 1/1 GREEN; kein neuer Release-GUI-/Volltest/Setup. [Logs, Hashes und Einzelassertions](archiv/2026-12-09-8d00d2db/Entwicklungsjournal.md#nachweis-2026-12-09-pictview-green). 14/17 ursprüngliche Manager-REDs behoben, Release NO-GO.

<a id="nachweis-2026-12-09-find-map-diagnose"></a>

**09.12.2026:** Erste isolierte Mappingdiagnose: Baseline RED, Opt-in-Trace vorbereitet. [Unveränderter vollständiger Nachweis](archiv/2026-12-09-9e842b12/Entwicklungsjournal.md#nachweis-2026-12-09-find-map-diagnose).

<a id="nachweis-2026-12-09-find-map-diagnose-red"></a>

**09.12.2026:** Debug-Diagnose auf 4d46b066: Exit 1, zwei Treffer, kein Trace; Fixture erhalten. [Unveränderter vollständiger Nachweis](archiv/2026-12-09-9e842b12/Entwicklungsjournal.md#nachweis-2026-12-09-find-map-diagnose-red).

<a id="nachweis-2026-12-09-find-map-diagnose-stufe2"></a>

**09.12.2026:** Direkte Fixture-Prüfung: Trace fehlt; zweite isolierte Diagnose vor Inhaltsprüfung und nach Mapping implementiert. [Unveränderter vollständiger Nachweis](archiv/2026-12-09-9e842b12/Entwicklungsjournal.md#nachweis-2026-12-09-find-map-diagnose-stufe2).

<a id="nachweis-2026-12-09-find-map-unicode-fix"></a>

**09.12.2026:** Unicode-Verlust beim Environment-Reload nachgewiesen und W-Produktkorrektur implementiert; isolierte TEMP/TMP-Overrides erhalten, temporäre Find-Traces entfernt. [Unveränderter vollständiger Nachweis](archiv/2026-12-09-7c6af489/Entwicklungsjournal.md#nachweis-2026-12-09-find-map-unicode-fix).

<a id="nachweis-2026-12-09-find-map-quiet-fix"></a>

**09.12.2026:** Mapping-Gegenlauf zunächst Modal-Timeout RED, produktseitig HANDLES_Q für CreateFileMapping/MapViewOfFile; erfolgreiche Handles bleiben überwacht. [Unveränderter vollständiger Nachweis](archiv/2026-12-09-7c6af489/Entwicklungsjournal.md#nachweis-2026-12-09-find-map-quiet-fix).

<a id="nachweis-2026-12-09-find-map-green"></a>

**09.12.2026:** Legacy Find Baseline Debug/Release GREEN auf 7c6af489 (Mappingfehler, exakt ein unbeeinträchtigter Treffer, Quellbytes, Ganzwortgrenzen/Settings). Environment-/Win32-Parität offen. [Unveränderter vollständiger Nachweis](archiv/2026-12-09-f1bbe753/Entwicklungsjournal.md#nachweis-2026-12-09-find-map-green).

<a id="nachweis-2026-12-09-renamer-export-fix"></a>

**09.12.2026:** Renamer ExportOriginal RED, WM_COPY durch expliziten geprüften UTF-16-Clipboard-Export mit begrenzter Akquisition ersetzt; Tests unverändert, alte Sperrursache nicht direkt bewiesen. [Unveränderter vollständiger Nachweis](archiv/2026-12-09-f1bbe753/Entwicklungsjournal.md#nachweis-2026-12-09-renamer-export-fix).

<a id="nachweis-2026-12-09-renamer-export-green"></a>

**09.12.2026:** Sauberer Produkt-HEAD eaaf0488, Delta-Build Debug/Release x64 GREEN; letzter Renamer-RED ExportOriginal Debug GREEN, 17/17 ursprüngliche REDs gezielt gegengeprüft, kein integrierter Gesamt-/Paketnachweis. [Unveränderter vollständiger Nachweis](archiv/2026-12-09-f1bbe753/Entwicklungsjournal.md#nachweis-2026-12-09-renamer-export-green).

<a id="nachweis-2026-12-09-renamer-clipboard-regression"></a>

**09.12.2026:** Debug 6/6 und Release 7/7 neue Renamer-Clipboard-Fälle auf f1bbe753 (Produktbuild eaaf0488) GREEN, kumulativ 14/14. Exakte Daten/Metadaten, Vorschau, Endzustand, Clipboard-Restaurierung PASS; kein integrierter Volltest. [Vollständiger Nachweis](archiv/2026-12-09-27f113ad/Entwicklungsjournal.md#nachweis-2026-12-09-renamer-clipboard-regression).

<a id="nachweis-2026-12-09-environment-probe"></a>

**09.12.2026 – Environment-Probe (QA-03):** Nutzerprotokoll: beide Unicode-Namen/Werte im Kindprozess vor/nach WM_SETTINGCHANGE (SendMessageTimeout PASS) exakt erhalten. Fehlende Werte in ursprünglicher pwsh korrekt (prozesslokale Übergabe). Debug gemäß Ablauf angenommen, Variante/Option/HEAD nicht separat ausgegeben; Release-Nachweis nicht eindeutig vorhanden. Kein Produktfehler aus Elternprozess-FAIL ableitbar. Release separat prüfen; Win32/automatisierter Nachweis offen. Keine Code-/Teständerung oder Gap-Schließung.

<a id="nachweis-2026-12-09-environment-automation"></a>

**09.12.2026 – Environment-Reload automatisiert (QA-03/MGMT-03, A4/A8/A10).** Nutzer verlangt vollständige Automatisierung statt manueller Bedienung. Neuer `Invoke-EnvironmentReload.ps1` baut isolierten x64-Host je Variante, protokolliert HEAD/Binär-SHA, vererbt GUID-scoped prozesslokale ASCII-/Unicode-Namen und Werte; restauriert Worker-Umgebung. Neuer `EnvironmentReload-GuiCase.ps1`: GUID-Profil setzt Reload-Option/Close Shell, überprüft gespeicherte Werte, echter CEditLine-Enter-Handler über PID-/HWND-geprüfte Nachrichten, exakter Command-Roundtrip, zwei reale cmd/pwsh-Kindprozesse mit frischem Phasen-/Nonce-Marker und PID-Kette, ordinaler Vergleich von Namen/Werten und TEMP/TMP, gezielte WM_SETTINGCHANGE-Nachricht, Quellhash und Kindprozessende. Nur neue Testauswahl/Fixture, keine bestehenden Assertions oder Produktcode geändert. Selector `--test-gui-environment-reload` (Debug/Release kombinierbar) automatisch in --test-all, Registry registriert Runner/Helper; Session-Runner explizit BLOCKED (frische Prozessumgebung), Driver-Blob aktualisiert. Keine systemweite Änderung, kein Broadcast. Windows-/MSVC-/PowerShell-/CI-Ausführung hier nicht möglich; keine neue PASS-Aussage. Isolierter x64-Nachweis (kein regulärer Win32-/vollständiger Reload-/Fehlerfallnachweis) und beide Runner-/Registry-/Dokumentprüfungen gemäß [Übergabe](Arbeitsstand-und-Uebergabe.md) offen. A12: abgeschlossener Clipboard-Nachweis byteidentisch archiviert, Anker erhalten. Release NO-GO.

## Vorlage für zukünftige Einträge

Datum, Auftrag, betroffene AUD-/Gap-IDs, Ausgangs-/Test-SHA, Befund/Ursache, Entscheidung, betroffene Dateien, reale Tests (Befehl, Umgebung, Ergebnis/Exit, Log/Hash), Restrisiken und nächster Schritt. Offene Abnahme nicht aus statischer Prüfung schließen; Verweise statt Kopien in anderen Dokumenten. A12 bei jedem Pflegevorgang anwenden.
