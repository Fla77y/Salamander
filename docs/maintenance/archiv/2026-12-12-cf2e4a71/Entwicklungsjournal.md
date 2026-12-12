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

**12.12.2026 – ZIP-Listing Debug GREEN; W-Extraktionspreflight Stufe 1 (UP-03/AUD-PLUGIN-ZIP-0001).** Nutzer-Pull b250518a..db45574f, isolierter Debug-x64-Build `zip.spl` und unveränderte direkte Listingprobe PASS (lange Unicode-Pfade, exakte Mitglieder/Indizes, Metadaten, Abbruch, leeres/fehlendes Archiv, EOCD-Zählfehler, Präfix, Unicode-Path-Extra, unveränderte Quellbytes); numerischer Exit nicht separat ausgegeben. Produkt: `CZipList::OpenWideArchive` und gemeinsame `DescribeWideMember`-Interpretation; interne `PrepareWideExtraction` prüft auf demselben Read-Handle vollständigen Zentralverzeichnisdurchlauf, eindeutige Auswahl, exakte W-Metadaten, Links, lokalen Header/Raw-Namen, Methode/Flags/CRC/Größen, Grenzen und Überlappungen ausgewählter Bereiche. `zip_wide_preflight.h` vorerst Store/Deflate ohne Verschlüsselung, Descriptor oder ZIP64-Lokalsentinel; kein Output, Export/Panel/Legacy unverändert. Neue `zip_wide_preflight.cpp` unabhängig registriert, GCC C++17 -Wall -Wextra -Werror -pedantic lokal GREEN; kein Windows-/MSVC-Lauf, Integration und spätere Decoder-/Callback-Tests offen. Bestehende Tests unverändert. A12: bisheriges Journal byteidentisch archiviert, ältere Anker mit Originalverweisen erhalten. Nächster Schritt gezielter ZIP-Debug-Build/Listing nach Reader-Refaktor, dann Store-/Deflate-Sink mit CRC/Bytezahl/Cancel; kein Volltest, Release NO-GO.

<a id="nachweis-2026-12-12-zip-payload"></a>

**12.12.2026 – ZIP-Reader-Refaktor MSVC/Listing GREEN; interne W-Payload-Stufe 2 (UP-03/AUD-PLUGIN-ZIP-0001).** Nutzer-Pull db45574f..dc1d6e33, Debug x64 `list.cpp`/`main.cpp` kompiliert, SPL-Link und unveränderte erweiterte W-Listingprobe PASS; keine getrennte numerische Exitcodeausgabe. Keine tatsächliche Extraktion bzw. Windows-Native-Prüfung belegt. Produkt: `zip_wide_payload.h` begrenzt Store/Raw-Deflate auf 32-KiB-Blöcke und getrennte 64-Bit-Ein-/Ausgabemengen; prüft Stream-Ende, Restdaten, Fortschritt, Bytezahl, CRC, Abbruch und Sink-Rückgabe. `CZipList::TransferWideFiles` nutzt dieselbe offene Quelle nach vollständigem Preflight, SDK-zlib `InflateInit2(-15)` mit RAII, vorhandene CRC-API und progressgebundene vorläufige Sink-Callbacks; CompleteMember erst nach Erfolg und Decoderfreigabe. Export/Panel/Legacy unverändert, Daten-Deskriptor/ZIP64-Lokalsentinel/verschlüsselte und andere Methoden nicht unterstützt. Neue `zip_wide_payload.cpp` registriert, GCC C++17 -Wall -Wextra -Werror -pedantic lokal Exit 0 (simulierter Decoder und Store), zusätzlich mit -DZIP_WIDE_TEST_SYSTEM_ZLIB -lz Exit 0 (echter Raw-Deflate, abgeschnittene Daten, Restdaten, Ausgabelimit). Kein MSVC-/Windows-/Host-Sink-Lauf hier, keine Gap-Schließung. Nächster Schritt beide neuen isolierten Native-Verträge und Debug-SPL-Listing-Regressionsprobe, dann echte SPL-/SDK-Sink- und Layout-Erweiterung. Release NO-GO.

<a id="nachweis-2026-12-12-zip-spl-extraktionsprobe"></a>

