# Querschnitt des Code-Audits

> Historische Grundlagen, Kontext und zusätzliche technische Verträge. Status und weitere Nachweise über den [Aufgabenindex](../Code-Audit-und-Massnahmenkatalog-5.2.md) und die [Originalfassung](../archiv/2026-12-09-af4d0e1f/Code-Audit-und-Massnahmenkatalog-5.2.md).

> A12, zweite Konsolidierung: Alle historischen Querschnittsabschnitte einschließlich Architekturverträge und Prüfumfang sind [byteidentisch archiviert](../archiv/2026-12-09-ea52c776/audit-details/Querschnitt.md). Der folgende Abschnittsindex erhält die Einstiegspfade; die einzelnen Quellen nur bei Bezug lesen. Aktuelle Aufgaben und Status ausschließlich mit HEAD und den Einzelkarten abgleichen.

## Aktueller Auditstand auf bf51d3a6

[Vollständiger Originalabschnitt, Zeilen 5–18](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L5-L18).

## Historischer Erstbericht auf 8c136b61

[Vollständiger Originalabschnitt, Zeilen 19–26](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L19-L26).

## Nachweise nach dem ersten Audit

[Vollständiger Originalabschnitt, Zeilen 27–60](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L27-L60).

## Grundlage und Änderungsverlauf

[Vollständiger Originalabschnitt, Zeilen 61–77](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L61-L77).

## Abdeckung und Methode des Erstberichts

Historischer Quellstand; nicht als heutiger Prüfstand interpretieren.


> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L311-L320)

**4.954 inventarisierte Pfade, 1.771.436 Textzeilen.** Semantisch belegt sind 6.318 physische Textzeilen (0,357 %), darunter 4.336 C/C++-, Header-, C#- oder Pascal-Zeilen einschließlich Testcode und 3.975 solcher Zeilen in Produktquellen unter `src/`. 27 Dateien sind vollständig und 79 teilweise semantisch geprüft. 11 Binärressourcen wurden anhand von Format, Inhalt und Referenz geprüft. 4.837 weitere Dateien haben keinen semantischen Prüfstatus über die Inventarisierung hinaus. Diese Kennzahlen betreffen Quellenlektüre, nicht ausgeführte Testabdeckung.

Das [Dateiverzeichnis](../audit-5.2/Dateiabdeckung.tsv) zählt Pfade des geprüften Produktstands. Jedes Git-Objekt wurde nach Größe eingelesen und als Git-Blob erneut gehasht. Pfadsätze von rekursivem Git-Baum und Index stimmen überein. Die erste Zeile der TSV ist der Spaltenkopf. Textzeilen zählen physische LF-begrenzte Zeilen einschließlich etwaiger letzter Zeile ohne LF. UTF-16 mit BOM wurde vor der Zählung dekodiert. Binärerkennung nutzt Format, NUL- und Steuerbytes. Kategorieangaben kombinieren Rolle und Pfad, die Einordnung der Drittanbieterherkunft und der tatsächlich aktiv gebauten Dateien ist bei ungesichteten Dateien vorläufig. Ein Ressourcenverweis und vollständiges Dekodieren eines PNG zählen nur zur angegebenen Binärprüfung.

Semantische Bereiche stammen aus der Lektüre von Implementierung, Aufrufstellen, Tests und den konkreten Gegenproben. Bei einer neuen Quell-SHA wurden nur nachweislich unveränderte Inhalte übernommen oder Bereiche neu geprüft. Die Bereiche je Datei sind vereinigt. Das verhindert Doppelzählung, wenn mehrere Befunde dieselbe Funktion betreffen. Ein korrektes Blob, eine Suchübereinstimmung, ein Parsing- oder Build-Erfolg vergibt keine semantischen Zeilen. Für verbleibende Bereiche stehen der exakte Pfad und die offene Prüfung in der TSV. Das Feld Grenze beschreibt die Aussagekraft. Neue Auditdateien gehören zum späteren Dokumentationscommit und damit außerhalb des geprüften Produktbaums.

**Weitere Prüfdurchgänge.** Für jede nächste Komponente zuerst Dokumentation und zugehörige 5.0-Implementierung lesen, dann im Arbeitsbereich alle Dateiabschnitte bis zu Aufrufstellen, Besitzübergängen, Fehlerpfaden und Tests prüfen. Für funktionale Befunde Positiv- und Negativkontrollen trennen. Nach der Erstdiagnose die Kette entgegen der Aufrufrichtung bis zum Ursprung kontrollieren. Erst anschließend eine neue ID oder zusätzliche Evidenz an einer bestehenden ID eintragen. Vor dem Wechsel zu einem anderen Blob alle betroffenen Bereiche erneut abgleichen.

---

## Architektur und Anforderungen

Historischer Quellstand; nicht als heutiger Prüfstand interpretieren.


> [Originalabschnitt](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L321-L337)

