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

**Rotierte Nachweise 08.–09.12.2026:** unveränderte vollständige Einträge im [Originaljournal](archiv/2026-12-12-db45574f/Entwicklungsjournal.md), Quellstand `db45574f505a03fc5baef2deb7997b363e566b3b`; die nachfolgenden Anker führen direkt zum jeweiligen Original. Aktive Übergabe und Gap-Karten behalten die aktuellen Ergebnisse und offenen Grenzen.

<a id="nachweis-2026-12-09-directory-streams-green"></a>
[Originalnachweis nachweis-2026-12-09-directory-streams-green](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-directory-streams-green).

<a id="nachweis-2026-12-09-a12-directory-streams"></a>
[Originalnachweis nachweis-2026-12-09-a12-directory-streams](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-a12-directory-streams).

<a id="nachweis-2026-12-08-volltest-ab"></a>
[Originalnachweis nachweis-2026-12-08-volltest-ab](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-08-volltest-ab).

<a id="nachweis-2026-12-09-volltest-red"></a>
[Originalnachweis nachweis-2026-12-09-volltest-red](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-volltest-red).

<a id="nachweis-2026-12-09-filter-gegenlauf"></a>
[Originalnachweis nachweis-2026-12-09-filter-gegenlauf](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-filter-gegenlauf).

<a id="nachweis-2026-12-09-session-check"></a>
[Originalnachweis nachweis-2026-12-09-session-check](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-session-check).

<a id="nachweis-2026-12-09-pictview-rtc-fix"></a>
[Originalnachweis nachweis-2026-12-09-pictview-rtc-fix](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-pictview-rtc-fix).

<a id="nachweis-2026-12-09-pictview-green"></a>
[Originalnachweis nachweis-2026-12-09-pictview-green](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-pictview-green).

<a id="nachweis-2026-12-09-find-map-diagnose"></a>
[Originalnachweis nachweis-2026-12-09-find-map-diagnose](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-find-map-diagnose).

<a id="nachweis-2026-12-09-find-map-diagnose-red"></a>
[Originalnachweis nachweis-2026-12-09-find-map-diagnose-red](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-find-map-diagnose-red).

<a id="nachweis-2026-12-09-find-map-diagnose-stufe2"></a>
[Originalnachweis nachweis-2026-12-09-find-map-diagnose-stufe2](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-find-map-diagnose-stufe2).

<a id="nachweis-2026-12-09-find-map-unicode-fix"></a>
[Originalnachweis nachweis-2026-12-09-find-map-unicode-fix](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-find-map-unicode-fix).

<a id="nachweis-2026-12-09-find-map-quiet-fix"></a>
[Originalnachweis nachweis-2026-12-09-find-map-quiet-fix](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-find-map-quiet-fix).

<a id="nachweis-2026-12-09-find-map-green"></a>
[Originalnachweis nachweis-2026-12-09-find-map-green](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-find-map-green).

<a id="nachweis-2026-12-09-renamer-export-fix"></a>
[Originalnachweis nachweis-2026-12-09-renamer-export-fix](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-renamer-export-fix).

<a id="nachweis-2026-12-09-renamer-export-green"></a>
[Originalnachweis nachweis-2026-12-09-renamer-export-green](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-renamer-export-green).

<a id="nachweis-2026-12-09-renamer-clipboard-regression"></a>
[Originalnachweis nachweis-2026-12-09-renamer-clipboard-regression](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-renamer-clipboard-regression).

<a id="nachweis-2026-12-09-environment-probe"></a>
[Originalnachweis nachweis-2026-12-09-environment-probe](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-environment-probe).

<a id="nachweis-2026-12-09-environment-automation"></a>
[Originalnachweis nachweis-2026-12-09-environment-automation](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-environment-automation).

<a id="nachweis-2026-12-09-environment-shellid-red"></a>
[Originalnachweis nachweis-2026-12-09-environment-shellid-red](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-environment-shellid-red).

<a id="nachweis-2026-12-09-environment-green"></a>
[Originalnachweis nachweis-2026-12-09-environment-green](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-environment-green).

