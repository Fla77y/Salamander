# Salamander 5.2 - chronologisches Entwicklungsjournal

> Konsolidierter Stand: 09.12.2026, Ausgangs-HEAD `af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d`. Alle historischen Originale sind byteidentisch im [Archivindex](archiv/INDEX.md) erhalten. Kein neuer Laufzeitnachweis, keine Statusaufwertung. A12 regelt die laufende verlustfreie Pflege.

> Append-only für Einträge; bei Bedarf abgeschlossene Teile unverändert rotieren, niemals historische Einträge stillschweigend ändern. Archivierte Originale sind nicht Teil der Pflichtlektüre. Die ursprüngliche Konsolidierung am 2026-11-24 beruht auf Chat 01 bis Chat 12; Quellenqualität und dauerhafte Entscheidungen bleiben erhalten.

## Quellenqualität und Nachvollziehbarkeit

- Die Archive **Chat 01–10** liegen als bildbasierte PDFs ohne eingebetteten
  Text vor. Sie wurden über die gerenderten Bildseiten textlich ausgewertet;
  die automatische Erkennung kann einzelne Wörter, Zahlen oder Codefragmente
  falsch erfassen. **Chat 11–12** enthalten extrahierbaren Text.
- Deshalb enthält dieses Journal ausdrücklich **thematische, überprüfte
  Verdichtungen**, keine wörtliche, in jedem Zeichen garantierte Wiedergabe
  der 644 bildbasierten Seiten. Exakte Commit-SHAs, API-Namen und
  Abnahmewerte wurden soweit möglich mit heutigen Repository-Dokumenten
  und späteren Nutzer-Logs abgeglichen.
- Bei einer fachlich strittigen historischen Detailfrage zuerst den
  konkreten Archiv-Chat und dessen Originalseite erneut prüfen. Diese
  Regel verhindert, dass OCR-Verwechslungen zum neuen Programmvertrag werden.
- Die gespeicherten Archiv-PDFs sind historische Projektquellen und
  **nicht** Bestandteil dieses Git-Commits. Die in ihnen enthaltenen
  personenbezogenen lokalen Testpfade, Bildschirmtitel und möglichen
  Diagnosedaten werden absichtlich nicht ins Git kopiert.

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

Die bisherige vollständige Chronologie (13.11.–09.12.2026) bleibt im [Originaljournal](archiv/2026-12-09-af4d0e1f/Entwicklungsjournal.md) erhalten. Weitere historische Einträge, die nur in Übergabe, Gap-Plan oder Audit standen, bleiben in deren [Originalen](archiv/INDEX.md); ID-bezogene Fundstellen finden sich in den Detailkarten. Für neuere Aufträge nur hier den vollständigen Nachweis ergänzen und andernorts referenzieren.

**09.12.2026 – Standardregression 99/99 GREEN, Worker-I/O-DACL RED→GREEN (AUD-WORKER-0003/0005 / A0-01 / UP-04 / UP-06 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/A8/A10/A11).** Nutzertranskript `manage-20261209-021235-404-d8f7ba.log`, übermittelter Text 69482 Bytes, SHA-256 `db9fba9254c39b80f4009d4e71ba22502adb002a203f37484a523668f65fd0d7`; Windows NT 10.0.26300, PowerShell 7.7.0, sauberer tracked Source-HEAD `600f71a11b777ef91b9c14b90123f61dca1c84f5` bei Auswertung identisch mit Remote. `manage.cmd --test`: alle 99 Planplätze erfolgreich abgeschlossen, 263,317 s; keine tatsächlichen FAIL-/SKIP-Fälle, regulärer Erfolgsabschluss, kein separat ausgegebener numerischer Manager-Exitcode. Der Nutzer führte bereits den Standardlauf statt des angeforderten isolierten Gegenlaufs aus; kein separater A11-Einzeltest belegt, der vollständige GREEN-Nachweis liegt dennoch vor, daher keine redundante Wiederholung. Fall 095 `worker_copy_io.cpp` mit unverändertem Testvertrag GREEN: DACL-Übertragung, W-I/O, Metadaten, Hardlink-Schutz, F6-Zielidentität, Thread-Isolation, Renamer-ADS und Archive-Staging. Die Ergänzung READ_CONTROL | WRITE_DAC im Produktcode behebt den beobachteten Fehler in dieser Fixture; ursprünglicher genauer Win32-Rückgabewert und interne Fehlerstufe bleiben unbekannt. Fälle 060 und 057–059 erneut GREEN; zuvor nicht erreichte Fälle 096–099 (UTF-16-Static, Unicode Find, tatsächlicher 32700-UTF-16-Pfad mit 255-Einheiten-Komponente, Crashreport-Pfad) ebenfalls GREEN. Keine zusätzliche Produkt-/Test-/Runneränderung, kein eigener Windows-/CI-Lauf. Standardregression erfolgreich, aber keine vollständige Host-/Worker-/Privilegien-/Dateisystemmatrix; ausschließlich WRITE_DAC gewährende ACLs und Owner-Recovery bleiben gesonderte Restrisiken. Keine Gap-ID geschlossen, Release NO-GO. Nächster Schritt: nach Fast-forward `manage.cmd --build-delta` für Debug/Release x64; erst bei erfolgreichem Build die betroffenen realen GUI-F5-/Clipboard-Regressionen in beiden Varianten (insbesondere --test-gui-saved-unicode-copy-attributes einschließlich SavedUnicodeCopySecurity, --test-gui-saved-unicode-copy-filter, --test-gui-large-unicode-copy, --test-gui-unicode-transfer und --test-gui-long-clipboard), danach vollständige Abnahme mit --test-all und separaten Pflicht-Gates einschließlich --test-privileged.