| Anforderung | Datenfluss, vorhandener Nachweis, wesentliche Restprüfung |
| --- | --- |
| A0 | Hauptfenster und Panels verarbeiten Win32-Kommandos. Sprachressourcen, Accelerator-Tabellen und konfigurierte Viewer/Editoren legen den sichtbaren Ablauf mit fest. Der lokale UI-Vertrag verglich 107 Dialoge, vier Acceleratorgruppen und 89 ursprüngliche Bindungen mit der Baseline. 5.0-Upgrade, Dialogabläufe, Fokus, kontextsensitive Menüs und Registry-Persistenz benötigen reale Vergleiche. |
| A1/A2 | Das Disk-Panel führt eine W-Identität, während alte Panel- und SDK-Verträge schmale Namen verwenden. Panel → Viewer, Panel → Worker und Archivlistung → Aktionsziel müssen jeweils bis zum letzten Zugriff verfolgt werden. Der Worker bindet Namens-Tokens in einem Scope an die Pfadpaare des Auftragsskripts. `OpenRaw` validiert den geöffneten Handle vor dem Kürzen, F6 reserviert ein neues Ziel und beschränkt Schreib-/Delete-Sharing an der Quelle. UNC/SMB, ADS, physische Volumes, konkurrierende Änderungen, Reparse Points, ausgewählte Zeilen und Rücknahme über den vollständigen Ablauf bleiben Abnahmeaufgaben. |
| A3 | `src/vcxproj/salamand.sln`, .vsconfig und Property-Sheets steuern VS 2026. 85 aktive C++-Projektverweise im Metadatentest, 33 Plugin-Hauptprojekte mit vier Build.0-Zuordnungen. .vsconfig verlangt v143 14.44 mit ATL und SDK 26100. Das Hauptprojekt nennt WindowsTargetPlatformVersion 10.0 und stdcpplatest. Gemeinsame Debug-/Release-Properties setzen dynamische Debug-/Release-CRT, einzelne Hilfsprogramme haben eigene statische CRT-Einstellungen. Die PR-Buildmatrix kompiliert Win32/x64 in Debug/Release mit Warnungen als Fehler. Der lokalen Deklarationsprüfung fehlt ein zugehöriger Vierfach-Binärlauf am Audit-HEAD. |
| A4 | `manage.cmd` sucht pwsh, reicht Argumente und Exitcode durch. `tools/Manage-Salamander.ps1` wählt Update, Buildmodus, Testaktionen und Setup. `Test-RunCollection.ps1` sammelt Ergebnisse, geplante Auslassungen und erforderliche SKIPs. Im Sammelmodus wird vor Setup bilanziert. Geprüfte Registry umfasst 93 Quellen (79 Automatic, 7 Helper, 4 ArtifactValidator, 3 OptIn), 34 automatische Optionen und 20 Scope-Einträge. Native Teilfälle, aktive Desktop-Voraussetzungen und optionale Plugin-/Papierkorbtests müssen im Bericht sichtbar bleiben. |
| A5 | Paketpipeline baut oder übernimmt Varianten, kompiliert Hilfe, erzeugt Staging, gleicht SPL-Bestand und Hashes ab, prüft direkte Imports, erzeugt Archive und Setup. CI extrahiert, prüft das interne Manifest, testet den Installer auf dem Runner und verifiziert das heruntergeladene öffentliche Artefakt. Indirekte DLL-Ladungen, unvorinstallierte Codecs, Portable-Start, Installation, Upgrade und Deinstallation auf sauberer Windows-11-VM bleiben eigene Gates. |
| A6 | `IDD_FIND` → `CFindDialog` → Auftragsdaten und Worker → Trefferliste → Anzeige oder Aktion. Originale Advanced-/Regex-Controls sind vorhanden. Suchwurzeln und Ignore-Regeln besitzen unterschiedliche Speicher- und Konvertierungsgrenzen. Historische Dialogmatrizen belegen nur die ausgeführten Szenarien. Plugin-FS, EFS, nahe der Pfadgrenze, Abbruch, parallele Dialoge und Ergebnisaktionen erfordern gesonderte Nachweise. |
| A7 | Panel-F3 → optional ausgehandelte W-Viewer-Tabelle → PictView-Thread → WIC-Decoder und Bitmap-Präsentation. Codec-Liste, sechs F3-Hostformate, Langpfad-Paneltest und Grenzen sind im Viewer-Abschnitt aufgeschlüsselt. Thumbnail-Lifetime, Animation, EXIF/Farbe, historische Bearbeitung und der Find-F3-Einstieg sind nur teilweise untersucht. |
| A8 | Die Originaldatei enthält A8 ausdrücklich. Ein Testfehler erfordert eine Diagnose am geprüften Produktvertrag. Beim Entfernen der zwei genehmigten Demo-Projekte waren feste Sollzählungen von 35 auf 33 zu ändern. Eine vollständig geprüfte Geschichte sämtlicher Teständerungen liegt nicht vor. |

