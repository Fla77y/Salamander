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

**12.12.2026 – Volltestauftrag und gezielte Korrekturen (UP-03/06, FIND-02, BUILD-01, MGMT-03, QA-03, AUD-PLUGIN-ZIP-0001).** Nach Zustimmung Fast-forward 79fad449 auf GitHub- und Transkript-SHA `24700ea0330e4eba43ac9b872e8dbe27db2ee706`. Nutzertranskript 38428 Bytes, SHA-256 `5c7130bb9bb13cde484c6a2901d7f93ddb50d128b4180e204b1ba0d98be80de3`, ZIP-UnicodeCreate Debug x64 1/1 GREEN mit Delta-Build (69 s bis Teststart), exakter UTF-16-Archivname, unabhängige 7z-Extraktion und SHA-256, unveränderte Quell- und Kontrolldatei. Log `manage-20261212-211501-355-85dc90.log`, kein separat ausgegebener numerischer Exit.

- **Papierkorb RED→GREEN.** `--test` auf sauberem HEAD: 45 von 104 Planplätzen abgeschlossen, Fall 46 `win32_unicode_recycle` FAIL, Exit 1, `manage-20261212-212804-698-c49307.log`. Win32 liefert für die Quelle einen 8.3-Namen. Dessen Auflösung per GetLongPathNameW scheitert mit Fehler 2. `win32_unicode_recycle.h` erkennt zusätzlich die exakt von Windows für diese Quelle ermittelte 8.3-Schreibweise. Der unveränderte native Test besteht unter MSVC 14.44 x64 und Win32 mit /W4 /WX, jeweils Exit 0. Kein echter Löschvorgang in der Nativprobe.
- **GUI-Start RED→GREEN im Manager Release.** Normaler TEMP-Pfad erzeugte in dieser Umgebung beim Start einen Pfaddialog. Mit eigenem Workspace-TEMP war das Hauptfenster sichtbar und aktiv, der alte Prozess-Idle-Aufruf brach trotzdem mit „does not have a graphical interface“ ab. RED mit gleicher TEMP-Isolation `manage-20261212-213303-374-3dca36.log`, Exit 1. Der gemeinsame Treiber prüft das verifizierte Hauptfenster direkt per begrenztem WM_NULL, Dialogprüfung und Titel vor jeder Eingabe. Isolierte Registry-Fertigprüfung und Fensterdiagnose bleiben erhalten. Quellverträge und Session-Adapterpin angepasst. Release-UnicodeCreate mit unveränderten fachlichen Assertions GREEN, Exit 0, `manage-20261212-213610-087-5fd56e.log`. Session Release sowie Manager Debug und Release-Papierkorb erreichen verifizierte Startbereitschaft, scheitern dann an fehlender Vordergrundaktivierung, jeweils Exit 1 ohne Tastatureingabe (`gui-session-20261212-213651-7735d61d/results.json`, `manage-20261212-213833-135-5481ac.log`, `manage-20261212-213851-465-3de91d.log`).
- **Build und Volltest.** VS 2026 18.12/Windows 11 Build 26300. Produktlösung mit Korrektur Debug/Release x64 Delta PASS. Der Win32-SFX-Schritt von `--build-delta` scheitert am mitgelieferten MASM-Target mit MSB4175 und fehlendem Recht, auch mit x64-MSBuild im gezielten Gegenlauf (`manage-20261212-212251-470-7d0a2d.log`). `--test-all` Exit 1 vor Planerstellung. Genehmigte NTFS-/FAT32-Voraussetzungen PASS. EFS scheitert an der isolierten Datei mit HRESULT 0x8007013D, cipher.exe mit 0xC0000005. Der Volltest hat aus diesem Lauf keine Fallresultate (`manage-20261212-212617-808-8131e3.log`). Alle Gates und fachlichen Assertions bleiben verbindlich.
- **ADS RED→GREEN.** Der zweite Standardlauf erreichte 53 von 104 Planplätzen. Fall 54 `unicode_tree_named_streams` FAIL, Exit 1, `manage-20261212-213934-536-a4b09d.log`. Der unveränderte Test scheiterte auch mit eigenem NTFS-TEMP. Die Diagnose isolierte Win32 183 beim ersten `BackupWrite`-Header für einen noch nicht vorhandenen leeren ADS. `win32_named_streams.h` öffnet den benannten Stream relativ zum gehaltenen Stagingverzeichnis mit `FILE_OPEN_IF` und schreibt ausschließlich bei `FILE_CREATED`. Die Negativprobe stellt sicher, dass ein vorhandener Stream weder als beschreibbarer Handle zurückgegeben noch verändert wird. Unveränderte fachliche Assertions und neue Kollisionsprobe GREEN unter MSVC x64 und Win32, jeweils Exit 0. Vollständige F5-GUI- und SMB-Matrix offen.
- **Weitere Gegenläufe.** `--test-pictview` x64 und Win32 GREEN (22 ausführbare native Fälle, Exit 0, `manage-20261212-214140-970-dc8344.log`). Die separat gebauten Viewer- und Callback-Fensterprüfungen liefen in beiden Architekturen mit Exit 0. Session-`--check` und exakter Release-`--list`-Plan GREEN. Die Standardregression nach dem ADS-Fix ist separat zu protokollieren.
- **Evidenzgrenzen.** Integrierter GREEN und Setup bleiben offen. Zwei ältere ZIP-Einträge unter A12 auf bereits bytegleich enthaltene Archivabsätze rotiert, Anker bleiben erreichbar. Der Nutzer bestätigte, dass keine geeignete vorhandene EFS-Fixture verfügbar ist. Release NO-GO.