**12.12.2026 – MSVC-Verträge GREEN; instrumentierte ZIP-SPL-Extraktionsprobe (UP-03/AUD-PLUGIN-ZIP-0001).** Nutzer-Pull dc1d6e33..dc9633f9 erfolgreich; beide MSVC-C++17-Prüfungen /W4 /WX mit Exitcode-Guard PASS; Debug-x64-SPL-Build und unveränderte erweiterte Listingprobe PASS (letzter Exitcode nicht separat ausgegeben). Neue gemeinsame interne Servicegrenze in `CZipList` für Hostadapter und separat instrumentierten Test-SPL; vorhandene ZIP-CRC und SDK-zlib-Vertrag, keine produktive ABI-Freischaltung. `OpenSalZipWideProbe=true` verlangt x64 und dedizierten Buildroot, exportiert ausschließlich im Probe-Build `OpenSalZipWideExtractionProbeV1`. Neue automatisch registrierte `Test-ZipWideExtraction.ps1` samt nativem Helper erzeugt unabhängige präfixierte Langpfad-ZIP-Fixtures mit Store (100000 Bytes), Raw-Deflate, leerem Mitglied; prüft exakte UTF-16-Identität, Byte-/Completion-Ausgabe, veraltete/doppelte Auswahl, lokale Namensabweichung vor Ausgabe, CRC-Fehler, Sink-/Completion-Ablehnung, Abbruch, Decoderfreigabe und unveränderte Archivbytes. Testseitiger Adapter verwendet gebündelte zlib-C-Quellen, nicht den tatsächlichen Hostdialog oder Host-zlib-Objekt. Keine bisherigen Tests abgeschwächt/geändert. Statischer Quell-/Registry-Abgleich, neuer Windows-/MSVC-Lauf hier nicht verfügbar; tatsächliche SPL-Probe noch nicht ausgeführt. Restliche Layout-/Methoden-, Host-/Panel- und W-Mutationsnachweise offen. Release NO-GO.

<a id="nachweis-2026-12-12-zip-descriptor-zip64"></a>

**12.12.2026 – Instrumentierte ZIP-SPL-Extraktion GREEN; Layoutstufe 3 (UP-03/AUD-PLUGIN-ZIP-0001).** Nutzer-Pull dc9633f9..f8a44013 erfolgreich; Debug x64 instrumentierter SPL und nativer MSVC-Probe mit gebündeltem zlib gebaut; PASS für Store/Deflate/leere Datei, exakte W-Identität und Ausgabe, Preflight/CRC/Sink/Cancel, unveränderte Quellbytes. Numerischer äußerer Exit nicht separat ausgegeben; kein echter Host-/Panel-Lauf. Produkt: neue `zip_wide_extended_layout.h` validiert lokale ZIP64-Größen und 32-/64-Bit-Datendeskriptoren mit/ohne Signatur vor jeder Ausgabe; bei Bit 3 nur Nullplatzhalter oder exakte lokale Werte, lokales ZIP64-Extra vollständig/eindeutig, keine widersprüchliche Größe/CRC oder mehrdeutige Signatur. `CZipList` liest begrenzte Extras/Deskriptor ab exakt berechnetem Payloadende, ausgewählte Recordgrenzen einschließlich Deskriptor in Überlappungsprüfung. Neue eigenständige Native-Prüfung GCC und Clang C++17 -Wall -Wextra -Werror -pedantic Exit 0; zusätzlich 17 unabhängige echte SPL-Fixtures für kleine ZIP64-Mitglieder und 32/64-Bit-Deskriptoren, davon 5 gültig, 12 fehlerhaft; bisherige Fälle/Assertions unverändert. 168 Registry-Quellen, statischer Abgleich; neuer Windows-/MSVC-Lauf hier nicht verfügbar. Kein Nachweis echter >4-GiB-Dateien oder vollständiger ZIP64-Endverzeichnisse. Passwort/weitere Methoden, Host-/Panelintegration, W-Mutationen weiter offen; produktive Exporte unverändert. Release NO-GO.

<a id="nachweis-2026-12-12-zip-zipcrypto"></a>