**09.12.2026 – Delta-Build Debug/Release x64 GREEN (AUD-WORKER-0003/0005 / A0-01 / UP-04 / UP-06 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/A8/A10/A11).** Nutzertranskript `manage-20261209-022022-023-e1f6bd.log`, übermittelter Text 30097 Bytes, SHA-256 `76a9c5bb03adc7955bda93279bdab49fc4fbd9e9c43c8aa9bc78d4ad57b42ba2`; sauberer tracked Source-HEAD `ecf8be78f368df018f021a5c076b5ded71885fe4` identisch mit Remote, Produktstand `600f71a1`. `manage.cmd --build-delta` auf Windows NT 10.0.26300, PowerShell 7.7.0, MSBuild 18.12.3: Debug und Release x64 erfolgreich, in beiden Varianten u.a. worker.cpp und Renamer neu kompiliert, salamand.exe und renamer.spl ausgegeben. ZIP-SFX Win32-Converter und sämtliche 11 Sprachpakete in beiden Ausgabeverzeichnissen PASS; UnRAR 7.2.7 mit geprüftem Quellhash gebaut, Runtime und Lizenz in beiden Varianten PASS, DLL-SHA256 `F7B3E5055A5630AAF553729E2DB01A2030BC3026223A30F62D7FAD9550BEEE91`. VERSIONINFO 5.2 und drei PictView-Exporte in beiden Varianten PASS. Zwei protokollierte PipelineStopped-Meldungen bei Exportprüfung nicht fatal, anschließende Export-PASS und erfolgreicher Manager-Abschluss. HTML-Hilfe 32 Projekte verarbeitet, Delta-Cache genutzt; 43,979 s, kein separat ausgegebener numerischer Exitcode. Kein wiederverwendbarer Paketbuildnachweis (Delta statt Full-Build), keine Paket-/Host-/GUI-/privilegierte Laufzeitabnahme und kein eigener Windows-/CI-Lauf. Keine neue Produkt-/Test-/Runneränderung, keine Gap-ID geschlossen, Release NO-GO. Nächster Schritt: nach Fast-forward GUI-Regressionen in der tatsächlichen Hostanwendung, zuerst `manage.cmd --test-gui-saved-unicode-copy-attributes --release` und nach GREEN dieselbe Aktion mit `--debug`; der Selektor umfasst SavedUnicodeCopyAttributes und SavedUnicodeCopySecurity. Debug/Release außer Renamer nicht im selben Aufruf kombinierbar. Danach übrige betroffene Filter-/Worker-/Transfer-/Clipboard-Szenarien in beiden Varianten, anschließend vollständige Abnahme einschließlich separater Pflicht-Gates. Bei FAIL nach A11 zuerst nur betroffenen Fall korrigieren und wiederholen.