<a id="nachweis-2026-12-12-test-all-fortsetzung"></a>

**12.12.2026 – Rotierter Standardnachweis.** 90/14/0 kumulativ auf 542c0030, später Nutzervolltest 595/1/0. [Unveränderter Originaleintrag](archiv/2026-12-13-fd3fd70a/Entwicklungsjournal.md#nachweis-2026-12-12-test-all-fortsetzung).

<a id="nachweis-2026-12-12-volltest-595"></a>

**12.12.2026 – Nutzervolltest (UP-03/04, MGMT-03, QA-03).** Sauberer HEAD `65b04e333db3837b9ebcb06db9b395906daf6140`, `manage.cmd --test-all`, PowerShell 7.7.0/Windows 10.0.26300, alle fünf Environment-Voraussetzungen einschließlich EFS erfüllt. 595 PASS / 1 FAIL / 0 SKIP von 596, 58:25.407; `manage-20261212-223542-215-bac7e9.log` und gleichnamiger `.results.json`-Bericht. Nutzertranskript SHA-256 `a15a8d9f40e9ea0eb7ff8b1c1b26825c6a0007d6c7e9866934c0b729a9d84834`. Standard 103/104, sämtliche GUI-Fälle GREEN, 1192 Fokus-Snapshots konstant 1/0 (keine Kausalitätsaussage). Einziger RED: Fall 83 `archive_mutation_ads.cpp`, `unexpected publication result`, Kind-Exit 1; Test prüft Kollision, exakte Streams und Archividentitäten. Keine Ursache belegt. Opt-in-Diagnose im Produktcode für ADS-Erhalt und NT-Streamöffnung, kein Test oder fachliches Verhalten geändert. A11: vorhandene `.Build/tests/compile-archive_mutation_ads.cmd` mit temporärem `CL=/DSALAMANDER_MUTATION_DACL_DIAGNOSTICS` isoliert aufrufen, vollständige Ausgabe sichern; kein eigener Windows-Lauf. Sechs separate Gates offen, Release NO-GO.

<a id="nachweis-2026-12-13-archiv-ads-sharing"></a>

**13.12.2026 – Archiv-ADS RED und Sharing-Korrektur (UP-03/04, MGMT-03, AUD-PLUGIN-7Z-0002).** Nutzer-Pull auf `fd3fd70a4bbfd885f0c145554932a960d8f9a3d2`; gezielter MSVC-x64-Gegenlauf `cmd.exe /d /c .Build\\tests\\compile-archive_mutation_ads.cmd` mit `CL=/DSALAMANDER_MUTATION_DACL_DIAGNOSTICS`: Exit 1. In Kollisions- und Ersatzfall NTSTATUS C0000043, Win32 32 bei NtCreateFile/ADS-Erhalt, vor Security-Kopie oder Rename; audit privilege 1314 erwarteter Fallback, beide Basis-Opens 0. Staging hält DELETE bei Share 0; NTFS verlangt in diesem Fall FILE_SHARE_DELETE auch am ADS-Handle ([MS-FSA](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-fsa/82b364ce-6d7b-422f-8d88-4db32eea809a)). Produktkorrektur in win32_named_streams.h und mutation_streams.h: ausschließlich Archivaufruf erlaubt Delete-Sharing am kurzlebigen ADS, kein Read/Write-Sharing, kein zusätzlicher DELETE-Zugriff, Basis-Handles und rekursive Route unverändert; FILE_CREATED-Pflicht, Inventar-, Kollisions-/Recovery-Verträge unverändert. Tests unverändert. Statisch geprüft, kein eigener Windows-Build. A11: identischen Einzelbefehl nach Pull zuerst wiederholen, nach GREEN verwandte ADS-Regressionen; danach Volltest. Release NO-GO.

<a id="nachweis-2026-12-13-archiv-ads-green"></a>

**13.12.2026 – Archiv-ADS GREEN (UP-03/04, MGMT-03, QA-03, AUD-PLUGIN-7Z-0002).** Nutzer-Pull auf `41881555ff1d754916c827eec438af85fbca4e2f`, unveränderter MSVC-x64-Einzeltest mit temporärem `CL=/DSALAMANDER_MUTATION_DACL_DIAGNOSTICS`, `cmd.exe /d /c .Build\\tests\\compile-archive_mutation_ads.cmd`: PASS, Exit 0. Sechs NT-Opens Status 0/Information 2 (FILE_CREATED), zweimal ADS-Erhalt 0; erwartete Kollision Replace 183, regulärer Ersatz 0. Exakte Unicode-/Binär-/Leerstreams, Identitäts- und Kollisionsschutz laut unverändertem Test GREEN. Audit-Privileg 1314 mit erfolgreichem Fallback, kein privilegierter SACL-Nachweis. Kumulativ 595/596 auf 65b04e33 + Einzelfall auf 41881555 = 596/596, kein integrierter GREEN. A11: Gezielt `unicode_tree_named_streams`, `unicode_tree_file_compression`, `archive_mutation_original`, `archive_mutation_rollback`, `archive_mutation_file_metadata` mit vorhandenen `.Build/tests/compile-<Name>.cmd` neu bauen/ausführen; bei GREEN `manage.cmd --test-all`. Sechs separate Gates offen, Release NO-GO. Nur Dokumentation fortgeschrieben; kein eigener Windows-Lauf.

<a id="nachweis-2026-12-13-ads-regression-green"></a>

**13.12.2026 – Verwandte ADS-/Archivregression GREEN (UP-03/04, MGMT-03, AUD-PLUGIN-7Z-0002).** Nutzer-Pull auf `35bd7e039811fd70a651cdcd0ef2bd1f971e7993`, MSVC x64, vorhandene `.Build/tests/compile-<Name>.cmd` nacheinander mit Abbruch bei Nichtnull-Exit: 5/5 PASS, 0 FAIL, 0 SKIP; `unicode_tree_named_streams`, `unicode_tree_file_compression`, `archive_mutation_original`, `archive_mutation_rollback`, `archive_mutation_file_metadata`. Transkript zeigt alle PASS und reguläre Rückkehr ohne Throw (keine separat ausgegebenen Einzel-Exitcodes). Budget, Pruning, Ignore ADS, bestehende Streams/Bäume, Kompression/Readonly, Quell- und Zielintegrität, Fremdzugriffsschutz, Originalidentität, vier Crash-Checkpoints und Datei-Metadaten erfolgreich. Kein weiterer Produkt-/Testumbau, kein eigener Windows-Lauf. A11: jetzt `manage.cmd --test-all`, vollständigen Ergebnisbericht sichern. Kumulativ 596/596; kein integrierter GREEN auf aktuellem Produktstand; sechs separate Gates offen, Release NO-GO.

<a id="nachweis-2026-12-13-volltest-596"></a>

**13.12.2026 – Integrierter Standardvolltest GREEN (UP-03/04, MGMT-03, QA-03, AUD-PLUGIN-7Z-0002).** Nutzertranskript `manage.cmd --test-all`, sauberer Quellcheckout `dc1375ef369e850a40de2e680c42bbf0a2fa692b` (GitHub-HEAD vor Dokumentationspflege identisch), Windows 10.0.26300, PowerShell 7.7.0, 00:51:56–01:50:08 CET; Managerlaufzeit 00:58:11.458. Alle fünf angeforderten Environment-Voraussetzungen erfüllt; 596 PASS / 0 FAIL / 0 SKIP, reguläre Erfolgsmeldung (äußerer Exitcode nicht separat ausgewiesen). Registry 169 Quellen, Kontinuität und Gap-Tracker PASS; Archiv-ADS (83), verwandte fünf native Regressionen, registrierte Debug-/Release-x64-GUI-/Pluginfälle einschließlich ZIP-UnicodeCreate GREEN. 1192 FOCUS-REGISTRY-Zeilen konstant visible=1/focused=0; neun Clipboard-Navigations-Retry-Warnungen, zwei Sentinel-Retry-Warnungen, keine FAILs; keine kausale Aussage zur Isolation. Log `manage-20261213-005156-731-d009a7.log`; JSON `manage-20261213-005156-731-d009a7.results.json` laut Transkript erzeugt, nicht separat eingesehen. Kein neuer Full-Build-/Setup- oder privilegierter Nachweis, kein eigener Windows-Lauf, keine Produkt-/Teständerung. Sechs separate Gates und CI offen; Release NO-GO. Nächster Pflichtnachweis: `manage.cmd --test-privileged` mit geeigneter erhöhter VS-2026-Sitzung, abweichender Owner-SID, SeSecurityPrivilege und persistenten ACLs. Weitere reguläre Clipboard-Beobachtung statt isolierter Serien gemäß Nutzerentscheidung.

<a id="nachweis-2026-12-13-privileged-green"></a>

**13.12.2026 – Privilegiertes Archiv-Gate GREEN (UP-03, MGMT-03, QA-03, AUD-PLUGIN-7Z-0002).** Nutzertranskript `manage.cmd --test-privileged`, sauberer Quellcheckout `4bf20e3771a070712107d6f98de01a35068909b4`, GitHub-HEAD vor Pflege identisch. Git-Vergleich zu Standardvolltest dc1375ef: ausschließlich acht Markdown-Dokumente geändert; Produkt-, Build- und Testquellen identisch. Windows 10.0.26300, PowerShell 7.7.0, 13:38:28–13:38:38 CET; 3 PASS / 0 FAIL / 0 SKIP, Managerlaufzeit 9.364 s, reguläre Erfolgsmeldung (äußerer Exitcode nicht separat ausgewiesen). Native Voraussetzungen GREEN; Owner/Group jeweils Collision/Replacement direkt und im Kindtoken ohne SeSecurityPrivilege GREEN, übrige Privilegzeilen unverändert; tatsächliche Audit-SACL Collision/Replacement GREEN. Sechs FOCUS-REGISTRY-Snapshots konstant 1/0, Host-PID 0. Log `manage-20261213-133828-745-84d57a.log`, gleichnamiger `.results.json` laut Transkript erzeugt, nicht separat eingesehen; Nutzertranskript SHA-256 `b30ed414dc54e71b98beba9ecb266767483ab4b47b81bb0f193fab5b15c06cfe`. Standard 596/596 plus separates Gate 3/3 auf produktgleichem Stand; kein Nachweis von Audit-ACE-Erhalt ohne zugewiesenes Privileg oder vollständiger Archiv-/GUI-Parität. Keine Produkt-/Teständerung, kein eigener Windows-Lauf. Fünf weitere separate Gate-Kategorien und CI/Full-Build/Setup offen; Release NO-GO. Nächster gezielter Gegenlauf gemäß Übergabe: `pwsh -Sta -NoProfile -File .\\manage-gui-session.ps1 --release --test-gui-zip-unicode-create` auf exklusivem interaktivem, nicht erhöhtem Desktop; keine pauschale Wiederholung der grünen Standard-/Privilegienläufe.

<a id="nachweis-2026-12-13-zip-session-green"></a>

**13.12.2026 – ZIP-UnicodeCreate Session GREEN (UP-03, MGMT-03, QA-03, AUD-PLUGIN-ZIP-0001).** Nutzer-Pull 4bf20e37→`2f398fd4bf900010de7a45b5216629e4addb9fce` (GitHub-HEAD identisch, Dokumentationsdiff); `pwsh -Sta -NoProfile -File .\\manage-gui-session.ps1 --release --test-gui-zip-unicode-create`, 18:15:54–18:16:01 CET, Release x64, nicht erhöht laut Treiber, ein Start, 1 PASS / 0 FAIL / 0 BLOCKED, Fall 7066 ms, Gesamtlaufzeit 8.533 s. Verifiziertes HWND, erwarteter Titel, WM_NULL und beide Panelpfade; exakte ZIP-SPL geladen, genau ein Unicode-Zentralverzeichnismember ohne Alias/Duplikat; unabhängige 7-Zip-Test-/Extraktionsprüfung und SHA-256 GREEN, Quelle/Kontrollobjekt unverändert. Clipboard-Snapshot restauriert, STA beendet, fünf FOCUS-REGISTRY-Snapshots konstant 1/0, keine Retry-Warnung. Bericht `gui-session-20261213-181554-78717deb/results.json` laut Ausgabe, nicht separat eingesehen; numerischer Exit, sauberer Working Tree und Binärquell-SHA nicht separat ausgewiesen. Historischer Session-RED wegen Fensteraktivierung damit im aktuellen Gegenlauf nicht reproduziert, keine kausale Ursachenfeststellung oder allgemeine Isolationsfreigabe. Kein neuer Produkt-/Testumbau, kein eigener Windows-Lauf. Nächster Schritt: nicht erhöhte VS-2026-Entwicklersitzung, `manage.cmd --build-delta` für regulären Win32-SFX-Gegenlauf einschließlich Buildprovenienz; kein erneuter Standardvolltest allein wegen Dokumentation. W-Create-Restparität und W-Add/Replace offen, Release NO-GO.

<a id="nachweis-2026-12-13-delta-sfx-green"></a>

**13.12.2026 – Delta-Build/Win32-SFX GREEN (BUILD-01/02, MGMT-01, PKG-01, AUD-PKG-0002/0003).** Nutzertranskript `manage.cmd --build-delta`, sauberer Quellcheckout `ea75b8699c8ae2b593b7db4f3370b45abcc89e94`, GitHub-HEAD identisch, Windows 10.0.26300, PowerShell 7.7.0, MSBuild 18.12.3, 18:17:56–18:18:39 CET, 43.026 s, reguläre Erfolgsmeldung (numerischer Exit und Token-Elevation nicht separat ausgewiesen). Debug/Release x64 Delta GREEN; Win32-SFX 24 erfolgreiche MSBuild-Projektaufrufe (Maker, Converter, 2 Stubvarianten × 11 Sprachen), alle elf Version-5-Pakete neu geschrieben und Payload in beiden Hostvarianten PASS; MSB4175 nicht reproduziert, keine kausale Ursachenfeststellung. UnRAR 7.2.7 Quellhash, x64-DLL und gepinnte Lizenz PASS, identische DLL-SHA-256 `0829B558ECC535325167908962517781165EBE54A4AF4C8DC7E7826C0973F9DA` in beiden Varianten. Produktversion/SDK-Prüfung und drei PictView-Exporte je Variante PASS; zwei Transkriptmeldungen „The pipeline has been stopped“ im Exportprüfungsabschnitt, Quellprüfung zeigt Select-Object -First 1 bei dumpbin-Suche (plausible Erklärung, nicht separat reproduziert), kein Abbruch der Buildkette. 32 HTML-Help-Projekte verarbeitet, 31 wiederverwendet, pak.hhp neu verarbeitet. Erwartete Warnung: kein wiederverwendbarer Paket-Buildrecord bei Delta. Log `manage-20261213-181756-174-bf542f.log`; Nutzertranskript 30597 Bytes, SHA-256 `3de396496feb0d6fbc21868cda8e9a0083903d7a1a522077a5c80d7fda101019`. Keine Produkt-/Teständerung, kein eigener Windows-Lauf, kein Full-Rebuild/Clean-/Vierfach-/Setup- oder SFX-Funktionsnachweis. Nächster Schritt `manage.cmd --build --setup` auf sauberem Checkout in nicht erhöhter VS-2026-Entwicklersitzung, regulärer Full-Rebuild mit Buildrecord und realer Paketphase, kein destruktiver Clean-Aufruf; finale Regression auf den freizugebenden Binärartefakten separat. Release NO-GO.

<a id="nachweis-2026-12-13-full-build-setup-green"></a>

**13.12.2026 – Full-Rebuild und Setup GREEN (BUILD-01/02, MGMT-01, PKG-01/02, AUD-PKG-0002/0003).** Nutzertranskript `manage.cmd --build --setup`, sauberer Quellcheckout `218bec2ec1a39e85b57798ee25d803aa610fdb49`, GitHub-HEAD vor Pflege identisch; Git-Vergleich zu dc1375ef: ausschließlich 16 Markdown-Dateien, keine Produkt-/Build-/Testquelländerung. Windows 10.0.26300, PowerShell 7.7.0, MSBuild 18.12.3, 18:21:07–18:25:54 CET, 00:04:46.481, reguläre Erfolgsmeldung (numerischer Exit/Elevation nicht separat ausgewiesen). Debug/Release x64 Rebuild, Win32-SFX Maker/Converter und 22 Stubs/elf Sprachpakete, UnRAR 7.2.7 Quellhash und Lizenz, drei PictView-Exporte je Variante, 32 HTML-Help-Projekte GREEN. Zwei Transcript-Meldungen „The pipeline has been stopped“ im Exportabschnitt ohne Abbruch; bekannte plausible Select-Object-Erklärung aus Delta-Nachweis, nicht separat reproduziert. Full-Buildrecord und SkipBuild 242 Payload-Hashes GREEN; je Variante 33 SPLs/40 Sidecars, fünf Pflichtmodule, Debug 64 PE/411 Payload-Dateien, Release 53 PE/280 Payload-Dateien, Release-Positivliste und Ursprungshashes, extrahierte 281 Dateien inkl. Manifest und 280 interne SHA-256-Prüfungen GREEN. Beide 7z-Integritätstests und Inno-Setup-Kompilierungen GREEN. Vier Artefakte (Debug Setup 38081050 B, Debug 7z 32846345 B, Release Setup 8136640 B, Release 7z 6109962 B); `package-artifact-provenance.json` laut Ausgabe mit verifiziertem Build geschrieben, JSON/äußere Hashmanifestdateien nicht separat eingesehen. Log `manage-20261213-182107-973-ad6641.log`, 195684 Bytes, SHA-256 `81b705cfc77882e36601c3dd7c9078cd89d6b3d3f74a8e6468bc89bd8385d8eb`. Kein eigener Windows-Lauf, keine Produkt-/Teständerung. Standard 596/596 und privilegiertes Gate 3/3 auf produktgleichem Stand bleiben belegt; keine Regression auf neu erzeugten finalen Binärdateien, kein Clean-/Vierfachbuild, keine Installation/Deinstallation, keine öffentliche Attestierung oder finale CI (keine Push-Runs für Test-SHA gefunden). Fünf separate Gate-Kategorien weiterhin nicht vollständig belegt; Release NO-GO. Nächster Teilnachweis: `pwsh -NoProfile -File .\tools\release\tests\Test-ReleaseChecksumManifest.ps1 -DistributionDirectory .\.Build\dist` und `package-artifact-provenance.json` sichern; danach Installer-Smoke nur in einem disponiblen Testkonto/CI, finale Regression und Clean-/Vierfachmatrix separat.

<a id="nachweis-2026-12-13-artifact-provenance-green"></a>

**13.12.2026 – Lokaler Release-Hash-/Provenienznachweis GREEN (BUILD-02, PKG-01/02/04, AUD-PKG-0002/0003).** Nutzer-Pull 218bec2ec→`35aa99fb94afc3ade9501310fd28606d6d3b7b0b`, GitHub-HEAD vor Pflege identisch; Git-Vergleich ausschließlich zehn Markdown-Dateien. `pwsh -NoProfile -File .\tools\release\tests\Test-ReleaseChecksumManifest.ps1 -DistributionDirectory .\.Build\dist`: PASS, beide echten Release-Dateien passen zum lokalen Release-only-SHA256-Manifest; anschließender Get-Content und reguläre Prompt-Rückkehr ohne Throw (numerischer Exit nicht separat ausgegeben). Vollständig ausgegebenes `package-artifact-provenance.json` zusätzlich maschinell geparst: Schema 1, Build-/Packaging-Revision beide `218bec2ec1a39e85b57798ee25d803aa610fdb49`, PackagingSourceClean=True, BuildVerified=True, Mode=Rebuild, SkipBuild=True, SkipInstaller=False; 242 syntaktisch gültige, pfadeindeutige Payload-Hashes (121 je Variante, 33 SPLs je Variante), vier gültige erwartete Artefakt-Hashes. SHA-256 laut Provenienz: Debug-Setup 01636d7a6db5b08e224ac773740fd1012aba22e7c2b85a6e7c9ea4dc2d9d25ee; Debug-7z 2596db27b76856fa62f7c21e083031d421557eb429cf3808b72a1017dcf9b8c3; Release-Setup c8470d33844a43a14723b20f3224fa7ebd868b617c3338cd750c32950133fb92; Release-7z 59a4eb73ea413696ef717e1283892461cd08eed76b7d18579aa71c95eaf68ae8. Produktive Publikation prüft dieselbe Hashliste vor Veröffentlichung (Package-Helpers.ps1/Update-Build-Test-Package.ps1); kein unabhängiger Zugriff auf Binärdateien im Chat, keine erneute direkte Prüfung der 242 Payload- oder beiden Debug-Artefaktbytes, keine separat eingesehene Manifestdatei/öffentliche Attestierung. Nutzertranskript 29258 Bytes, SHA-256 332aaed42335f61ce3107e6025788d471c6ac8a635076c6f29c67b7eb72877df. Kein eigener Windows-Lauf, keine Produkt-/Teständerung. Nächster Teilnachweis: Installer-Smoke `tools/release/tests/Test-ReleaseInstaller.ps1 -InstallerPath <Release-Setup> -PortableDirectory <entpacktes Release-7z> -VerifyStartMenuShortcut` nur in disponibler Windows-Testumgebung ohne bestehende Release-Installation/Shortcut; kein erneuter Build. Clean-VM-Versuche bleiben gemäß Nutzerentscheidung zurückgestellt, finale Regression und Clean-/Vierfachmatrix separat. Release NO-GO.

## Vorlage für zukünftige Einträge

Datum, Auftrag, betroffene AUD-/Gap-IDs, Ausgangs-/Test-SHA, Befund/Ursache, Entscheidung, betroffene Dateien, reale Tests (Befehl, Umgebung, Ergebnis/Exit, Log/Hash), Restrisiken und nächster Schritt. Offene Abnahme nicht aus statischer Prüfung schließen; Verweise statt Kopien in anderen Dokumenten. A12 bei jedem Pflegevorgang anwenden.
