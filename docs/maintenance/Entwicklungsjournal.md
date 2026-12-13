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

**13.12.2026 – UP-03, AUD-PLUGIN-ZIP-0001: W-Create mit langem physischem Ziel.** Testbasis `409cfc2e15d05bbba76ebf4b3edc99aad589e7b1` plus Treiberblob `8b562339f38cb185558f81ca7115532132870ceb` und Fixturehelper `10b8205960e03d11ce661c20f87818e98e538a7d`. Windows 10.0.26300.0, PowerShell 7.7.0 x64, erhöhter interaktiver Testdesktop, eigenes Prozess-TEMP, 7-Zip 26.06. `manage.cmd --debug --test-gui-zip-unicode-create-long-target` und gleich mit `--release`: je PASS, Exit 0, genau ein Fall, Logs `manage-20261213-191559-235-8accf8.log` (SHA-256 `8db4a336d2124481d0106ae76252bae59c421a6c10555314536738464fd55eae`) und `manage-20261213-191711-771-7de4f9.log` (SHA-256 `f33eea596a8f86952c66850649e2de7ca55bbef4e5a3fb5da4004708057deec4`). `pwsh -Sta -NoProfile -File .\manage-gui-session.ps1 --debug --release --test-gui-zip-unicode-create-long-target`: 2 PASS, 0 FAIL/BLOCKED, zwei Starts, Exit 0, `gui-session-20261213-191642-e2decc64/results.json`, SHA-256 `647b7d5ffe603608fc9ec91d9ef6647807752af66f4edea59e92bb0ee2f59140`. Je Zielpfad 447 UTF-16-Einheiten, verifizierte Pack- und Optionsdialoge, geladenes erwartetes SPL, richtiger UTF-16-Member, 7-Zip Test/Extraktion, exakte Quell-, Ergebnis- und Kontrollhashes, nur ein Objekteintrag im Ziel. Session-Kurzpfad `--release --test-gui-zip-unicode-create` 1/1 PASS, Exit 0, 149 UTF-16-Einheiten, `gui-session-20261213-191748-b82b08e4/results.json`. Fenster-/Clipboard-Cleanup PASS; regulärer Manager kopierte anschließend wie vorgesehen das Transkript. Session `--check`, `--list` je Variante, Registry, unveränderter GUI-Quellvertrag und Diffprüfung GREEN. Kein Produktcodewechsel/Neubuild, lokale Binärquell-SHA nicht separat zugeordnet. Session-EXE-Hashes im JSON, SPL-SHA-256 Debug `465da59f872a14f89771c968f46645f7df1c0a4bd9b98b739703bedc0fd40867`, Release `3134ef51d576d6e909ab5ada2406ec9794add36986420fa9f7fbea5502975b7f`. Nächster Teilauftrag: isolierter Quell-Langpfadfall unter demselben W-Create-Vertrag. W-Add/Replace, Verzeichnisse, Mehrfachauswahl und weitere Provider offen.

<a id="nachweis-2026-12-13-up-03-zip-create-langquelle"></a>

**13.12.2026 – UP-03, AUD-PLUGIN-ZIP-0001: W-Create mit langer physischer Quelle.** Basis `7b06467fd11f38c7d6c3d03549d1d49f90d2a178`, Treiberblob `64a63a17e476e1122e0a46cde628bb167d614108`, Fixturehelper `54cb2397a12e7cd790905b6e608acadce989c577`. Windows 10.0.26300.0, PowerShell 7.7.0 x64, erhöhter interaktiver Desktop mit eigenem Prozess-TEMP, 7-Zip 26.06. `manage.cmd --debug --test-gui-zip-unicode-create-long-source` und entsprechend `--release`: je 1 PASS, Exit 0. Logs `manage-20261213-192239-329-c6ea50.log` (SHA-256 `64efa6759fd8cc6e99be76fbf786e4190033a1d0d38c909dba79a4f55015aa78`) und `manage-20261213-192319-971-c5f291.log` (SHA-256 `6a27975037e0f59e1d1bfc12ab6cd37cb4973c52eda98803e24cd2cf84024981`). `pwsh -Sta -NoProfile -File .\manage-gui-session.ps1 --debug --release --test-gui-zip-unicode-create-long-source`: 2 PASS, 0 FAIL/BLOCKED, Exit 0, ein Host pro Variante, Bericht `gui-session-20261213-192331-d580c75e/results.json`, SHA-256 `810c525cd4ae20ab78d0a1a94fa4739db8f1e13244a6360a8408dceb99d00f51`. Exakte Panelnavigation über 422 UTF-16-Einheiten, Quelldatei 442 Einheiten, Archivziel 147 Einheiten. Unveränderte Originaldialog-/Namens-/SHA-256-/Quellassertions und 7-Zip-Extraktion GREEN. Verwandter Release-Session-Gegenlauf mit `--test-gui-zip-unicode-create --test-gui-zip-unicode-create-long-target`: 2/2 PASS, 1 Start, Exit 0, `gui-session-20261213-192412-ac28d1c4/results.json`. Session `--check`, beide Einzelfall-`--list`, Registry und unveränderter GUI-Quellvertrag GREEN. Gleiche lokale Binäridentitäten wie vorheriger Langzieltest, Produktquellen unverändert, kein Neubuild; Manager kopiert nach Clipboard-Restore den Lauftext. Nächster Teilauftrag: Abbruch im eigenen W-ZIP-Optionsdialog mit exakt unverändertem Ziel-/Quellinventar. Gleichzeitige lange Pfade, W-Add/Replace, Verzeichnisse und Mehrfachauswahl bleiben offen.