**12.12.2026 – ZIP-Descriptor-/ZIP64-SPL GREEN; interne ZipCrypto-Stufe (UP-03/AUD-PLUGIN-ZIP-0001).** Nutzer-Pull f8a44013..a83483dc, Debug x64 instrumentierter SPL und MSVC-Probe mit gebündeltem zlib gebaut; beide PASS-Zeilen bestätigen bisherige Extraktion und alle 17 neuen Layout-Fixtures (5 positiv/12 negativ). Äußerer Exit nicht separat ausgegeben, echte >4-GiB-/vollständige ZIP64-Endverzeichnisse nicht belegt. Neuer interner ZipCrypto-Pfad verwendet explizite geborgte Passwortbytes (max. 4096), keine ACP/OEM-Heuristik oder Passwort-Trace; der alte ANSI-Passwortpfad bleibt unverändert. `zip_wide_zipcrypto.h` implementiert blockweise traditionelle Entschlüsselung mit RAII-Schlüsselbereinigung, Layout berücksichtigt 12-Byte-Header in Archivgrößen und Deskriptoren, prüft Bit-3-Zeit/CRC-Prüfbyte vor Ausgabe aller ausgewählten verschlüsselten Mitglieder; CRC/Bytezahl bleiben zwingend. Keine kryptographische Authentifizierung durch ZipCrypto. Zusätzlicher Export nur instrumentierter Build `OpenSalZipWideExtractionPasswordProbeV1`, bisheriger Probe-/SDK-Exportvertrag unverändert. Native Referenzvektoren (unabhängig in Python erzeugt) unter GCC und Clang C++17 -Wall -Wextra -Werror -pedantic Exit 0; 12 zusätzliche SPL-Fixtures (2 positiv, 10 negativ: fehlendes/falsches Passwort, Header/CRC, kurze Header, Strong-Flag). Registry 169 Quellen, vorhandene fachliche Assertions unverändert. Kein neuer Windows-/MSVC-Lauf hier; echte Host-Passworteingabe, AES, weitere Methoden, >4-GiB-/vollständige ZIP64-Archive, W-Panel/Mutation offen. Release NO-GO.

<a id="nachweis-2026-12-12-zip-zipcrypto-rtc-red"></a>

**12.12.2026 – ZipCrypto Debug-SPL RED, RTC-Korrektur (UP-03/AUD-PLUGIN-ZIP-0001).** Nutzer-Pull a83483dc..e72c9411; instrumentierter Debug-x64-SPL und nativer MSVC-Probe gebaut. Beide bisherigen PASS-Zeilen (Store/Deflate/leere Datei, Descriptor/ZIP64) vor Abbruch; neuer ZipCrypto-Block nicht bestanden. Screenshot Visual C++ Run-Time Check Failure #1 (cast to a smaller data type), Modul zip.spl, keine konkrete Quellzeile/Stack; Test-ZipWideExtraction.ps1:59 meldet Exit -2147483645 = 0x80000003. Statischer und rechnerischer Befund: `plugin_debug.props` aktiviert SmallerTypeCheck (/RTCc); `ZipCrypto::DecodeByte` verengt unmaskiertes XOR, für erstes Fixture-Headerbyte mit fixture-password ergibt temp=890, XOR=3072 (0xC00), benötigtes Low-Byte=0. Produktkorrektur explizit & 0xffu vor Cast; keine Algorithmus-/Test-/Buildoptionsänderung. GCC und Clang C++17 -Wall -Wextra -Werror -pedantic mit unveränderter Native-Referenzprobe jeweils Exit 0; Testblob 02f62c2894754046e3f08519c247a1bd76ffece4, korrigierter Headerblob cacd3bcf1c73534552db4fe58bb976f14781546e. MSVC-/SPL-Gegenlauf offen; keine tatsächliche Laufzeitzeile aus Debugger vorhanden. Nächster Schritt ausschließlich fehlgeschlagener registrierter SPL-Test (kein Teilfallselektor, enthält unveränderte Baseline). Keine AES-Weiterentwicklung vor GREEN. A12: vier historische Fokus-Nachweise byteidentisch archiviert, Anker und Kurzbefunde erhalten; aktuelle Nutzerentscheidung und Logging-Nachweis aktiv. Release NO-GO.