**Weitere Systemgrenzen.** `src/plugins1.cpp` und die SDK-Header vermitteln zwischen Host, geladenem Modul und dessen Callbacks. Archiv-, Dateisystem-, SafeFile-, Menü- und Viewer-Schnittstellen benötigen je eigene Besitz- und Namensverträge. Shell-Verben, Drag-and-drop und Zwischenablage laufen zusätzlich über COM/OLE. `src/shellsup.cpp` publiziert für Find eine vorbereitete Dateiauswahl. Registry-Konfiguration und Upgrade liegen unter anderem in `src/mainwnd2.cpp`. Shell-Erweiterung, `salopen`, `salspawn`, temporäre Extraktion, Thumbnail-/Icon-Cache sowie Diagnose mit WER brauchen jeweils eigene Prüfungen von Prozessgrenzen, Lebensdauer und Beendigung. Die vollständige Karte aller Aufrufer dieser Komponenten steht aus.

**Dokumentationswidersprüche.** Im Kopf des Abnahmeplans standen noch November-24-Nachweise, obwohl spätere Abschnitte November-25-Läufe führen. Alte Formulierungen zu ausschließlich geplanten ZIP-Gruppen sowie zur fehlenden Panel-W-Integration beziehen sich auf frühere SHAs. Die Übergabe vermischte in der Kopfzeile „letzter Windows-Lauf“ mit „letzter Paketlauf“. Für aktuelle Entscheidungen sind Zeit, Variante, Kommando und SHA zusammen erforderlich. In den Startdateien wird A8 nun ausdrücklich mitgelesen.

---

## Prüfungen und Grenzen am Auditstand

[Vollständiger Originalabschnitt, Zeilen 113–132](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L113-L132).

## Reihenfolge und Übergabe

[Vollständiger Originalabschnitt, Zeilen 133–164](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L133-L164).

## Kern und ursprünglicher Suchdialog

[Vollständiger Originalabschnitt, Zeilen 165–176](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L165-L176).

## Clipboard – Stand des vorhandenen Abnahmepunkts FIND-04 / QA-03

[Vollständiger Originalabschnitt, Zeilen 177–192](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L177-L192).

## Dateiübertragung zwischen Volumes im UTF-16-F6-Pfad

[Vollständiger Originalabschnitt, Zeilen 193–209](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L193-L209).

## Ausführung und offene Abnahme

[Vollständiger Originalabschnitt, Zeilen 210–226](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L210-L226).

## SDK-103, Viewer-Auswahl und PictView

[Vollständiger Originalabschnitt, Zeilen 227–236](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L227-L236).

## Geprüfte Verträge und Grenzen

[Vollständiger Originalabschnitt, Zeilen 237–245](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L237-L245).

### WIC-Formatmatrix auf diesem Quellstand

[Vollständiger Originalabschnitt, Zeilen 246–263](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L246-L263).

## Pluginbestand und Migrationsverträge

[Vollständiger Originalabschnitt, Zeilen 264–271](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L264-L271).

## Was im Quellbaum tatsächlich vorhanden ist

[Vollständiger Originalabschnitt, Zeilen 272–320](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L272-L320).

## Fortsetzung

[Vollständiger Originalabschnitt, Zeilen 321–328](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L321-L328).

## Inhalt und Herkunft der Release-Pakete

[Vollständiger Originalabschnitt, Zeilen 329–338](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L329-L338).

## Lebensdauer von pluginverwalteten temporären Kopien

[Vollständiger Originalabschnitt, Zeilen 339–346](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L339-L346).

## F6-Worker und benannte NTFS-Datenströme

[Vollständiger Originalabschnitt, Zeilen 347–354](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L347-L354).

## Plugin-Initialisierung und Vollregression

[Vollständiger Originalabschnitt, Zeilen 355–382](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L355-L382).

## Paketprüfung auf bf51d3a6

[Vollständiger Originalabschnitt, Zeilen 383–398](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L383-L398).

## Erhaltene Audit-Querverweise

<a id="aud-mgmt-0001"></a>

- [AUD-MGMT-0001](AUD-MGMT-0001.md#aud-mgmt-0001) · [historischer Anker](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L161).

<a id="aud-find-0001"></a>

- [AUD-FIND-0001](AUD-FIND-0001.md#aud-find-0001) · [historischer Anker](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L173).

<a id="aud-view-0001"></a>

- [AUD-VIEW-0001](AUD-VIEW-0001.md#aud-view-0001) · [historischer Anker](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L260).

<a id="aud-test-plugin-0001"></a>

- [AUD-TEST-PLUGIN-0001](AUD-TEST-PLUGIN-0001.md#aud-test-plugin-0001) · [historischer Anker](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L317).

<a id="aud-pkg-0001"></a>

- [AUD-PKG-0001](AUD-PKG-0001.md#aud-pkg-0001) · [historischer Anker](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L335).

<a id="aud-cache-0001"></a>

- [AUD-CACHE-0001](AUD-CACHE-0001.md#aud-cache-0001) · [historischer Anker](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L343).

<a id="aud-worker-0001"></a>

- [AUD-WORKER-0001](AUD-WORKER-0001.md#aud-worker-0001) · [historischer Anker](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L351).

<a id="aud-gui-0001"></a>

- [AUD-GUI-0001](AUD-GUI-0001.md#aud-gui-0001) · [historischer Anker](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L379).

<a id="aud-shell-0001"></a>

- [AUD-SHELL-0001](AUD-SHELL-0001.md#aud-shell-0001) · [historischer Anker](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/Querschnitt.md?plain=1#L397).