<a id="nachweis-2026-12-13-up-03-zip-create-abbruch"></a>

**13.12.2026 – UP-03, AUD-PLUGIN-ZIP-0001: W-Create-Abbruch im ZIP-Optionsdialog.** Basis `94a649d9432a122890bdc9e26ede04cc52f8fbf0`, Treiberblob `750c156af06a752f34f2945946b4bff6b7f683a8`, Fixturehelper `fedcf2983ecdd1b1d31e9c4498dbfe43767f743a`, Dialoghelper `0a133bb5aa997e5ff1f3c52daf582045852504c8`. Windows 10.0.26300.0, PowerShell 7.7.0 x64, erhöhter interaktiver Desktop, eigenes Prozess-TEMP, 7-Zip 26.06. `manage.cmd --debug --test-gui-zip-unicode-create-cancel` und entsprechend `--release`: je 1/1 PASS, Exit 0. Logs `manage-20261213-192756-070-648c27.log` (SHA-256 `7218fd9191da77ca3ad150bce7d793f68936aca88612c15beb84ac651e5ec838`) und `manage-20261213-192825-393-c90e8a.log` (SHA-256 `8062b5c0906c6486af1e90c603f52603a87fee94d3cbe91ef86511579db20d36`). `pwsh -Sta -NoProfile -File .\manage-gui-session.ps1 --debug --release --test-gui-zip-unicode-create-cancel --test-gui-zip-unicode-create`: 4 PASS, 0 FAIL/BLOCKED, Exit 0, ein Host pro Variante, Bericht `gui-session-20261213-192836-e4f0b86d/results.json`, SHA-256 `5175fb975ad06fa2d8ee9ec0945d3e993c34903c96453e1d7cf13bb6277cab8c`. Nach verifiziertem Optionsdialog am 442-Einheiten-Ziel Cancel über dessen IDCANCEL, Dialog geschlossen, korrektes SPL geladen, kein Ziel- oder Stagingobjekt, gleiches fokussiertes Quellobjekt und beide SHA-256-Werte unverändert. Normale Erstellung als Positivkontrolle GREEN. Session `--check`, beide Varianten `--list`, Registry und unveränderter GUI-Quellvertrag GREEN. Keine Änderung der Produktquellen oder Binäridentitäten, kein Neubuild; Clipboard-Restore PASS, Manager kopiert anschließend Lauftext. Im Session-Log eine beobachtete Clipboard-Navigationswarnung mit erfolgreichem Retry, keine Ursachenbehauptung. Offen: Zielkollision und Abbruch während des Schreibens, W-Mutations-/Mehrfachparität. Nächster Teilauftrag: isolierter Kollisionsfall im W-Create-Pfad mit tatsächlichem Schutz eines bestehenden Archivs.

## Vorlage für zukünftige Einträge

Datum, Auftrag, betroffene AUD-/Gap-IDs, Ausgangs-/Test-SHA, Befund/Ursache, Entscheidung, betroffene Dateien, reale Tests (Befehl, Umgebung, Ergebnis/Exit, Log/Hash), Restrisiken und nächster Schritt. Offene Abnahme nicht aus statischer Prüfung schließen; Verweise statt Kopien in anderen Dokumenten. A12 bei jedem Pflegevorgang anwenden.