**09.12.2026 – GUI CopyAttributes/CopySecurity 4/4 GREEN (AUD-WORKER-0003/0005 / A0-01 / UP-04 / UP-06 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/A8/A10/A11).** Nutzer-Konsolenausgabe (54513 Bytes, SHA-256 `e6fc6013766d8c20017ee826c7e86d55b19fc0b3f2b1e2258269041e416e29ff`) bestätigt zusätzlich den bereits dokumentierten Delta-Build auf `ecf8be78` mit explizitem Exit 0; kein neuer Buildlauf. Fast-forward auf `f833e1d3fa58ef88def895394b9e5e9c22adb920`, sauberer tracked Source-HEAD in beiden GUI-Läufen, identisch mit Remote; Produktstand `600f71a1`. `manage.cmd --test-gui-saved-unicode-copy-attributes --release` (Log `manage-20261209-022511-779-7f7c2f.log`, 37,853 s) und anschließend `--debug` (Log `manage-20261209-022550-110-c916d5.log`, 27,704 s), jeweils 2/2 Planfälle GREEN, abschließender Exit 0, kein FAIL/SKIP. Isoliert neu gebaute x64-Hosts, GUID-Konfiguration, echte verifizierte Hauptfenster, nicht erhöhter Benutzerkontext. SavedUnicodeCopyAttributes: kleine Unicode-/ASCII-Dateien, Einzel-/Mehrfachauswahl, NTFS-Kompressionszustände bei unkomprimiertem Ziel, exakte Bytes und unveränderte Quellen. SavedUnicodeCopySecurity: unterschiedliche geschützte DACL-Fixtures, Einzel-/Mehrfachauswahl, Eigentümer/Gruppe/geschützte DACL/ACEs, Quell- und Zielbytes, exaktes Zielinventar; verspätete bzw. vorhandene kleine Zielkollision verweigert, Quell- und Ziel-ACL/Bytes unverändert, keine zusätzlichen Einträge. Native Clipboard-Snapshots wiederhergestellt und STA beendet in allen vier Fällen. GUI-Prüfungen betreffen kleine reguläre Dateien (kurze Verzeichnispfade mit Unicode-Namen), nicht die vollständige rekursive/privilegierte ACL-/Owner-Recovery-/Dateisystemmatrix. Kein eigener Windows-/CI-Lauf, keine Produkt-/Test-/Runneränderung, keine Gap-ID geschlossen, Release NO-GO. Nächster Schritt: verbleibende betroffene GUI-F5-/F6-/Clipboard-Regressionen, zunächst gespeicherte Filter `manage.cmd --test-gui-saved-unicode-copy-filter --release`, nach GREEN `--debug`; anschließend übrige Optionen (Ignore ADS, Speed, Start on Idle), große Worker-Kopie, Transfer/Kollision und Langpfad-Clipboard in beiden Varianten, danach vollständige Abnahme inklusive separater Pflicht-Gates. Bei FAIL nach A11 zuerst isolierter Gegenlauf.

**09.12.2026 – GUI-Filter Release 4 GREEN, IgnoreAds Fixture RED (AUD-WORKER-0003/0005; A0-01 / UP-04 / UP-06 / QA-01 / QA-03 / MGMT-03).** Nutzerlog `manage-20261209-023255-303-7c0bb7.log`, Windows NT 10.0.26300, pwsh 7.7.0, sauberer Source-HEAD `af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d` identisch mit Remote bei Prüfung; Release x64, 34,538 s, Exit 1. KeepEmpty, SkipEmpty, PreserveTime und Attributes PASS (exakte Bäume/Bytes, Quellintegrität, Zeitstempel bzw. Flags); Fall 005 SavedUnicodeRecursiveIgnoreAds FAIL vor F5: beide ADS erfolgreich geschrieben und gelesen, `Get-Item -LiteralPath $original -Stream *` meldet Pfad nicht gefunden auf existierendem Langpfad; 13 weitere Planfälle nicht erreicht. Produktfehler hier nicht belegt. Korrekturcommit `51e011d318eb9d18f4f310fff5cee929d6be1ee8`: nur im fehlgeschlagenen Test unabhängige native Unicode-Streaminventarisierung über FindFirstStreamW/FindNextStreamW mit Extended-Pfad, EOF-Prüfung und FindClose; unveränderte Sollzahlen, Hauptstrom, ADS-Inhalte und F5-/Quellassertions. Keine Änderung an Produktcode oder anderen Testfällen. Bestehende Manager-/Registry-Zuordnung bleibt; GUI-Session-Runner blockiert den isolierten Filterselektor weiterhin ausdrücklich. Statisch geprüft, kein eigener Windows-/CI-Gegenlauf, GREEN offen; keine Gap-ID geschlossen, Release NO-GO. A11: nach Fast-forward nur `pwsh -NoProfile -File .\tools\release\tests\Invoke-IsolatedLongPaths.ps1 -Configuration Release -Scenario SavedUnicodeRecursiveIgnoreAds` (nicht erhöhte Testkonsole, alle Salamander-Instanzen geschlossen). Erst nach GREEN verbleibende nicht ausgeführte Release-Fälle und Debug-Regressionen.