<a id="nachweis-2026-12-09-strukturpruefungen-green"></a>
[Originalnachweis nachweis-2026-12-09-strukturpruefungen-green](archiv/2026-12-12-db45574f/Entwicklungsjournal.md#nachweis-2026-12-09-strukturpruefungen-green).

<a id="nachweis-2026-12-09-volltest-fokus-red"></a>

**09.12.2026:** Volltest a67c3589 569/14/0 von 583; Rebuild PASS, 14 identische Fokusabbrüche vor F3, abgesicherte Testkorrektur. [Vollständiger RED-Nachweis](archiv/2026-12-09-7c88f549/Entwicklungsjournal.md#nachweis-2026-12-09-volltest-fokus-red).

<a id="nachweis-2026-12-09-pictview-fokus-green"></a>

**09.12.2026 – Rotierter PictView-Fokusnachweis.** Die 14 Fokus-REDs sind gezielt GREEN. [Unveränderter Originaleintrag](archiv/2026-12-12-5e92fe63/Entwicklungsjournal.md#nachweis-2026-12-09-pictview-fokus-green).

<a id="nachweis-2026-12-12-fokus-isolation"></a>

**12.12.2026 – Rotierter Nachweis:** Fokus-Isolationsbefund: konkrete Schreibursache nicht nachgewiesen; letzter regulärer Vorgänger Slot 130, sichere Diagnose nur im getrennten Profil. [Unveränderter Originaleintrag](archiv/2026-12-12-e72c9411/Entwicklungsjournal.md#nachweis-2026-12-12-fokus-isolation).

<a id="nachweis-2026-12-12-fokus-diagnose-blocked"></a>

**12.12.2026 – Rotierter Nachweis:** Kontrollierte Diagnose vor GUI-Start BLOCKIERT: definierter Ausgangszustand fehlte; kein neuer RED/GREEN. [Unveränderter Originaleintrag](archiv/2026-12-12-e72c9411/Entwicklungsjournal.md#nachweis-2026-12-12-fokus-diagnose-blocked).

<a id="nachweis-2026-12-12-fokus-snapshot-bestaetigt"></a>

**12.12.2026 – Rotierter Nachweis:** Lesender Snapshot 1/1 bestätigt, separates Profil nicht bestätigt; keine kausale Zuordnung. [Unveränderter Originaleintrag](archiv/2026-12-12-e72c9411/Entwicklungsjournal.md#nachweis-2026-12-12-fokus-snapshot-bestaetigt).

<a id="nachweis-2026-12-12-fokus-begleitlogging"></a>

**12.12.2026 – Rotierter Nachweis:** Nutzerentscheidung: Sonderdiagnose zurückgestellt; lesendes FOCUS-REGISTRY-Begleitlogging in beiden Runnern implementiert, spätere Laufzeitbeobachtung offen. [Unveränderter Originaleintrag](archiv/2026-12-12-e72c9411/Entwicklungsjournal.md#nachweis-2026-12-12-fokus-begleitlogging).

<a id="nachweis-2026-12-12-fokus-smoke-zip-abgleich"></a>

**12.12.2026 – Rotierter Fokus-/ZIP-Nachweis.** Vollständiger unveränderter Nachweis im [Archivstand 5e92fe63](archiv/2026-12-12-5e92fe63/Entwicklungsjournal.md#nachweis-2026-12-12-fokus-smoke-zip-abgleich).

<a id="nachweis-2026-12-12-zip-preflight"></a>

**12.12.2026 – ZIP-Entwicklungsnachweis:** [Unveränderter Originaleintrag](archiv/2026-12-12-cf2e4a71/Entwicklungsjournal.md#nachweis-2026-12-12-zip-preflight). Konsolidierter aktueller Stand in der Übergabe und UP-03.

<a id="nachweis-2026-12-12-zip-payload"></a>

**12.12.2026 – ZIP-Entwicklungsnachweis:** [Unveränderter Originaleintrag](archiv/2026-12-12-cf2e4a71/Entwicklungsjournal.md#nachweis-2026-12-12-zip-payload). Konsolidierter aktueller Stand in der Übergabe und UP-03.

<a id="nachweis-2026-12-12-zip-spl-extraktionsprobe"></a>

**12.12.2026 – ZIP-Entwicklungsnachweis:** [Unveränderter Originaleintrag](archiv/2026-12-12-cf2e4a71/Entwicklungsjournal.md#nachweis-2026-12-12-zip-spl-extraktionsprobe). Konsolidierter aktueller Stand in der Übergabe und UP-03.

<a id="nachweis-2026-12-12-zip-descriptor-zip64"></a>

**12.12.2026 – ZIP-Entwicklungsnachweis:** [Unveränderter Originaleintrag](archiv/2026-12-12-cf2e4a71/Entwicklungsjournal.md#nachweis-2026-12-12-zip-descriptor-zip64). Konsolidierter aktueller Stand in der Übergabe und UP-03.

<a id="nachweis-2026-12-12-zip-zipcrypto"></a>

**12.12.2026 – ZIP-Entwicklungsnachweis:** [Unveränderter Originaleintrag](archiv/2026-12-12-cf2e4a71/Entwicklungsjournal.md#nachweis-2026-12-12-zip-zipcrypto). Konsolidierter aktueller Stand in der Übergabe und UP-03.

<a id="nachweis-2026-12-12-zip-zipcrypto-rtc-red"></a>

**12.12.2026 – Rotierter ZIP-Nachweis:** ZipCrypto Debug-SPL RED auf e72c9411, RTC-Korrektur im Produktcode. [Unveränderter Originaleintrag](archiv/2026-12-12-d0aca422/Entwicklungsjournal.md#nachweis-2026-12-12-zip-zipcrypto-rtc-red).

<a id="nachweis-2026-12-12-zip-aes"></a>

**12.12.2026 – Rotierter ZIP-Nachweis:** ZipCrypto RTC-Gegenlauf auf 801cc370 GREEN; interne AES-Stufe. [Unveränderter Originaleintrag](archiv/2026-12-12-d0aca422/Entwicklungsjournal.md#nachweis-2026-12-12-zip-aes).

<a id="nachweis-2026-12-12-zip-aes-kombination"></a>

**12.12.2026 – Rotierter ZIP-Nachweis:** AES AE-1/AE-2, 22 SPL-Fixtures auf 88c59639 GREEN; kombinierte Layout-Abnahme vorbereitet. [Unveränderter Originaleintrag](archiv/2026-12-12-d0aca422/Entwicklungsjournal.md#nachweis-2026-12-12-zip-aes-kombination).

<a id="nachweis-2026-12-12-zip-host-anbindung"></a>

**12.12.2026 – Rotierter ZIP-Nachweis:** 78 AES-Kombinationsfixtures auf cf2e4a71 GREEN; produktive W-Panel-/F5-Anbindung mit V3-Decline und UTF-8-Passwortdialog. [Unveränderter Originaleintrag](archiv/2026-12-12-d0aca422/Entwicklungsjournal.md#nachweis-2026-12-12-zip-host-anbindung).

<a id="nachweis-2026-12-12-zip-host-debug-green"></a>

**12.12.2026 – Rotierter ZIP-Nachweis:** Debug-Host 4/4 GREEN auf 87a5a929; beide Delta-Builds; zwei Clipboard-Sentinel-Warnungen mit erfolgreichem Retry, acht Fokus-Snapshots 1/0. [Unveränderter Originaleintrag](archiv/2026-12-12-d0aca422/Entwicklungsjournal.md#nachweis-2026-12-12-zip-host-debug-green).

<a id="nachweis-2026-12-12-zip-host-release-green"></a>

**12.12.2026 – Rotierter ZIP-Nachweis:** Release-Host 4/4 GREEN auf 888475be; acht Fokus-Snapshots 1/0 ohne Warnung; UnicodeDelete-RED vorbereitet. [Unveränderter Originaleintrag](archiv/2026-12-12-d0aca422/Entwicklungsjournal.md#nachweis-2026-12-12-zip-host-release-green).

<a id="nachweis-2026-12-12-zip-unicode-delete-red"></a>

**12.12.2026 – Rotierter ZIP-Nachweis.** Vollständiger unveränderter Nachweis im [Archivstand 5e92fe63](archiv/2026-12-12-5e92fe63/Entwicklungsjournal.md#nachweis-2026-12-12-zip-unicode-delete-red).

<a id="nachweis-2026-12-12-zip-unicode-delete-green"></a>

**12.12.2026 – Rotierter W-F8-Nachweis:** Debug UnicodeDelete 1/1 GREEN auf c4b2cb4f, beide Delta-Builds; zwei Pipeline-stop-Meldungen vor erfolgreichen PictView-Exportprüfungen; Fokus 1/0, keine Clipboard-Warnung. [Unveränderter Originaleintrag](archiv/2026-12-12-d0aca422/Entwicklungsjournal.md#nachweis-2026-12-12-zip-unicode-delete-green).

<a id="nachweis-2026-12-12-zip-unicode-delete-release-green"></a>

**12.12.2026 – Rotierter W-F8-Nachweis:** Release UnicodeDelete 1/1 GREEN auf 86943148 (Produktbuild c4b2cb4f), Fokus 1/0, keine Clipboard-Warnung. [Unveränderter Originaleintrag](archiv/2026-12-12-d0aca422/Entwicklungsjournal.md#nachweis-2026-12-12-zip-unicode-delete-release-green).

<a id="nachweis-2026-12-12-zip-session-green"></a>

**12.12.2026 – ZIP-Session GREEN.** Vollständiger unveränderter Nachweis im [Archivstand 5e92fe63](archiv/2026-12-12-5e92fe63/Entwicklungsjournal.md#nachweis-2026-12-12-zip-session-green); Folge-Regression 36/36 GREEN, siehe nächster Nachweis.

<a id="nachweis-2026-12-12-zip-regression-green-unicode-create"></a>

**12.12.2026 – Rotierter ZIP-Nachweis.** Vollständiger unveränderter Nachweis im [Archivstand 5e92fe63](archiv/2026-12-12-5e92fe63/Entwicklungsjournal.md#nachweis-2026-12-12-zip-regression-green-unicode-create).

<a id="nachweis-2026-12-12-zip-unicode-create-red"></a>

**12.12.2026 – Rotierter ZIP-W-Create-Nachweis.** UnicodeCreate RED auf 5e92fe63; produktive W-Create-Korrektur, spätere Hostmatrix auf 65b04e33 GREEN. [Unveränderter Originaleintrag](archiv/2026-12-13-fd3fd70a/Entwicklungsjournal.md#nachweis-2026-12-12-zip-unicode-create-red). Restparität offen.

<a id="nachweis-2026-12-12-test-all"></a>

Historischer Volltestauftrag mit gezielten nativen Papierkorb-/ADS-Gegenläufen und GUI-/EFS-/SFX-Befunden. [Unveränderter Originaleintrag](archiv/2026-12-13-9767ef61/Entwicklungsjournal.md#nachweis-2026-12-12-test-all).

<a id="nachweis-2026-12-12-test-all-fortsetzung"></a>

**12.12.2026 – Rotierter Standardnachweis.** 90/14/0 kumulativ auf 542c0030, später Nutzervolltest 595/1/0. [Unveränderter Originaleintrag](archiv/2026-12-13-fd3fd70a/Entwicklungsjournal.md#nachweis-2026-12-12-test-all-fortsetzung).

<a id="nachweis-2026-12-12-volltest-595"></a>

Historischer integrierter Volltest 595/596. Ein Archiv-ADS-RED, alle GUI-Fälle GREEN. [Unveränderter Originaleintrag](archiv/2026-12-13-9767ef61/Entwicklungsjournal.md#nachweis-2026-12-12-volltest-595).

<a id="nachweis-2026-12-13-archiv-ads-sharing"></a>

Historische RED-Diagnose und gezielte ADS-Sharing-Korrektur. [Unveränderter Originaleintrag](archiv/2026-12-13-9767ef61/Entwicklungsjournal.md#nachweis-2026-12-13-archiv-ads-sharing).

<a id="nachweis-2026-12-13-archiv-ads-green"></a>

Gezielter Archiv-ADS-Gegenlauf GREEN. [Unveränderter Originaleintrag](archiv/2026-12-13-9767ef61/Entwicklungsjournal.md#nachweis-2026-12-13-archiv-ads-green).

<a id="nachweis-2026-12-13-ads-regression-green"></a>

Verwandte native ADS-/Archivregression 5/5 GREEN. [Unveränderter Originaleintrag](archiv/2026-12-13-9767ef61/Entwicklungsjournal.md#nachweis-2026-12-13-ads-regression-green).

<a id="nachweis-2026-12-13-volltest-596"></a>

Integrierter Nutzervolltest auf dc1375ef: 596 PASS / 0 FAIL / 0 SKIP, einschließlich aller erforderlichen Standardvoraussetzungen. [Unveränderter Originaleintrag](archiv/2026-12-13-9767ef61/Entwicklungsjournal.md#nachweis-2026-12-13-volltest-596).

<a id="nachweis-2026-12-13-privileged-green"></a>

Separates privilegiertes Archiv-Gate 3/3 GREEN, produktgleicher Stand zum Volltest. [Unveränderter Originaleintrag](archiv/2026-12-13-9767ef61/Entwicklungsjournal.md#nachweis-2026-12-13-privileged-green).

<a id="nachweis-2026-12-13-zip-session-green"></a>

ZIP-UnicodeCreate Session Release x64 1/1 GREEN. [Unveränderter Originaleintrag](archiv/2026-12-13-9767ef61/Entwicklungsjournal.md#nachweis-2026-12-13-zip-session-green).

<a id="nachweis-2026-12-13-delta-sfx-green"></a>

Delta-Build mit Win32-SFX GREEN. [Unveränderter Originaleintrag](archiv/2026-12-13-9767ef61/Entwicklungsjournal.md#nachweis-2026-12-13-delta-sfx-green).

<a id="nachweis-2026-12-13-full-build-setup-green"></a>

Full-Rebuild und Setup auf 218bec2ec GREEN, x64 Debug/Release, Win32-SFX, 242 Buildhashes und vier Pakete. Installer-/Clean-/Vierfachabnahme offen. [Unveränderter Originaleintrag](archiv/2026-12-13-9767ef61/Entwicklungsjournal.md#nachweis-2026-12-13-full-build-setup-green).

<a id="nachweis-2026-12-13-artifact-provenance-green"></a>

Lokale Release-Dateien gegen Prüfsummenmanifest und vollständiges Provenienz-JSON geprüft, Artefakt-SHA 218bec2ec. Installer-/VM-Abnahme offen. [Unveränderter Originaleintrag](archiv/2026-12-13-9767ef61/Entwicklungsjournal.md#nachweis-2026-12-13-artifact-provenance-green).

<a id="nachweis-2026-12-13-up-01-inventar"></a>

WinSCP source-only, 33 Solution-/Build-/Release-SPLs pro x64-Variante und Modulrollen statisch abgeglichen. Funktionslücken bleiben in der Modulmatrix. [Unveränderter Originaleintrag](archiv/2026-12-13-409cfc2e/Entwicklungsjournal.md#nachweis-2026-12-13-up-01-inventar).

<a id="nachweis-2026-12-13-up-02-archiv-sdk"></a>

Nativer Archiv-SDK-Gegenlauf einschließlich V3 und Mutationsqueries in x64 und Win32 GREEN. [Unveränderter Originaleintrag](archiv/2026-12-13-409cfc2e/Entwicklungsjournal.md#nachweis-2026-12-13-up-02-archiv-sdk).

<a id="nachweis-2026-12-13-up-02-pe-exports"></a>

Erster PE-W-Exportnachweis: 33/33 SPLs je x64-Variante und Negativbaum wie erwartet. [Unveränderter Originaleintrag](archiv/2026-12-13-409cfc2e/Entwicklungsjournal.md#nachweis-2026-12-13-up-02-pe-exports).

<a id="nachweis-2026-12-13-up-02-pe-quellvertrag"></a>

Unveränderter PE-Quellvertrag nach direkt deklarierter Basisprüfung wieder GREEN. [Unveränderter Originaleintrag](archiv/2026-12-13-409cfc2e/Entwicklungsjournal.md#nachweis-2026-12-13-up-02-pe-quellvertrag).

<a id="nachweis-2026-12-13-up-03-zip-create-langziel"></a>

W-Create an 447-UTF-16-Zieleinheiten, beide Runner Debug/Release x64 GREEN. [Unveränderter Originaleintrag](archiv/2026-12-13-858b2400/Entwicklungsjournal.md#nachweis-2026-12-13-up-03-zip-create-langziel).

<a id="nachweis-2026-12-13-up-03-zip-create-langquelle"></a>

W-Create aus 442 UTF-16-Quelleinheiten, beide Runner Debug/Release x64 GREEN. [Unveränderter Originaleintrag](archiv/2026-12-13-858b2400/Entwicklungsjournal.md#nachweis-2026-12-13-up-03-zip-create-langquelle).

<a id="nachweis-2026-12-13-up-03-zip-create-abbruch"></a>

W-Create-Optionsabbruch am langen Ziel, beide Runner Debug/Release x64 GREEN. [Unveränderter Originaleintrag](archiv/2026-12-13-858b2400/Entwicklungsjournal.md#nachweis-2026-12-13-up-03-zip-create-abbruch).

<a id="nachweis-2026-12-13-up-03-zip-create-kollision"></a>

**13.12.2026 – ZIP-Create-Kollision GREEN:** vollständiger unveränderter Nachweis im [Originaljournal](archiv/2026-12-14-dc6c2d5d/Entwicklungsjournal.md#nachweis-2026-12-13-up-03-zip-create-kollision); Debug/Release regulär und Session GREEN, Konkurrenzarchiv bytegleich. W-Add-RED bleibt aktiv.

<a id="nachweis-2026-12-13-up-03-zip-add-red"></a>

**13.12.2026 – UP-03, AUD-PLUGIN-ZIP-0001: W-Add an bestehendem ZIP RED.** Basis `a4a15e0d856ddca59fd237de9d5f0c0c4a33f921`, Treiberblob `dc6ae7d123c6fb303e5b3a19f929f1c7cb44c9d9`, Fixturehelper `adc2b9bc73ea192799d4b31dca11336374d3141d`. `manage.cmd --debug --test-gui-zip-unicode-add`, auf Windows 10.0.26300.0, PowerShell 7.7.0 x64, erhöhter interaktiver Desktop, eigenes Prozess-TEMP, 7-Zip 26.06. Genau ein Fall, FAIL, Exit 1. Log `manage-20261213-194051-261-b3f2ff.log`, SHA-256 `8f4c65e7abccba52cf63b5da74f056a1b586bd3b0c5b898bc2b51bedfa86290d`. Unabhängig aufgebautes gültiges Deflate-ZIP, exakter CJK-/Nicht-BMP-/kombinierender Quellname, verifizierter Packdialog. Der tatsächliche eigene Meldungsdialog meldete Fehler 183 anstelle der ursprünglichen Add/Overwrite-Auswahl. Bestehendes Archiv und Quelle SHA-256-identisch, Clipboard-Restore PASS. Ursache: vorhandenes Ziel wird im Create-V1-Callback vor dem ZIP-Optionsdialog abgewiesen. Positiver Test verlangt ursprüngliche Add-Auswahl, exakten zentralen Memberbestand, unabhängige 7-Zip-Extraktion und Quell-/Altmember-SHA-256. Der positive Test ist in beiden Runnern explizit auswählbar und von den zehn bestehenden ZIP-Mutationsfällen getrennt, bis der neue Vertrag GREEN ist. Registry, Session `--check`, beide Einzelfall-`--list` und Release-Standardplan (zehn Fälle) PASS. Session-GUI und Release-Einzelfall für W-Add noch nicht ausgeführt. Nächster Schritt: Optionalen W-Add-Vertrag auf derselben Legacy-Bedienroute mit gehaltenem Original, identitätserhaltender Stagingpublikation und gesicherter Append-Semantik implementieren. Nach passenden Debug-x64-Builds zuerst exakt `manage.cmd --debug --test-gui-zip-unicode-add` wiederholen. Keine Produktänderung und kein neuer Produktbuild in diesem Teilschritt. W-Create-Rennfall bleibt vom bereits bestehenden Add-Ziel zu unterscheiden.

<a id="nachweis-2026-12-14-up-03-zip-tree-red-vorbereitung"></a>

**14.12.2026 – ZIP-Panel Fehler 123, Reproduktion vorbereitet:** ursprünglicher Nutzerbefund, zentrale ZIP-Verzeichnisanalyse und Testentwurf unverändert im [Originaljournal](archiv/2026-12-14-0a3efa9a/Entwicklungsjournal.md#nachweis-2026-12-14-up-03-zip-tree-red-vorbereitung); automatisierter RED und GREEN nachfolgend belegt.

<a id="nachweis-2026-12-14-up-03-zip-tree-red-fix"></a>

**14.12.2026 – UnicodeTree RED und Produktkorrektur:** Debug-RED (123) auf `de19b691`, Korrektur des gemeinsamen Snapshots auf `0a3efa9a`, exakte Provideridentität und Extraktionsschutz beibehalten, keine Teständerung. [Unveränderter Originalnachweis](archiv/2026-12-14-64a6eb40/Entwicklungsjournal.md#nachweis-2026-12-14-up-03-zip-tree-red-fix).

<a id="nachweis-2026-12-14-up-03-zip-tree-debug-green"></a>

**14.12.2026 – UnicodeTree Debug GREEN:** unveränderter regulärer Gegenlauf 1/1 PASS auf `0a3efa9a`, 6,869 s, exakte Verzeichnisnavigation, F5-SHA-256 und unveränderte Quelle/Archiv/Kontrolle. [Unveränderter Originalnachweis](archiv/2026-12-14-64a6eb40/Entwicklungsjournal.md#nachweis-2026-12-14-up-03-zip-tree-debug-green).

<a id="nachweis-2026-12-14-up-03-zip-tree-x64-green"></a>

**14.12.2026 – UnicodeTree 4/4 GREEN:** unveränderte Debug-/Release-Gegenläufe regulär und Session auf `0a3efa9a`/`64a6eb40`. [Unveränderter Originalnachweis](archiv/2026-12-15-ae8e1077/Entwicklungsjournal.md#nachweis-2026-12-14-up-03-zip-tree-x64-green).

<a id="nachweis-2026-12-15-up-03-zip-delete-panel-red"></a>

**15.12.2026 – Session 78/80, UnicodeDelete Panel RED:** [Vollständiger RED-Nachweis](archiv/2026-12-15-248a0073/Entwicklungsjournal.md#nachweis-2026-12-15-up-03-zip-delete-panel-red), beide Varianten auf `ae8e1077`.

<a id="nachweis-2026-12-15-up-03-zip-delete-isolation"></a>

**15.12.2026 – Isoliert 4/4 GREEN:** unverändert auf `ae8e1077`, integrierter RED offen; korrekte Löschung nachgewiesen. [Unveränderter Detail-/Isolationsnachweis](archiv/2026-12-15-47bd72fe/Entwicklungsjournal.md#nachweis-2026-12-15-up-03-zip-delete-isolation).

<a id="nachweis-2026-12-15-up-03-zip-delete-refresh-fix"></a>

**15.12.2026 – W-F8-Panel-Fix:** Fehlerbilder bestätigen veralteten Panelbestand; synchrones Relisting nach erfolgreicher W-Löschung auf `0fc342b2`, keine Teständerung. [Unveränderter Diagnose-/Fixnachweis](archiv/2026-12-15-0fc342b2/Entwicklungsjournal.md#nachweis-2026-12-15-up-03-zip-delete-refresh-fix).

<a id="nachweis-2026-12-15-up-03-zip-delete-refresh-session-green"></a>

**15.12.2026 – UP-03 / AUD-PLUGIN-ZIP-0001: W-F8-Fix Build und Session-Einzelfälle GREEN.** Sauberer Checkout `0fc342b26c840ab5cbf9648f61a2ca466caf5142`; `manage.cmd --debug --build-delta` erfolgreich, 85,716 s, `manage-20261215-010224-616-6f658a.log`. Debug/Release x64 jeweils fileswn7.cpp neu kompiliert und Host gelinkt, Win32-ZIP-SFX mit elf Sprachpaketen, UnRAR 7.2.7 und 32 HTML-Help-Projekte erfolgreich; kein wiederverwendbarer Full-Buildrecord. `pwsh -Sta -NoProfile -File .\manage-gui-session.ps1 --debug --release --test-gui-zip-unicode-delete`: 2 PASS, 0 FAIL/BLOCKED, zwei Starts, 17,215 s, Release 7175 ms, Debug 5946 ms; `gui-session-20261215-010353-63885520/results.json`. Nicht erhöhter GUI-Host, 7-Zip 26.06, exakt verbleibender Member, SHA-256, Panelrefresh, Quellenintegrität und beide Panelresets/Clipboard-Restore PASS, neun Fokus-Snapshots konstant 1/0, keine Clipboard-Retry-Warnung. SHA-256 der übermittelten Textdatei `b2683310c5363fe7cd9495f7eaf3ed3a67a08e54ed65a1686c383f0529fa1551`; einzelne Originallog-/JSON-Hashes und externe Exitcodes nicht separat belegt. Isoliert nach Fix GREEN, integrierter RED noch nicht nachweislich beseitigt; reguläre UnicodeDelete-Einzelfälle Debug/Release nach Fix offen. Danach reduzierte Session mit `--debug --release --test-gui-zip-host --test-gui-zip-mutation` (30 Fälle): erhält genau die vorhergehenden ZIP-Host-/Mutationsfälle des ursprünglichen RED, lässt die 50 späteren 7z-Fälle weg. Keine Produkt-/Teständerung. Strukturprüfungen, Originalarchiv und W-Add separat offen.

<a id="nachweis-2026-12-15-volltest-608-red"></a>

**15.12.2026 – Volltest RED, UP-03 / FIND-04 / QA-03:** sauberer Source-HEAD `0fc342b26c840ab5cbf9648f61a2ca466caf5142`, Windows 10.0.26300.0, PowerShell 7.7.0; `manage.cmd --build --test-all --setup`, Full-Rebuild Debug/Release x64, Win32-SFX (elf Sprachen), UnRAR 7.2.7 und 32 Help-Projekte GREEN. 606 PASS, 2 FAIL, 0 SKIP von 608 in 01:02:40.691, sechs separate Gates, Setup nicht erreicht; Log `manage-20261215-010513-270-f1fed2.log`, JSON `manage-20261215-010513-270-f1fed2.results.json` (übermitteltes Transkript, JSON nicht separat vorliegend). Beide regulären W-F8-UnicodeDelete-Fälle GREEN. Release Legacy Find UnicodeMasks: Trefferzahl und kopierte Originalidentität GREEN, ordinaler MSAA-Anzeigename RED; tatsächliche UTF-16-Einheiten fehlen im ursprünglichen Log, Ursache offen. Debug 7z UnicodeDirectoryMerge: Copy | Total: | Cancel nach erster Enabled-Prüfung, Staging-Datei und korrekter Guard vorhanden; kein Extraktionsendnachweis. Quellprüfung auf Basis `7378d36b` (nur Docs-Diff zum Test-HEAD): der Merge-Fall hatte die bereits im 7z-Pfadtest abgesicherte Fortschrittsbehandlung nicht; diese gezielt übernommen, keine Änderung der Zielinventar-/Hash-/Guard-/Quellen-/Archivassertions, kein Retry der Operation. Find erhält ausschließlich Ausgabe der erwarteten/tatsächlichen UTF-16-Einheiten bei unverändertem ordinalem FAIL. Geänderte Dateien: SevenZip-HostCases.ps1, LegacyFind-GuiCases.ps1, Abnahmekarten/Übergabe/Journal; beide Runner nutzen dieselben Fallfunktionen, keine Änderung am Inventar/Selektoren. Kein Produktcode geändert, kein Windows-Gegenlauf verfügbar. Zuerst nur Release UnicodeMasks und Debug UnicodeDirectoryMerge nach A11; W-Add und restliche ZIP-Session separat, kein Setup/Release-GO.

## Vorlage für zukünftige Einträge

Datum, Auftrag, betroffene AUD-/Gap-IDs, Ausgangs-/Test-SHA, Befund/Ursache, Entscheidung, betroffene Dateien, reale Tests (Befehl, Umgebung, Ergebnis/Exit, Log/Hash), Restrisiken und nächster Schritt. Offene Abnahme nicht aus statischer Prüfung schließen; Verweise statt Kopien in anderen Dokumenten. A12 bei jedem Pflegevorgang anwenden.
