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

**13.12.2026 – UP-02, AUD-ARCH-0001: Archiv-SDK-Regressionsabdeckung.** Ausgangs-SHA `2f14adfbc2302a93a199b7f8e5649f19073f78a6`, Testquell-Blob `251a8a8d559602552e63fb3bce4ae905f524558a`, Produktquellen identisch zum Ausgangsstand. In `tools/tests/plugin_unicode_sdk.cpp` bestehende Positiv-/Negativprobe und Layoutprüfungen um Panel V3, Create V1 und Delete V1 ergänzt. Für jede Tabelle gültige Funktion sowie fehlende, abgelehnte, inkompatible und unvollständige Antworten geprüft, inklusive gelöschter Ausgabe nach jedem Fehler. Bestehende Viewer-/Archiv-/ZIP64-Assertions erhalten. `cmd.exe /d /c .Build\tests\sdk-up02-0ec905fc1d4c4fa88be4fff93719076b\compile-plugin_unicode_sdk-x64.cmd` und entsprechend `compile-plugin_unicode_sdk-Win32.cmd`: je PASS, Exit 0, Windows 10.0.26300.0, VS 2026 v143 MSVC 14.44, `/W4 /WX /std:c++17 /EHsc /utf-8`. Lognamen `plugin_unicode_sdk-x64.log` und `plugin_unicode_sdk-Win32.log`, gleicher SHA-256 `59c4d10b18d1b48b0f105db3f0bbb42410ed644d5efa264b49f0426d51c4d9cc`. `pwsh -NoProfile -File .\tools\release\tests\Test-TestRegistry.ps1`: PASS, Exit 0, 169 Quellen. Bestehender automatischer Nicht-GUI-Fall in `tools/Manage-Salamander.ps1`, Registry-Begründung aktualisiert, keine Session-Selektion erforderlich. Keine Produktkorrektur, keine neue GUI-/Binärabnahme. A12-Rotation des bereits bytegleich archivierten Paketauftrags, vollständiger Originalanker und Nachweis erhalten. `Test-DevelopmentContinuity.ps1` und `Test-TestGapTracker.ps1` nach Rotation mit pwsh jeweils PASS, Exit 0. Nächster unabhängiger Bestandsgegenlauf: `manage.cmd --test-plugin-exports` für die vorhandenen x64-Varianten. Alt-/Neu-Host-/SPL-Kombinationen, fachliche Ablehnung und vollständiger UTF-16-Roundtrip bleiben offen.

<a id="nachweis-2026-12-13-up-02-pe-exports"></a>

**13.12.2026 – UP-02, AUD-ARCH-0001: tatsächliche W-Exporttabellen.** Basis `86979f9477ed27fc5b8de5098b4bdb950c6f16bc`, Windows 10.0.26300.0, PowerShell 7.7.0 x64, VS 2026 dumpbin. Der alte Scanner prüfte W-Exports nur für Renamer. Gemeinsames Soll für ZIP, 7z, PictView und Renamer im Exportparser. `pwsh -NoProfile -File .\tools\release\tests\Test-PluginBinary-Contract.ps1 -BuildDirectory .\.Build\salamander\Debug_x64 -VisualStudioRoot <VS-2026-Root>` und entsprechend Release_x64: jeweils 33/33 PE-Tabellen mit den beiden Basisexports und je zehn zusätzliche W-Exports PASS, Exit 0. Logs `Debug_x64.log`, `Release_x64.log` unter `.Build/tests/up02-exports-9c2b7d17ef264cc19a7bd5d43e94e3b8`, SHA-256 jeweils `9cf3f70c200570c8681b60db3a7db3e78321477c6c739b44662d8fea09868824`. Negativbaum `.Build/tests/up02-pe-negative-0ede6e17b92e43f099147fea2d61506a`: kopierte x64-Checksum-SPL im 7zip-Slot erfüllt COFF und Basisexports der alten Prüfung. Neuer Scanner lehnt den fehlenden W-Listing-Export spezifisch ab, Kind-Exit 1 erwartet. Je `pwsh -NoProfile -File` für `Test-PluginExport-Parser.ps1` und `Test-TestRegistry.ps1` PASS, Exit 0; beide Runner-Zuordnungen kontrolliert. Vorhandene x64-Binärbäume ohne lokalen Buildrecord, kein neuer Produktbuild/Plugin-Load. Positive Mischmatrix braucht nachweislich alte Host-/SPL-Fixtures und einen separaten Dispatchtest. Viewer-Dispatch im Host bleibt unter WIC-07 dokumentiert, W-Archivrestparität unter UP-03. Vollständiger UTF-16-Plugin-FS-Vertrag bleibt offen.

<a id="nachweis-2026-12-13-up-02-pe-quellvertrag"></a>