**09.12.2026 – Isolierter GUI IgnoreAds-Gegenlauf GREEN (AUD-WORKER-0003/0005; A0-01 / UP-04 / UP-06 / QA-01 / QA-03 / MGMT-03).** Nutzerprotokoll: Fast-forward `af4d0e1f..15e7525f`, Remote-HEAD bei Auswertung `15e7525fcb4d86e4f544ddfbd103066f132bd80b`. Isolierter Release-x64-Neubau und `Invoke-IsolatedLongPaths.ps1 -Configuration Release -Scenario SavedUnicodeRecursiveIgnoreAds`, Exit 0, kein FAIL/SKIP, GUI-Zeit 4305 ms, 8 erfolgreiche Waits, Timingreport `e1b6640a660b4d72a523c6f3f6823b10.json`. Nicht erhöhter Benutzerkontext, GUID-Profil, verifiziertes Hauptfenster, Zielpanel 394 UTF-16-Einheiten. Native unabhängige Streaminventarisierung aus `51e011d3` erfolgreich: Hauptstrom plus zwei ADS vor F5, ausschließlich Hauptstrom im Ziel, Quell-ADS (gefüllt/leer) und exakte Streamanzahl unverändert. Unveränderte Baum-/Byte-/Filter-/Quellassertions und Clipboard-Cleanup GREEN. RED→GREEN des Fixturefehlers belegt; Produktcode unverändert. Zusammen mit vorherigem Lauf fünf von 18 Release-Planfällen belegt, 13 nicht ausgeführt. Lokaler HEAD nicht separat ausgegeben, kein eigener Windows-/CI-Lauf, keine Gap-ID geschlossen, Release NO-GO. A11: als nächste Regression ausschließlich verbleibende Release-Szenarien in ursprünglicher Manager-Reihenfolge (DirectoryStreams, ReadOnlyIndexing, TargetIdentity, SelfCopy, FileAttributesDefault/Preserve, DirectoryCompressionDefault/Preserve, FileCompressionDefault/Preserve, SecurityDefault/Preserve, SavedUnicodeCopyFilter) über Invoke-IsolatedLongPaths.ps1, bei erstem FAIL stoppen; anschließend vollständige Debug-Filtergruppe und weitere vorgesehene Abnahme. Keine Produkt-/Test-/Runneränderung in diesem Nachweis.

**09.12.2026 – GUI DirectoryStreams Release RED (AUD-WORKER-0003/0005; A0-01 / UP-04 / UP-06 / QA-01 / QA-03 / MGMT-03).** Nutzerprotokoll: Fast-forward `15e7525f..e44214ea`, Remote-Ausgangs-HEAD `e44214ea41f7f517528f768fe20025bd96bb2214`; erster der 13 verbliebenen Fälle SavedUnicodeRecursiveDirectoryStreams (Fall 006/018) FAIL, weitere zwölf nicht ausgeführt. Isolierter Release-x64-Neubau, GUID-Profil, nicht erhöht; F5-Baumkopie, exakte Bäume/Bytes, Quellintegrität sowie gefüllter/leerer ADS am ersten Quell- und Zielverzeichnis GREEN. `Get-Item -LiteralPath $path -Stream *` Zeile 288 meldet am existierenden langen Zielverzeichnis Pfad nicht gefunden; vollständiges ADS-Inventar und weitere ADS-Prüfungen nicht erreicht. GUI 4257 ms, 8 erfolgreiche Waits, Timingreport `48877f8e6dd74ebfbd50038e2c76e97c.json`; Clipboard-Cleanup GREEN. Kein Produktfehler nachgewiesen. Korrektur `6b5449768c5a59d2a4db4b5d5ac4e14691e5d19d`: ausschließlich in diesem fehlgeschlagenen Test beide Streaminventarisierungen auf bereits in IgnoreAds GREEN verifizierten unabhängigen nativen W-Helper umgestellt; Hauptstromfilter auf native Schreibweise `::$DATA` angepasst, unveränderte Anzahl-, Byte-, Baum- und Quellassertions. Keine Produktänderung, kein anderer Test geändert. Manager/Registry/isolierter Runner unverändert passend, Session-Runner blockiert Filtergruppe ausdrücklich. Statisch geprüft, Windows-GREEN für Verzeichnisstreams noch offen; keine Gap-ID geschlossen, Release NO-GO. A11: nach Fast-forward nur `pwsh -NoProfile -File .\tools\release\tests\Invoke-IsolatedLongPaths.ps1 -Configuration Release -Scenario SavedUnicodeRecursiveDirectoryStreams` (alle Salamander-Instanzen schließen, nicht erhöhte Konsole); nach GREEN zwölf verbleibende Release-Fälle, dann Debug-Gruppe.

