# Auditdetail – AUD-WORKER-0003

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-worker-0003); [Gruppenindex](WORKER.md#aud-worker-0003); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L189-L329), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/WORKER.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-worker-0003"></a>

## AUD-WORKER-0003 – Synchrones Unicode-F5 berücksichtigt gespeicherte Filter und Kopieroptionen nicht

> 09.12.2026: DirectoryStreams Release isoliert GREEN, 6/18 Filterfälle belegt; Status/Abnahmekriterien unverändert. [Journalnachweis](../Entwicklungsjournal.md#nachweis-2026-12-09-directory-streams-green).

> Vollständige ursprüngliche Karte: [Zeilen 1494–1561](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1494-L1561). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**09.12.2026 – CopyAttributes/CopySecurity GUI GREEN:** 4/4 auf `f833e1d3` (Produktstand `600f71a1`), Debug/Release x64, kleine Einzel-/Mehrfachdateikopien, ACL- und Kollisionsschutz bestätigt. Weitere Worker-/Filter-/Clipboard- und vollständige Abnahme ausstehend; siehe Dokumentkopf. OPEN.

**09.12.2026 – Delta-Build GREEN:** Debug/Release x64 auf `ecf8be78`, Produktstand `600f71a1`, Standardregression zuvor 99/99. Reale Host-/Worker-GUI und übrige Abnahme ausstehend; siehe Dokumentkopf. OPEN.

**09.12.2026 – Worker-I/O-DACL GREEN:** Standardregression 99/99 auf `600f71a1`, Fall 095 mit unveränderten Assertions bestanden. Delta-Build, Host-/Worker-GUI und übrige Abnahme ausstehend; siehe Dokumentkopf. OPEN.

**09.12.2026 – Worker-I/O-DACL RED:** Standardtest Fall 095 auf `4d9bc3d8`, Exit 3. Produktkandidat ergänzt READ_CONTROL für DACL-Operationen am geprüften Handle, Tests und Identitätsschutz unverändert. Isolierter Windows-Gegenlauf ausstehend; siehe Dokumentkopf. OPEN.

**09.12.2026 – CopySecurity-Fixture GREEN:** `d817a6e3`, nativer Einzeltest Exit 0, alle unveränderten fachlichen Assertions erfolgreich. Standardregression und Host-/Worker-Abnahme noch offen. OPEN.

**09.12.2026 – CopySecurity-Fixture RED präzisiert:** SetSecurityInfo am ersten Quellverzeichnis liefert Win32 5 vor Produktaufruf; unabhängiger Fixture-Setter fordert zusätzlich GENERIC_READ an. Keine fachliche Teständerung oder Produktänderung; gezielter Windows-Gegenlauf ausstehend. OPEN.

**09.12.2026 – Standardtest 059 GREEN / CopySecurity-Fixture RED:** unabhängiger DACL-Setupfehler, genaue API/Objekt/Win32-Diagnose ergänzt, unveränderte fachliche Assertions und Produktcode; gezielter Gegenlauf ausstehend. OPEN.

**09.12.2026 – Verwandte Regressionen GREEN:** 45/45 PASS in drei nativen Einzeltests auf `726f9d36` (Produktstand `54e2d8a0`), je Exit 0. Standardtest und weitere Host-/Worker-Abnahme ausstehend; siehe Dokumentkopf. OPEN.

**09.12.2026 – Isolierter CopyAttrs-Gegenlauf GREEN:** 39/39 PASS auf `54e2d8a0`, Exit 0; alle vier früheren Archivbitfehler behoben. Verwandte Regressionen und vollständige Worker-Parität noch offen, siehe Dokumentkopf. OPEN.

**09.12.2026 – Isolierter RED / Teilkorrektur:** inneren Dateirename nur bei zu erhaltendem gelöschtem ARCHIVE vermeiden, Namensattribute nach Handle-Freigabe prüfen; Windows-GREEN ausstehend, siehe Dokumentkopf. OPEN.

**09.12.2026 – CopyAttrs-Gegenlauf RED:** Zusätzliche Archivbitabweichung 0x20 in allen vier CopyAttrs-Modi bestätigt; vorherige Korrektur unzureichend, nächster Gegenlauf gezielt nach A11, siehe Dokumentkopf. OPEN.

**09.12.2026 – Teilmaßnahme CopyAttrs-Archivbit:** Nutzer-Gegenlauf belegt GREEN für Test 054 und RED für Test 057; Archivbit nach innerem Rename vor Baumveröffentlichung wiederhergestellt, siehe Dokumentkopf. Windows-GREEN für Test 057 ausstehend; OPEN.

**09.12.2026 – Teilmaßnahme READONLY/NOT_CONTENT_INDEXED:** Standardtest RED, Produktkorrektur und zusätzlicher Gegenfall siehe Dokumentkopf; Windows-GREEN ausstehend, Auditstatus OPEN.

**08.12.2026 – Teilmaßnahme Zielcontainment:** Identitätsprüfung gegen sämtliche Quellverzeichnisse vor Staging, siehe Dokumentkopf; native Junction- und Realhost-Regression implementiert, nicht ausgeführt. Clipboard/Worker-Parität weiterhin OPEN.

**08.12.2026 – Teilmaßnahme CopySecurity:** siehe aktuellen Eintrag am Dokumentanfang; EFS und weitere Worker-Parität bleiben OPEN.

**08.12.2026 – Teilmaßnahme Dateikompression:** siehe aktuellen Eintrag am Dokumentanfang; EFS/ACL und weitere Worker-Parität bleiben OPEN.

**08.12.2026 – Teilmaßnahme Verzeichniskompression:** siehe aktuellen Eintrag am Dokumentanfang; rekursive Dateikompression und weitere Worker-Parität bleiben OPEN.

> Historischer identischer Nachweis: [Originaljournal, Zeile 2622](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2622).

> Historischer identischer Nachweis: [Originaljournal, Zeile 2620](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2620).

> Historischer identischer Nachweis: [Originaljournal, Zeile 2618](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2618).

> Historischer identischer Nachweis: [Originaljournal, Zeile 2616](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2616).

**08.12.2026 – Rekursive Unicode-F5-Verzeichniskopie: gespeicherte Verzeichnisänderungszeit (AUD-WORKER-0003, A0-01, UP-04, QA-01/03; A0/A1/A2/A4/A8/A10).** Nutzerauftrag Produktentwicklung samt automatisierten Tests fortsetzen, Windows-Testlauf erst nach Abschluss. Ausgangs-HEAD `744ef3f4ed4dddf0aef37442ae3ee6a4d93211bc`. Legacy-Referenz `fileswn6.cpp::BuildScriptDir/ocCopyDirTime`, `worker.cpp::DoCopyDirTime`: ausschließlich LastWrite, nach allen Kindoperationen. `fileswn8.cpp` reicht gespeichertes PreserveDirTime an `win32_unicode_clipboard_files.h` durch. Optionale Policy übernimmt LastWrite aus den geöffneten Quellidentitäten auf die neu angelegten Staging-Verzeichnisse, hält Kindhandles ohne DELETE-Sharing bis zur rückwärtigen Zeitübernahme, schreibt den Root-Zeitwert nach Identitätsprüfung vor dem No-Overwrite-Rename. Bei Fehler keine Erfolgsmeldung/Publikation; existierende Ziele und Quellen nicht verändert, Staging kann wie bisher zurückbleiben. Keine Zusage für Server, die LastWrite beim Rename ändern, oder gegen sämtliche konkurrierenden Manipulationen in der Create/Open- bzw. Handle-Freigabelücke. Ohne Option/Clipboard unverändert. Neuer separater nativer Test `unicode_tree_directory_time.cpp`: unabhängige unterschiedliche historische Zeiten, Unicode/Langpfad, Filter/SkipEmptyDirs, deaktivierte Option, ungefilterte Clipboard-Gegenprobe, Zielkollision und Quellbytes; neuer isolierter GUI-Fall `SavedUnicodeRecursiveFilterPreserveTime` ergänzt dieselben realen F5-Inventarassertions um unabhängige Zeitwerte. Registry/Manager/isolierter Runner und Session-Adapter-Blob/Blockierungsgrund aktualisiert; bestehende fachliche Assertions nicht verändert. Kein MSVC-/Windows-/GUI-/CI-Lauf, statischer Vertragsabgleich, IMPLEMENTED_UNVERIFIED. Rekursive Worker-Parität einschließlich ACL/Attribute/ADS/Speed/Idle, F6-Filter, große/gemischte Bäume, Kollisionsdialoge sowie Find-, Plugin-, Archiv- und PictView-Parität bleiben offen. Keine Gap-ID geschlossen, Produktentwicklung nicht abgeschlossen, Release NO-GO. Spätere Windows-Gates nach Auftrag: `manage.cmd --build-delta --test --test-gui-saved-unicode-copy-filter`; anschließend `manage.cmd --test-all`.

**08.12.2026 – Gespeicherte Namensmasken und Advanced-Kriterien für reguläre Unicode-F5/F6-Dateien (AUD-WORKER-0003/0005, A0-01, UP-04, QA-01; A0/A1/A2/A8/A10).** Fortsetzungsauftrag Produktentwicklung vor Testläufen. Produktcommit `9cd2a5eb05c0676fa224c0445a092831f3dffb25`: `fileswn8.cpp` übernimmt CopyMoveOptions einmal vor Bestätigung in einen privaten Kriterien-Schnappschuss. Der bisherige pauschale Filter-Ablehnungspfad für Unicode-Einzel-/Mehrfachdateien entfällt. Vorhandener `LegacyFindMasks`-Matcher kompiliert gespeicherte Maskengruppen ohne Find-Substring-Erweiterung, optional mit historischer #-Ziffernsemantik, und vergleicht den tatsächlichen UTF-16-Blattnamen (keine Alias-Maske); `CFilterCriteria::PrepareForTest/Test` prüft tatsächliche Attribute, Größe und LastWrite. Ausgeschlossene reguläre Dateien werden nicht eingeplant; keine Treffer ergeben eine informative Meldung ohne Schreibzugriff. Matching-Dateien werden nach Bestätigung erneut auf Identität und Kriterien geprüft; bei geänderter Eignung Abbruch vor Transfer. Größen-/Anzahlschwellen berücksichtigen nur passende Dateien. Worker erhält den gleichen gespeicherten Optionsstand; für alle W-F5-Batches (auch große) wird vorhandener No-Overwrite-/Zielidentitätsschutz aktiviert, passend zum angezeigten Versprechen. Einzeldatei-Großkopie behält bisherigen Überschreibdialog. Filter sind Schnappschuss bei Scriptaufbau, kein fortlaufender Lock der Metadaten bis zur späteren Worker-Ausführung. Eingabe/Persistenz der Transfermasken weiterhin ACP, nicht mit der bereits breiten Find-Maske verwechseln; rekursive Verzeichnisfilter, vollständiger Original-Copy/Move-Dialog und übrige F6-Optionsparität bleiben Produktlücken. Statischer Quell-/Diffabgleich mit BuildScriptMain, CCriteriaData und CMaskGroup; kein MSVC-/Windows-/GUI-/CI-Lauf, keine Test-/Runneränderung. Der vorherige Ausschlussmasken-GUI-Nachweis bezog sich auf die damalige pauschale Ablehnung; das fachliche Soll bleibt unveränderte Quellbytes und keine ausgeschlossenen Ziele, nicht der historische Ablehnungstext. Später bestehende Tests unverändert ausführen und nur nach nachgewiesenem Testfehler korrigieren; zusätzliche Positiv-/Mischselektion, Advanced-/Ziffern-/Wildcard-/Langpfad- und Kollisionsregressionen fehlen. AUD-WORKER-0003 Teilmaßnahme reguläre Dateien IMPLEMENTED_UNVERIFIED, Gesamtparität und Gap-IDs offen; Release NO-GO, Produktentwicklung nicht abgeschlossen.

**08.12.2026 – Unicode-F5 berücksichtigt gespeicherte ACL-Option auch im kleinen Kopierpfad (AUD-WORKER-0003/0005, UP-04, A0-01, QA-01; A0/A1/A2/A8/A10).** Fortsetzungsauftrag Produktentwicklung vor Testläufen, Ausgangs-HEAD `1ecdf132396ab4e5ec4f0b10c45bbb23363e606a`. Quellabgleich `fileswn8.cpp` SavedUnicodeCopyRequiresWorker, Einzel-/Batch-Dispatch, `fileswn6.cpp` BuildScriptMain, `worker.cpp` PrepareUnicodeFileCopy/DoCopySecurity und `common/win32_worker_copy_io.h`. `7dd46d20b7a2bcfef0b8387370d0b2e4028a8c66` ergänzt CopySecurity als Worker-Grund in beiden F5-Pfaden, bei kleinem Auftrag bleibt der No-Overwrite-Schutz einschließlich später Zielkollision bestehen. Zielvolume wird bei gespeicherter ACL-Option am W-Verzeichnishandle abgefragt; vorhandene lokalisierte Originalfrage bei fehlenden persistenten ACLs, nur ausdrückliches Ja erlaubt Transfer ohne ACL; unklare Volumeabfrage bricht ab. Die Scriptvorbereitung prüft erneut das Zielvolume, wenn ACLs angefordert sind; F6-Volumenpolitik bleibt unverändert. W-ACL-Adapter verwendet GetSecurityInfo/SetSecurityInfo am gleichen zuvor anhand Handleinformationen validierten regulären Dateiobjekt statt separater namensbasierter Prüfung und Mutation. Keine Reparsepunkte, keine Quellmutation, kein Zugriff auf eine vorgefundene oder ersetzte geschützte Zielidentität; bestehender Legacy-A-Adapter unverändert. Nur die jeweils für ACL-Operation notwendigen Rechte, kein zusätzliches FILE_READ_ATTRIBUTES wegen bestehender temporärer Owner-Recovery-DACL. Reale Zugriffs-/Inheritance-Semantik und Owner-Recovery auf Windows sind noch nachzuweisen. Kein Anspruch auf atomare Gesamtoperation: übrige namensbasierte Metadaten-/Cleanup-Zugriffe und nicht identitätsgebundene große überschreibende F5-Ziele bleiben gesonderte Risiken. Keine Test-/Registry-/Runneränderung, kein MSVC-/Windows-/GUI-/CI-Lauf; vorhandener worker_copy_io-Test prüft bereits W-DACL-Zugriff, unabhängige ACL-/Owner-/Group-/Inheritance-/Kollisions-/Nicht-ACL-Volume- und CopySecurity-GUI-Fälle sowie Gegenläufe bleiben offen. AUD-WORKER-0003 bleibt OPEN für Unicode-Masken/erweiterte Filter, ACL-Teilmaßnahme IMPLEMENTED_UNVERIFIED; keine Gap-ID geschlossen. Produktentwicklung wird fortgesetzt, Release NO-GO.

> Historischer identischer Nachweis: [Originaljournal, Zeile 2298](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2298).

> Historischer identischer Nachweis: [Originaljournal, Zeile 2290](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2290).

> Historischer identischer Nachweis: [Originaljournal, Zeile 2282](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2282).

> Historischer identischer Nachweis: [Originaljournal, Zeile 2274](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2274).

> Historischer identischer Nachweis: [Originaljournal, Zeile 2246](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2246).

**P1 · CONFIRMED_STATIC · OPEN · ADVANCED · A0/A1/A2/A8/A10 · A0-01, UP-04, QA-01.** Geprüfter Quellstand `2f20520d66184ec6f5361d03833ba8364a0228c1`.

- **Befund.** `FilesAction` verzweigt bei langen oder schmal nicht exakt darstellbaren Pfaden vor dem Originaldialog auf die W-Pfade. In den einfachen Einzeldatei- und Batch-Zweigen gelangen die typisierten Pfade direkt zu `TryCopyUnicodeFileNoOverwrite`. Erst die Hintergrundzweige lesen `CopyMoveOptions`, schirmen gespeicherte Masken und erweiterte Filter ab und reichen unter anderem `IgnoreADS`, `CopyAttrs` und `CopySecurity` an den Worker. `CopyFileExW` im synchronen Zweig erhält nur den Schutz vor Überschreiben und die Identitätsprüfung. [Dispatch](https://github.com/Fla77y/Salamander/blob/2f20520d66184ec6f5361d03833ba8364a0228c1/src/fileswn8.cpp#L1554) · [Batch](https://github.com/Fla77y/Salamander/blob/2f20520d66184ec6f5361d03833ba8364a0228c1/src/fileswn8.cpp#L540) · [Einzeldatei](https://github.com/Fla77y/Salamander/blob/2f20520d66184ec6f5361d03833ba8364a0228c1/src/fileswn8.cpp#L853) · [Win32-Kopie](https://github.com/Fla77y/Salamander/blob/2f20520d66184ec6f5361d03833ba8364a0228c1/src/common/win32_unicode_file_ops.h#L261)
- **Auswirkung.** Gespeicherte Masken können in einem kleinen W-Auftrag ohne Prüfung bleiben. Der Worker würde dieselbe Konfiguration vor dem Start ablehnen. Beim F5-Kopieren kann der W-Kurzpfad die ausdrücklich gespeicherte Option zum Auslassen benannter Datenströme nicht übergeben. Vergleichbarer Vertrag im Originaldialog sind die aus `CopyMoveOptions` geladenen Vorgaben und die für `BuildScriptMain` aktivierten Kriterien. [Originaldialog](https://github.com/Fla77y/Salamander/blob/2f20520d66184ec6f5361d03833ba8364a0228c1/src/fileswn8.cpp#L1925) · [Legacy-Optionen](https://github.com/Fla77y/Salamander/blob/2f20520d66184ec6f5361d03833ba8364a0228c1/src/fileswn6.cpp#L1247)
- **Abnahme.** Isoliertes Profil mit gespeicherter Ausschlussmaske und geschütztem Kontrollziel verwenden. Einzeldatei und Mehrfachauswahl unter bzw. über der synchronen Grenze prüfen. Einen separaten Lauf mit `IgnoreADS` und einem eigenen Teststream hinzufügen. Dateiinventar, Streaminventar und Quellbytes unabhängig prüfen. Produktseitig die jeweils angewandte Kopierpolitik vor dem Dispatch vereinheitlichen. Die bisherigen F5-Positiv-/Abbruchtests charakterisieren Standardoptionen. Der neue Optionsfall wurde hier statisch geprüft und steht zur Ausführung aus.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L259; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-WORKER-0003](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L261-L329). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [62 historische Fundstelle(n), Originalzeilen 263–324](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L263-L324).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L328; kanonische ID-Anker im Gruppenindex. -->