**13.12.2026 – UP-02, AUD-ARCH-0001: PE-Quellvertrag RED→GREEN.** `pwsh -NoProfile -File .\tools\release\tests\Test-GuiDriver-Contract.ps1` auf Basis `a876859ad3974a3d126c23d12726e5d572b507ca` mit vorbereitetem UP-03-Teststand: Exit 1, Zeile 1241. Die zuvor zentralisierten Basisexport-Namen fehlten im von diesem Vertrag gelesenen PE-Skript, das die nicht ausführende Basisprüfung direkt nachweist. Beide Namen im PE-Gate direkt deklariert, providerspezifische W-Namen weiterhin gemeinsam. Unveränderter Einzelbefehl danach zuerst PASS, Exit 0, ohne GUI-Host. Anschließend Offline-Parser sowie PE-Gate Debug/Release x64 je 33/33 und derselbe Negativbaum (erwarteter Kind-Exit 1) PASS wie im vorherigen Nachweis. Windows 10.0.26300.0, PowerShell 7.7.0 x64. Keine Änderung des Produktcodes oder der fachlichen Assertions. Nächster UP-03-Gegenlauf: `manage.cmd --debug --test-gui-zip-unicode-create-long-target` mit interaktivem Testdesktop, nach Verifikation der Runner-Pläne.

<a id="nachweis-2026-12-13-up-03-zip-create-langziel"></a>

**13.12.2026 – UP-03, AUD-PLUGIN-ZIP-0001: W-Create mit langem physischem Ziel.** Testbasis `409cfc2e15d05bbba76ebf4b3edc99aad589e7b1` plus Treiberblob `8b562339f38cb185558f81ca7115532132870ceb` und Fixturehelper `10b8205960e03d11ce661c20f87818e98e538a7d`. Windows 10.0.26300.0, PowerShell 7.7.0 x64, erhöhter interaktiver Testdesktop, eigenes Prozess-TEMP, 7-Zip 26.06. `manage.cmd --debug --test-gui-zip-unicode-create-long-target` und gleich mit `--release`: je PASS, Exit 0, genau ein Fall, Logs `manage-20261213-191559-235-8accf8.log` (SHA-256 `8db4a336d2124481d0106ae76252bae59c421a6c10555314536738464fd55eae`) und `manage-20261213-191711-771-7de4f9.log` (SHA-256 `f33eea596a8f86952c66850649e2de7ca55bbef4e5a3fb5da4004708057deec4`). `pwsh -Sta -NoProfile -File .\manage-gui-session.ps1 --debug --release --test-gui-zip-unicode-create-long-target`: 2 PASS, 0 FAIL/BLOCKED, zwei Starts, Exit 0, `gui-session-20261213-191642-e2decc64/results.json`, SHA-256 `647b7d5ffe603608fc9ec91d9ef6647807752af66f4edea59e92bb0ee2f59140`. Je Zielpfad 447 UTF-16-Einheiten, verifizierte Pack- und Optionsdialoge, geladenes erwartetes SPL, richtiger UTF-16-Member, 7-Zip Test/Extraktion, exakte Quell-, Ergebnis- und Kontrollhashes, nur ein Objekteintrag im Ziel. Session-Kurzpfad `--release --test-gui-zip-unicode-create` 1/1 PASS, Exit 0, 149 UTF-16-Einheiten, `gui-session-20261213-191748-b82b08e4/results.json`. Fenster-/Clipboard-Cleanup PASS; regulärer Manager kopierte anschließend wie vorgesehen das Transkript. Session `--check`, `--list` je Variante, Registry, unveränderter GUI-Quellvertrag und Diffprüfung GREEN. Kein Produktcodewechsel/Neubuild, lokale Binärquell-SHA nicht separat zugeordnet. Session-EXE-Hashes im JSON, SPL-SHA-256 Debug `465da59f872a14f89771c968f46645f7df1c0a4bd9b98b739703bedc0fd40867`, Release `3134ef51d576d6e909ab5ada2406ec9794add36986420fa9f7fbea5502975b7f`. Nächster Teilauftrag: isolierter Quell-Langpfadfall unter demselben W-Create-Vertrag. W-Add/Replace, Verzeichnisse, Mehrfachauswahl und weitere Provider offen.

## Vorlage für zukünftige Einträge

Datum, Auftrag, betroffene AUD-/Gap-IDs, Ausgangs-/Test-SHA, Befund/Ursache, Entscheidung, betroffene Dateien, reale Tests (Befehl, Umgebung, Ergebnis/Exit, Log/Hash), Restrisiken und nächster Schritt. Offene Abnahme nicht aus statischer Prüfung schließen; Verweise statt Kopien in anderen Dokumenten. A12 bei jedem Pflegevorgang anwenden.
