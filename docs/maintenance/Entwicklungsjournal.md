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

**09.12.2026 – PictView-Fokus RED→GREEN und Isolationsbefund (WIC-02/QA-03/AUD-TEST-PICTVIEW-0001).** Nutzertranskript 26378 Bytes/284 Zeilen, SHA-256 `d4978ff5249ac66a3b518465dcd062de69bd76478515136e535c214b6029be1d`; sauberer HEAD `7c88f5494c1fea4ae5f34ca0ceb4a6a917ee79f2`, vier Managerläufe 14/14 PASS, keine FAIL/SKIP gemeldet, 35,574 s Summe. Logs `manage-20261209-210346-812-b27251.log` (Release Plugin-Init 5,757 s), `manage-20261209-210353-012-cc2fe6.log` (Release F3 11,906 s), `manage-20261209-210405-356-b2812c.log` (Debug Plugin-Init 5,958 s), `manage-20261209-210411-739-d3e9d7.log` (Debug F3 11,953 s). Je 7 Hostläufe mit eigenem PID/HWND, controlId=1001/focusClass=Edit und genau einem gezielten Escape, dann F3-SPL/Viewer öffnen/schließen/Quellbytes PASS. Beide echten Plugin-Manager 33 SPL/UnRAR und Unicode-Quellbytes PASS; keine getrennten numerischen Exitcodes, alle vier Schleifenschritte erfolgreich. Keine neuen Buildhashes (vorhandene Rebuild-Binärdateien benutzt), kein integrierter GREEN. Statisch belegt: `src/mainwnd2.cpp:384–385,2057–2058,3686–3687,3870–3873` speichert/liest Command Line Focused und führt CM_EDITLINE beim Start aus; `mainwnd3.cpp:5585ff` erhält EditMode. Normale Hosts teilen persistente 5.2-Konfiguration (Manager PluginLoadSmokeOnly ebenfalls nicht isoliert). Mögliche Ursache des Ausgangsfokus, kein Nachweis einer konkreten früheren Test-Schreiboperation. Lesender Snapshot und vorhandene Vertrags-/Strukturprüfungen gemäß [Übergabe](Arbeitsstand-und-Uebergabe.md), anschließend kontrollierte Isolationsdiagnose statt ungezieltem Volltest. Keine produktive Registry verändern; kein neuer Test-/Produktcode, keine Gap-Schließung, keine Freigabe. A12: RED-Nachweis byteidentisch archiviert.

<a id="nachweis-2026-12-12-fokus-isolation"></a>