**09.12.2026 – Verlustfreie Dokumentationskonsolidierung (A12; keine Änderung an Produkt, Tests oder Build).** Nutzerauftrag: Wartungs-/Audit-/Testdokumente dauerhaft straffen und bei jeder Pflege selbstständig kompakt halten. Beginn auf HEAD `af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d`, tatsächlicher Parent-Stand `c0f7ea2363079d14f677d90a7b77a70787a1888d` nach 10 zwischenzeitlichen Commits; deren Testcode und neue RED/GREEN-Nachweise bleiben erhalten. Historische Originale der sieben bearbeiteten Dokumente sowie die vier fortgeschriebenen Originale werden per bestehender Git-Blob-ID unverändert gesichert; alle 35 Gap-IDs und zentralen Audit-Karten, Prioritäten und Zustände bleiben erhalten; Detailverträge werden bedarfsgerecht nach Fachbereich geladen. A0–A11 bleiben als ursprünglicher Dateipräfix unverändert, Masterprompt und AGENTS.md unverändert. Keine Gap-ID geschlossen, kein neuer Laufzeitnachweis, Release NO-GO. Statische Struktur-/Identitätsprüfung vor und nach Commit; Windows-/PowerShell-Gegenlauf nicht selbst ausgeführt. Nächster Schritt unverändert laut Übergabe.

<a id="nachweis-2026-12-09-directory-streams-green"></a>

**09.12.2026 – Isolierter GUI DirectoryStreams-Gegenlauf GREEN (AUD-WORKER-0003/0005; A0-01 / UP-04 / UP-06 / QA-01 / QA-03 / MGMT-03).** Nutzerprotokoll: Fast-forward `e44214ea..c0f7ea23`, Teststand `c0f7ea2363079d14f677d90a7b77a70787a1888d` (lokaler HEAD nicht separat ausgegeben); Remote bei Auswertung nach zwischenzeitlicher A12-Konsolidierung `a4798ea362f93075b17659624661955aebecc5ad`, nur Dokumentation/Anforderung 12 geändert. `Invoke-IsolatedLongPaths.ps1 -Configuration Release -Scenario SavedUnicodeRecursiveDirectoryStreams`: isolierter x64-Neubau, Exit 0, kein FAIL/SKIP, GUID-Profil, nicht erhöht, GUI 4416 ms, 8 erfolgreiche Waits, Timingreport `227f09ba830b424daa1eb93510455554.json`. Native Streaminventarisierung aus `6b544976` bestätigt gefüllte und leere ADS samt exakten Bytes und Anzahl an allen drei Quell-/Zielverzeichnispaaren (Wurzel, tiefer Unicode-Langpfad, leeres Verzeichnis) sowie regulären Datei-ADS; Baum-/Byte-/Quellassertions und Clipboard-Cleanup GREEN. Fixture-RED→GREEN belegt. Produktcode unverändert, keine neue Test-/Runneränderung, kein eigener Windows-/CI-Lauf. Release-Filtergruppe kumulativ 6/18 GREEN; zwölf nicht ausgeführt. Keine Gap-ID geschlossen, Release NO-GO. A11: Restfälle 007–018 in Manager-Reihenfolge gemäß [Übergabe](Arbeitsstand-und-Uebergabe.md), bei erstem FAIL stoppen; anschließend Debug-Filtergruppe.

## Vorlage für zukünftige Einträge

Datum, Auftrag, betroffene AUD-/Gap-IDs, Ausgangs-/Test-SHA, Befund/Ursache, Entscheidung, betroffene Dateien, reale Tests (Befehl, Umgebung, Ergebnis/Exit, Log/Hash), Restrisiken und nächster Schritt. Offene Abnahme nicht aus statischer Prüfung schließen; Verweise statt Kopien in anderen Dokumenten. A12 bei jedem Pflegevorgang anwenden.