<a id="nachweis-2026-12-12-zip-aes"></a>

**12.12.2026 – ZipCrypto RTC RED→GREEN; interne AES-Stufe (UP-03/AUD-PLUGIN-ZIP-0001).** Nutzer-Pull e72c9411..801cc370; Debug-x64-SPL und MSVC-Probe gebaut, alle drei PASS-Zeilen inklusive 12 ZipCrypto-Fixtures; keine erneute RTC-Meldung, äußerer Exit nicht separat ausgegeben. Korrektur im unveränderten Test bestätigt. AES intern: AE-1/AE-2 (CRC bei AE-1, Nullfeld bei AE-2), alle drei Schlüsselstärken, Store/Raw-Deflate; lokale/zentrale 0x9901-Felder eindeutig und identisch, AES-Overhead in Größen-/Bereichsprüfung. SDK-Kryptodienst, Verifier vor Ausgabe, MAC vor CompleteMember, konstanter Vergleich, Kontextbereinigung auf Erfolg/Fehler/Cancel. Kein Passwort-Trace, keine produktiven SDK-Exporte. Testseitiger Adapter mit gebündelten crypt-C-Quellen; unabhängige feste AES-CTR-/PBKDF2-/HMAC-Vektoren in Python erzeugt. 22 zusätzliche SPL-Fixtures (12 gültige Kombinationen, 10 Fehler-/Abbruchfälle); bestehende Assertions unverändert. Statischer Quellabgleich, kein neuer Windows-/MSVC-Lauf hier. AES-Descriptor-/ZIP64-Kombinationen, größere Payloads, weitere Methoden, echter Host-Passwortdialog/Panel, >4-GiB-/vollständige ZIP64-Archive und W-Mutationen weiter offen. Release NO-GO.

<a id="nachweis-2026-12-12-zip-aes-kombination"></a>

**12.12.2026 – AES-SPL GREEN; kombinierte Layout-Abnahme (UP-03/AUD-PLUGIN-ZIP-0001).** Nutzer-Pull 801cc370..88c59639, instrumentierter Debug-x64-SPL, gebündelte zlib/crypt-C-Quellen und MSVC-Probe gebaut. Vier PASS-Zeilen bestätigen Baseline, Descriptor/ZIP64, ZipCrypto und alle 22 AES-Fixtures. Äußerer Exit nicht separat ausgegeben. Quellabgleich: kombinierte AES-Layouts werden von ParseAesMember, ResolveExtendedLayout und ValidateDescriptor bereits verarbeitet; kein Produktumbau ohne RED. Ausschließlich additiver SPL-Abnahmeblock mit 60 gültigen und 18 fehlerhaften Kombinationen: AE-1/AE-2, Stärke 1–3, Store/Deflate, ZIP64-Lokalgrößen ohne Descriptor, 32/64-Bit-Descriptor mit/ohne Signatur; Descriptorgröße/CRC/Trunkierung, MAC-Fehler und widersprüchliche ZIP64-Lokalgrößen. Unabhängige Recordkonstruktion, bestehende unabhängige AES-Payload-Vektoren; exakte Unicode-Identität, Bytes, Completion, Kontextfreigabe und unveränderte Quellbytes. Bestehende Fixtures/Assertions unverändert; Testregistry unverändert. Statischer Quellabgleich, neuer Windows-Lauf offen. Große AES-Payloads, echte >4-GiB-/vollständige ZIP64-Endverzeichnisse, weitere Methoden, Host-Passwortdialog/Panel und W-Mutationen offen. Release NO-GO.

## Vorlage für zukünftige Einträge

Datum, Auftrag, betroffene AUD-/Gap-IDs, Ausgangs-/Test-SHA, Befund/Ursache, Entscheidung, betroffene Dateien, reale Tests (Befehl, Umgebung, Ergebnis/Exit, Log/Hash), Restrisiken und nächster Schritt. Offene Abnahme nicht aus statischer Prüfung schließen; Verweise statt Kopien in anderen Dokumenten. A12 bei jedem Pflegevorgang anwenden.