**12.12.2026 – Rotierter Nachweis:** Fokus-Isolationsbefund: konkrete Schreibursache nicht nachgewiesen; letzter regulärer Vorgänger Slot 130, sichere Diagnose nur im getrennten Profil. [Unveränderter Originaleintrag](archiv/2026-12-12-e72c9411/Entwicklungsjournal.md#nachweis-2026-12-12-fokus-isolation).

<a id="nachweis-2026-12-12-fokus-diagnose-blocked"></a>

**12.12.2026 – Rotierter Nachweis:** Kontrollierte Diagnose vor GUI-Start BLOCKIERT: definierter Ausgangszustand fehlte; kein neuer RED/GREEN. [Unveränderter Originaleintrag](archiv/2026-12-12-e72c9411/Entwicklungsjournal.md#nachweis-2026-12-12-fokus-diagnose-blocked).

<a id="nachweis-2026-12-12-fokus-snapshot-bestaetigt"></a>

**12.12.2026 – Rotierter Nachweis:** Lesender Snapshot 1/1 bestätigt, separates Profil nicht bestätigt; keine kausale Zuordnung. [Unveränderter Originaleintrag](archiv/2026-12-12-e72c9411/Entwicklungsjournal.md#nachweis-2026-12-12-fokus-snapshot-bestaetigt).

<a id="nachweis-2026-12-12-fokus-begleitlogging"></a>

**12.12.2026 – Rotierter Nachweis:** Nutzerentscheidung: Sonderdiagnose zurückgestellt; lesendes FOCUS-REGISTRY-Begleitlogging in beiden Runnern implementiert, spätere Laufzeitbeobachtung offen. [Unveränderter Originaleintrag](archiv/2026-12-12-e72c9411/Entwicklungsjournal.md#nachweis-2026-12-12-fokus-begleitlogging).

<a id="nachweis-2026-12-12-fokus-smoke-zip-abgleich"></a>

**12.12.2026 – Fokus-Smoke und Runner-Verträge GREEN; ZIP-Anschlussanalyse (QA-03/MGMT-03/UP-03/AUD-PLUGIN-ZIP-0001).** Nutzer-Pull `42e308ec..b250518a` erfolgreich. Lesender Smoke `FOCUS-REGISTRY` UTC 16:07:16.5064254Z, runnerPid 7948, visible=1 focused=1; Registry 163 Quellen PASS; Session --check PASS (synthetische FAIL/BLOCKED erwartet, Ausgabe/Exitcode, LF/CRLF, Adapter, 124 Renamer/25 7-Zip/4 ZIP, Variantenselektion). Keine separat ausgegebenen numerischen Exitcodes, keine echte GUI-Fallgrenzenbeobachtung. Sonderdiagnose bleibt zurückgestellt. Produktanalyse: ZIP `zip.def`/`main.cpp` nur W-Listing V1; Host `plugins1.cpp:3771ff` verlangt für W-Panelpfad Extraktionsfähigkeit und optionalen Panel-V2-Vertrag; ZIP-Host- und Mutationsfixtures sind ASCII. `list.cpp`, `main.cpp`, `zip.def` und direkte Listingprobe bytegleich zu a67c3589. W-Listing nicht erneut implementieren; W-Extraktion mit bestehendem SDK-Sink und anschließende Panelintegration als nächste Produktstufe. Vorher lediglich neuer Debug-Gegenlauf der vorhandenen erweiterten EOCD-/Präfix-Fixture (Standardmanager Release), Release-Logauszug aus vorhandenem Volltest; keine pauschale Wiederholung. Nur Dokumentation geändert, kein neuer Produkt-/Testcode, kein eigener Windows-/CI-Lauf, keine Gap-Schließung, Release NO-GO.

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

**12.12.2026 – ZipCrypto Debug-SPL RED, RTC-Korrektur (UP-03/AUD-PLUGIN-ZIP-0001).** Nutzer-Pull a83483dc..e72c9411; instrumentierter Debug-x64-SPL und nativer MSVC-Probe gebaut. Beide bisherigen PASS-Zeilen (Store/Deflate/leere Datei, Descriptor/ZIP64) vor Abbruch; neuer ZipCrypto-Block nicht bestanden. Screenshot Visual C++ Run-Time Check Failure #1 (cast to a smaller data type), Modul zip.spl, keine konkrete Quellzeile/Stack; Test-ZipWideExtraction.ps1:59 meldet Exit -2147483645 = 0x80000003. Statischer und rechnerischer Befund: `plugin_debug.props` aktiviert SmallerTypeCheck (/RTCc); `ZipCrypto::DecodeByte` verengt unmaskiertes XOR, für erstes Fixture-Headerbyte mit fixture-password ergibt temp=890, XOR=3072 (0xC00), benötigtes Low-Byte=0. Produktkorrektur explizit & 0xffu vor Cast; keine Algorithmus-/Test-/Buildoptionsänderung. GCC und Clang C++17 -Wall -Wextra -Werror -pedantic mit unveränderter Native-Referenzprobe jeweils Exit 0; Testblob 02f62c2894754046e3f08519c247a1bd76ffece4, korrigierter Headerblob cacd3bcf1c73534552db4fe58bb976f14781546e. MSVC-/SPL-Gegenlauf offen; keine tatsächliche Laufzeitzeile aus Debugger vorhanden. Nächster Schritt ausschließlich fehlgeschlagener registrierter SPL-Test (kein Teilfallselektor, enthält unveränderte Baseline). Keine AES-Weiterentwicklung vor GREEN. A12: vier historische Fokus-Nachweise byteidentisch archiviert, Anker und Kurzbefunde erhalten; aktuelle Nutzerentscheidung und Logging-Nachweis aktiv. Release NO-GO.

<a id="nachweis-2026-12-12-zip-aes"></a>

**12.12.2026 – ZipCrypto RTC RED→GREEN; interne AES-Stufe (UP-03/AUD-PLUGIN-ZIP-0001).** Nutzer-Pull e72c9411..801cc370; Debug-x64-SPL und MSVC-Probe gebaut, alle drei PASS-Zeilen inklusive 12 ZipCrypto-Fixtures; keine erneute RTC-Meldung, äußerer Exit nicht separat ausgegeben. Korrektur im unveränderten Test bestätigt. AES intern: AE-1/AE-2 (CRC bei AE-1, Nullfeld bei AE-2), alle drei Schlüsselstärken, Store/Raw-Deflate; lokale/zentrale 0x9901-Felder eindeutig und identisch, AES-Overhead in Größen-/Bereichsprüfung. SDK-Kryptodienst, Verifier vor Ausgabe, MAC vor CompleteMember, konstanter Vergleich, Kontextbereinigung auf Erfolg/Fehler/Cancel. Kein Passwort-Trace, keine produktiven SDK-Exporte. Testseitiger Adapter mit gebündelten crypt-C-Quellen; unabhängige feste AES-CTR-/PBKDF2-/HMAC-Vektoren in Python erzeugt. 22 zusätzliche SPL-Fixtures (12 gültige Kombinationen, 10 Fehler-/Abbruchfälle); bestehende Assertions unverändert. Statischer Quellabgleich, kein neuer Windows-/MSVC-Lauf hier. AES-Descriptor-/ZIP64-Kombinationen, größere Payloads, weitere Methoden, echter Host-Passwortdialog/Panel, >4-GiB-/vollständige ZIP64-Archive und W-Mutationen weiter offen. Release NO-GO.

<a id="nachweis-2026-12-12-zip-aes-kombination"></a>

**12.12.2026 – AES-SPL GREEN; kombinierte Layout-Abnahme (UP-03/AUD-PLUGIN-ZIP-0001).** Nutzer-Pull 801cc370..88c59639, instrumentierter Debug-x64-SPL, gebündelte zlib/crypt-C-Quellen und MSVC-Probe gebaut. Vier PASS-Zeilen bestätigen Baseline, Descriptor/ZIP64, ZipCrypto und alle 22 AES-Fixtures. Äußerer Exit nicht separat ausgegeben. Quellabgleich: kombinierte AES-Layouts werden von ParseAesMember, ResolveExtendedLayout und ValidateDescriptor bereits verarbeitet; kein Produktumbau ohne RED. Ausschließlich additiver SPL-Abnahmeblock mit 60 gültigen und 18 fehlerhaften Kombinationen: AE-1/AE-2, Stärke 1–3, Store/Deflate, ZIP64-Lokalgrößen ohne Descriptor, 32/64-Bit-Descriptor mit/ohne Signatur; Descriptorgröße/CRC/Trunkierung, MAC-Fehler und widersprüchliche ZIP64-Lokalgrößen. Unabhängige Recordkonstruktion, bestehende unabhängige AES-Payload-Vektoren; exakte Unicode-Identität, Bytes, Completion, Kontextfreigabe und unveränderte Quellbytes. Bestehende Fixtures/Assertions unverändert; Testregistry unverändert. Statischer Quellabgleich, neuer Windows-Lauf offen. Große AES-Payloads, echte >4-GiB-/vollständige ZIP64-Endverzeichnisse, weitere Methoden, Host-Passwortdialog/Panel und W-Mutationen offen. Release NO-GO.

<a id="nachweis-2026-12-12-zip-host-anbindung"></a>

**12.12.2026 – AES-Kombination GREEN; produktive ZIP-W-Hostanbindung (UP-03/AUD-PLUGIN-ZIP-0001).** Nutzer-Pull 88c59639..cf2e4a71, fünf PASS-Zeilen: alle bisherigen Extraktionsblöcke und 78 neue AES/ZIP64/Descriptor-Fixtures GREEN, äußerer numerischer Exit nicht separat ausgegeben. Nutzer verlangt größere Entwicklungsschritte statt weiterer Mikrotests. Produkt: optionaler Panel-V3-Vertrag ohne Änderung V1/V2/SDK-103, expliziter erfolgreicher Decline ohne Ausgabe zum bisherigen Legacy-Listing; keine Fallbacks nach abgebrochenem W-Panel/Transfer. ZIP normaler SPL exportiert Panel V1/V3 und Extraktion V1, W-Panel native ZIP-Zeilen/Spalten mit interface-eigener Lebensdauer; Auswahl und W-Zeilen aus demselben offenen Read-Handle. Unveränderte Legacy-Route für exakt darstellbare kurze Mitglieder und vor W-Enumeration ausdrücklich abgelehnte Containerlayouts. F5 nutzt existierende Host-Staging-/Publikations-/Cleanup-Logik. W-Passwortdialog verwendet bestehende lokalisierte Ressource, W-Text/UTF-8, kein Passworttrace, RAII-Cleanup; ein Passwort pro Auswahl, Skip=Abbruch. Alte instrumentierte Probe behält bisherige .def und Assertions. Zwei neue echte Host-F5-Fälle (Unicode-Deflate und Unicode-AES256, unabhängige 7z-Referenz, exakte W-Namen einschließlich langem unselektiertem Kontrollnamen, PID/SPL, Copy-/Passwortdialoge, SHA-256 und Inventar); bestehende ASCII-Fixtures/Assertions unverändert. Beide Runner ergänzt, Driver-Pin geprüft. Statischer Quellabgleich, kein neuer Windows-/MSVC-/GUI-/CI-Lauf hier. ZIP-W-Mutationen, nicht unterstützte Methoden, Mehrvolumen, nicht-UTF8-/mehrere Passwörter, lange physische Containerpfade, >4-GiB-/vollständige ZIP64-Archive, F3/weitere Hostoperationen und Release-/Win32-Parität offen. A12: fünf historische ZIP-Nachweise byteidentisch archiviert, Anker erhalten. Release NO-GO.

<a id="nachweis-2026-12-12-zip-host-debug-green"></a>

**12.12.2026 – ZIP-Host Debug GREEN (UP-03/AUD-PLUGIN-ZIP-0001/QA-03).** Nutzertranskript 44913 Bytes, SHA-256 `c62c2b997f87cd4269fe57e6ba53f31e6aa17c9170c98e077ae8c7e2762cde48`; sauberer Source-HEAD `87a5a929b9d5a44d30ed22864a06a2e8982f5091`, mit Remote-HEAD abgeglichen. Windows NT 10.0.26300, PowerShell 7.7.0; `--build-delta --debug --test-gui-zip-host`, Log `manage-20261212-193436-999-b14429.log`, 62,143 s. Debug/Release x64 Delta-Build, ZIP-SFX-Konverter/11 Sprachpakete je Variante, UnRAR-Runtime/Lizenz, VERSIONINFO/SDK, PictView-Exporte und HTML-Hilfe erfolgreich; zwei protokollierte Pipeline-stop-Meldungen vor erfolgreichen PictView-Exportprüfungen, Ursache nicht belegt. Kein wiederverwendbarer Paketbuildnachweis (Full-Build fehlt). Vier Debug-Hostfälle 4/4 PASS, kein FAIL/SKIP gemeldet, äußerer numerischer Exit nicht separat ausgegeben: Deflate None 5174 ms, ZipCrypto 5612 ms, Unicode 5125 ms, UnicodeAes 5468 ms; eigener Host-PID je Fall, exakte SPL-/Archiv-/Mitgliedsidentität, SHA-256, unveränderte Quellen/Kontrolldateien, nur beabsichtigte Extraktion und Clipboard-Restore/STA-Stopp. Acht reguläre FOCUS-REGISTRY-Snapshots vor/nach den vier Fällen konstant visible=1 focused=0 (Manager hostPid=0); kein Beweis von Schreibfreiheit oder Kausalität. ZipCrypto: Commands 710/709 je einmal Sentinel-Roundtrip-Warnung, read-only Retry erfolgreich, Fokus nicht gemessen; Ursache offen. Keine Sonderdiagnoseserie gemäß Nutzerentscheidung. Release x64 gebaut, Hostlauf dort noch offen; Win32, Session-Runner-Laufzeit, W-Mutationen, weitere Methoden, physische Langpfade, Mehrvolumen, Passwortrestparität, >4 GiB/komplette ZIP64-Archive und weitere Hostoperationen offen. Nächster Schritt gezielter Release-Hostlauf ohne Neubau, danach produktive W-Mutationen. Nur Dokumentation, keine Produkt-/Test-/Buildänderung, keine eigenen Windows-Läufe, keine Gap-Schließung, Release NO-GO.

<a id="nachweis-2026-12-12-zip-host-release-green"></a>

**12.12.2026 – ZIP-Host Release GREEN; W-F8-RED vorbereitet (UP-03/AUD-PLUGIN-ZIP-0001/QA-03).** Nutzertranskript 15701 Bytes, SHA-256 `7cbe20c08727e00d70e606173ad8f0391adeaf38918f48bfb273abf16684791b`, sauberer HEAD `888475bef28149cc063f9f0ee02cced4e589a80e`, Remote identisch. Nur sechs Dokumente seit Build 87a5a929 geändert; Release-Binärdateien aus diesem Delta-Build. Windows NT 10.0.26300, PowerShell 7.7.0; `--release --test-gui-zip-host`, Log `manage-20261212-194752-463-b62384.log`, 19,884 s. Vier Release-Fälle PASS (4731/4543/4929/5067 ms), kein FAIL/SKIP oder Clipboard-Warnung, numerischer äußerer Exit nicht separat ausgegeben; insgesamt acht x64-Hostfälle GREEN. Exakte W-Namen/Control, SHA-256, unveränderte Archive und Originale, separate Host-PIDs, Clipboard-Restore/STA-Stopp. Acht weitere reguläre Fokus-Snapshots konstant 1/0 (insgesamt 16 mit Debug), keine Schreibursachen- oder Stabilitätsfreigabe. Quellbefund: fileswn7.cpp:560 blockiert W-F8 vor Selektion; fileswn9.cpp:744 blockiert W-Archiv-Clipboard-Mutation; fileswn6.cpp:3119 blockiert ExecuteFromArchive; ZIP main.cpp:1380/1417, add_del.cpp:120, add.cpp:933/1035 verwenden schmale Quellen/Namensabgleiche. Keine Umleitung von W-Ersatznamen in CZipPack. Gewählter nächster vollständiger Teilvertrag: F8 auf exaktem Unicode-Mitglied mit unabhängiger langer Kontrollzeile, erneuter Panel-/SPL-/Auswahlidentität, verifizierter Bestätigung, ZIP-Zentralinventar via .NET und unabhängige 7z-Integritäts-/Extraktionsprüfung, SHA-256 der verbleibenden Daten und unveränderte Originale. Neues Szenario UnicodeDelete in vorhandener Mutationssuite und eigener Selektor in beiden Runnern/Registry, keine bisherigen Assertions geändert. Statischer Quellabgleich, Windows/PowerShell-Ausführung und tatsächlicher RED offen; kein Produktcode geändert. Vor transaktionaler W-F8-Implementierung gezielter RED auf vorhandenem Debug-Build; spätere exakte Identität und sichere Publikation, kein In-place-ANSI-Ersatz, Restparität Add/Replace/Create, Win32, Session und weitere Archivfälle offen. Keine Gap-Schließung, Release NO-GO.

<a id="nachweis-2026-12-12-zip-unicode-delete-red"></a>

**12.12.2026 – ZIP UnicodeDelete RED und produktive W-F8-Korrektur (UP-03/AUD-PLUGIN-ZIP-0001/QA-03).** Nutzer-Pull 888475be..5f1a42cc, sauberer Quell-HEAD `5f1a42cce61e5c13b3ddcb78ba2f08c29f51b0ff`. `--debug --test-gui-zip-unicode-delete`: 0/1/0, pwsh Exit 1; Fall 30171 ms, Gesamtlauf 30,734 s; Log `manage-20261212-195827-045-051c45.log`. Screenshot/Console: eigener Host PID 15012, exakte SPL-/Archiv-/UTF-16-Selektion inkl. Kontrollzeile und Quellhash PASS, tatsächlicher modaler Error (50) ERROR_NOT_SUPPORTED vor Delete-Bestätigung, Originalarchiv unverändert, Clipboard-Restore/STA-Stopp PASS, Fixture erhalten; Fokus-Snapshots vor/nach 1/0, keine Registry-Ursache. Ursache fileswn7.cpp expliziter W-F8-Guard, nicht Testdesign/Timeout. Produktkorrektur: unabhängiger optionaler SDK-Deletion-V1-Export ohne Änderung SDK-103 oder bisheriger Strukturen; Host prüft konfigurierten Packer, exakte live Row-Identität, nutzt bestehende Delete-Bestätigung/Ressource mit W-Text, keine ANSI-Aliasweitergabe. ZIP-Panel bindet Original-Datei-ID/Volume/Größe/Write-/Change-Time an Listinghandle. Exklusiver Original-Mutationshandle, vollständiges Snapshot-Revalidieren und vorhandener Local-/Central-/Descriptor-Preflight; alle lokalen Records müssen den Datenbereich lückenlos und nicht überlappend abdecken. Erhaltene lokale Rohrecords einschließlich verschlüsselter Payloads, Deskriptoren und Extras unverändert; zentrale Records mit aktualisierten 32-Bit-Offsets, EOCD und Kommentar. Verwendet bestehende 7z-ArchiveMutationOriginal/Stage-Implementierung für Handle-Pinning, Streams/DACL/Metadata und Recovery/No-Replace-Publikation, kein produktiver In-place-Write, Cancel vor Publikation, Recovery-Namen bei Fehler. Zunächst Dateien (auch mehrere) in regulären Single-Volume-ZIPs <4 GiB, keine zentralen ZIP64-Marker/Präfixe/unklare Lücken, keine Verzeichnisse als ausgewählte Zeilen oder nicht vom Preflight unterstützte Methoden. Neue Schnittstelle und Unicode-MessageBox-Erweiterung statisch geprüft, keine Test-/Buildänderung; kein MSVC-/Windows-/GUI-GREEN hier. Unveränderter Debug-Einzelfall mit Delta-Build als nächster Schritt. Nach GREEN Release/Session und Legacy-Mutationsregression; Add/Replace/Create, W-Verzeichnisse, weitere Formate, Metadata-/Recovery-/Abbruchmatrix, Win32/physische Langpfade und >4 GiB offen. Keine Gap-Schließung, Release NO-GO.

<a id="nachweis-2026-12-12-zip-unicode-delete-green"></a>

**12.12.2026 – ZIP UnicodeDelete Debug GREEN (UP-03/AUD-PLUGIN-ZIP-0001/QA-03).** Nutzertranskript 39197 Bytes, SHA-256 `9bbf4980d83c7bbf146e72097286e2e835e48cbfc59e5bce1372346c1807ccd4`; sauberer Source-HEAD `c4b2cb4fd979a40820b950d36a7d70ab47d65b7a`, Remote identisch. Windows NT 10.0.26300, PowerShell 7.7.0; `--build-delta --debug --test-gui-zip-unicode-delete`; Log `manage-20261212-201242-269-069584.log`, 97,274 s. Delta-Build Debug/Release x64 inkl. ZIP-SPL/Host, 11 SFX-Sprachpakete je Variante, UnRAR-Runtime/Lizenz, VERSIONINFO/SDK, PictView-Exporte und HTML-Hilfe GREEN; zwei Pipeline-stop-Meldungen vor erfolgreichen PictView-Exportprüfungen, Ursache nicht belegt; kein Full-/Paketbuildnachweis. Unveränderter Debug-F8-Gegenlauf 1/1 PASS, Fall 5831 ms (GUI 4165 ms), kein FAIL/SKIP oder Clipboard-Warnung, numerischer äußerer Exit nicht separat ausgegeben. Exakte SPL-/Archiv-/Mitgliedsauswahl samt unabhängiger langer Kontrollzeile und Originalhash vor F8, verifizierte Bestätigung, 7z-Integritätsprüfung (Archiv 1504 -> 748 Bytes), unabhängiges Zentralinventar exakt ein Kontrollmitglied ohne Duplikate, 7z-Extraktion genau 18 Bytes und SHA-256, beide unabhängigen Quelldateien unverändert, exakter Panel-Refresh, Clipboard-Restore/STA-Stopp PASS. Zwei weitere Fokus-Snapshots konstant 1/0 (zusammen 20 mit den vorigen ZIP-Läufen einschließlich RED), keine Kausalitäts-/Stabilitätsfreigabe. RED von 5f1a42cc im belegten Debug-Fall behoben, keine Teständerung. Release gebaut, W-F8-Laufzeit dort und Session offen. Nächster Schritt gezielter Release-F8 ohne Neubau; danach Session-Verträge/-Laufzeit und verwandte ZIP-Mutations-/Extraktionsregression (Preflight/Dialog gemeinsam geändert). Mehrfachselektion, Verzeichnisse, Add/Replace/Create, verschlüsselte Mutationen, ZIP64/Präfix, physische Langpfade, Sicherheits-/ADS-/Recovery-/Abbruchmatrix und Win32 nicht durch diesen Einzelfall belegt. Nur Dokumentation in diesem Folgecommit, keine Gap-Schließung, Release NO-GO.

<a id="nachweis-2026-12-12-zip-unicode-delete-release-green"></a>

**12.12.2026 – ZIP UnicodeDelete Release GREEN (UP-03/AUD-PLUGIN-ZIP-0001/QA-03).** Nutzertranskript im Chat, sauberer Quell-HEAD `86943148af0eaa3817002981096a52cfbfb6b399`, Remote identisch; seit Build c4b2cb4f ausschließlich sechs Dokumente geändert. Windows NT 10.0.26300, PowerShell 7.7.0; `--release --test-gui-zip-unicode-delete`; Log `manage-20261212-203140-032-61afb8.log`; 1/1 PASS, Fall 5382 ms, GUI 4065 ms, Gesamtlauf 5,933 s; kein FAIL/SKIP oder Clipboard-Warnung, numerischer äußerer Exit nicht separat ausgegeben. Identische fachliche Assertions wie Debug: exakte SPL-/Archiv-/UTF-16-Selektion und Originalhash vor F8, verifizierte Bestätigung, 7z-Integrität 1504 -> 748 Bytes, exakt ein verbliebenes Kontrollmitglied ohne Duplikate, 18 Bytes unabhängig extrahiert und SHA-256, beide unabhängigen Quellen unverändert, exakter Panel-Refresh, Clipboard-Restore/STA-Stopp PASS. Debug/Release zusammen 2/2 GREEN (gleicher Produktbuild); zwei weitere Fokus-Snapshots konstant 1/0, kumulativ 22 inklusive RED, keine Kausalitäts-/Stabilitätsfreigabe. Nächster Schritt A10-Session --check/--list und 18 kombinierte ZIP-Host-/Mutationsfälle in beiden Varianten ohne Neubau; erwartete zwei Hoststarts bei störungsfreiem Ablauf. Reguläre verwandte Regression auf neuem Produktstand und weitere W-Mutationen/Restparität offen, insbesondere Verzeichnisse, Mehrfachselektion, verschlüsselte Mutationen, ZIP64/Präfix, physische Langpfade, Metadaten-/Recovery-/Abbruchmatrix und Win32. Nur Dokumentation; keine Gap-Schließung, Release NO-GO.

## Vorlage für zukünftige Einträge

Datum, Auftrag, betroffene AUD-/Gap-IDs, Ausgangs-/Test-SHA, Befund/Ursache, Entscheidung, betroffene Dateien, reale Tests (Befehl, Umgebung, Ergebnis/Exit, Log/Hash), Restrisiken und nächster Schritt. Offene Abnahme nicht aus statischer Prüfung schließen; Verweise statt Kopien in anderen Dokumenten. A12 bei jedem Pflegevorgang anwenden.
