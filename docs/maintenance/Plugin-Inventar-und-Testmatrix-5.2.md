# Plugin-Inventar und Testmatrix für Salamander 5.2

[Abnahme UP-01](abnahme-details/UP-01.md#up-01) · [Technisches Audit](audit-5.2/Plugin-Matrix.md) · [Historisches Inventar](archiv/2026-12-13-9767ef61/Plugin-Inventar-und-Testmatrix-5.2.md)

## Quell- und Lieferumfang

Quellabgleich auf `9767ef61cabfd5de5060090af2e6ce728ead01d4`. Die [Solution](../../src/vcxproj/salamand.sln) und die [Release-Positivliste](../../tools/release/Release-Payload.tsv) führen dieselben 33 SPLs wie die folgende Tabelle. Jede SPL liegt vorgesehen unter `plugins/<modul>/<modul>.spl`. WinSCP ist ein zusätzlicher Quellordner ohne Solution-Projekt oder ausgelieferte SPL. Das mitgelieferte WinSCP-CHM ist eine Hilfedatei. `shared` enthält das SDK. DemoMenu und DemoPlug wurden vor der [Quellbaseline](../../tools/release/plugin-source-inventory-baseline.json) ausdrücklich entfernt.

Der aufgezeichnete Full-Rebuild mit Setup auf `218bec2ec1a39e85b57798ee25d803aa610fdb49` belegt 33 bytegleiche Build-/Staging-SPLs sowie 40 Sidecars je Debug/Release x64. Der Quellvergleich seitdem zeigt keine Änderungen an `src/` oder an der Release-Positivliste. Die Paketphase prüfte den extrahierten Release-Payload. Der spätere Prüfsummenlauf erfasste beide Release-Artefakte. [Full-Rebuild und Setup](Entwicklungsjournal.md#nachweis-2026-12-13-full-build-setup-green) · [Artefaktprovenienz](Entwicklungsjournal.md#nachweis-2026-12-13-artifact-provenance-green)

## SDK-Rollen und fachliche Abnahme

Die Hauptprojekte und ihre SDK-Einstiegspunkte liefern die Rollen. **Archiv L/E** steht für Panel-Listing und Extraktion, **Archiv M** für deklarierte Pack-/Mutationsfunktionen. **FS** steht für ein Plugin-Dateisystem, dessen reale Dienste über `GetSupportedServices` ermittelt werden. **Viewer**, **Thumbnail** und **Menü** bezeichnen die entsprechenden Host-Schnittstellen. **W** kennzeichnet die jeweilige optionale UTF-16-SDK-Tabelle. Weitere unmittelbare Schnittstellen sind für die Zeile nicht anwendbar, weil sie vom Plugin nicht angeboten werden. Funktionen, die der Host oder die Shell nach einer Übergabe ausführt, brauchen einen getrennten Beleg. Für Zeilen mit **offen** fehlt ein zugeordneter fachlicher UTF-16-/Langpfad-Nachweis.

Für jede Dateifunktion gelten die [Testdaten und Grenzfälle](Testluecken-und-Abnahmeplan-5.2.md#2-querschnittsmatrix-und-testdaten). Bei Archiv-L/E getrennt Unicode-Langpfad für Container, internen Namen und Extraktionsziel sowie exakte Namen, Zielbytes, beschädigte Eingabe und Kollision prüfen. Bei Archiv-M zusätzlich Originalbytes, Create/Add/Replace/Delete und Abbruch prüfen. Bei Viewern das tatsächliche Viewerfenster und den dargestellten Inhalt bzw. den Fehlernachweis prüfen. Bei FS-Diensten pro unterstützter Operation unabhängige Bestands- und Hashprüfungen im geeigneten Backend vorsehen. Seiteneffektfreie Fehler und Abbruch gehören zum jeweiligen Funktionsbeleg.

| Modul | SDK-Rolle und Operationen | Konkreter Funktionsfall bzw. belegter Teil |
| --- | --- | --- |
| 7zip | Archiv L/E und M, Menü, W-Archivlisting/-panel/-extraktion | Teilbelegt E1. Lange Unicode-Pfade im Panel und Extraktion, Kollision und Recovery. W-Mutationen und Archivtest-Menü offen. |
| automation | Dynamisches Menü, Skriptausführung und Hostobjekte | Offen. Skript mit Unicode-Auswahl öffnen und auf eigenem Dateibaum ausführen, Skriptfehler und Abbruch prüfen. |
| checksum | Menü für Prüfsummenberechnung und -verifikation | Offen. Unicode-Datei und langes Verzeichnis berechnen, Manifest erneut lesen, manipulierte Datei und unveränderte Nachbarbytes prüfen. |
| checkver | Menü und Konfiguration für Versionsprüfung | Offen. Deterministische lokale Antwort für Prüfung und Fehlerfall. Kernel-Dateioperationen sind für diese Rolle nicht anwendbar. |
| dbviewer | Viewer für CSV und DBF | Offen. Beide Formate über F3 auf Unicode-Langpfad öffnen, Feldinhalt und defekte Eingabe prüfen. |
| demoview | Viewer für DMV, BMV-Thumbnail, Menü für Bitmap aus Zwischenablage | Offen. DMV-Anzeige, BMV-Thumbnail und Clipboard-Bitmap getrennt prüfen. |
| diskmap | Menü für Speicherbelegung | Offen. Verschachtelten langen Unicode-Baum auswerten, Größen und Abbruch prüfen. |
| filecomp | Menü für Dateivergleich | Offen. Zwei Unicode-Langpfade vergleichen, identische und abweichende Inhalte prüfen. |
| folders | FS-Panel für Shell-Ordner, Navigation, Kontextmenü, Eigenschaften und Öffnen in der Shell | Offen. Shell-Ordner navigieren, exakte Unicode-Identität am Übergang zum Diskpanel prüfen. |
| ftp | FS-Panel und Menü für FTP/FTPS. Liste, Navigation, F5/F6, Löschen, Umbenennen, Anzeigen, Verzeichnisanlage und Attribute | Offen. Kontrollierter Server, Unicode-Rundtrip in beide Richtungen, kollidierende Namen und Verbindungsabbruch. |
| ieviewer | Viewer für Webdokumente einschließlich XML, MHT und Markdown | Offen. Lokale Dokumente inklusive Verweis auf Unicode-Nachbardatei, Darstellung und Fehlerrückgabe prüfen. |
| mmviewer | Metadaten-Viewer für Medien, Menü für HTML-Export | Offen. Metadaten auf Unicode-Langpfad anzeigen, HTML-Inhalt und Kollision beim Speichern prüfen. |
| nethood | FS-Panel für Netzwerkumgebung, Liste, Navigation und Kontextmenü | Offen. Kontrollierte Freigabe und Übergabe des exakten UNC-Pfads ans Diskpanel, Offline-Fall. |
| pak | Archiv L/E und M, Menü für Archivoptimierung | Offen. PAK-Fixture mit Packen, Extraktion, Löschen und Optimieren inklusive Gesamtinventar des Archivs. |
| peviewer | Viewer für PE-Dateien | Offen. Eigene PE-Fixture über F3 öffnen, erwartete Headerdaten und abgeschnittenes Image prüfen. |
| pictview | WIC-Viewer, Thumbnail-Schnittstelle, W-Viewer. Der Legacy-Menü-Getter liefert NULL. | Teilbelegt E2. Reale F3- und native WIC-Fälle, Thumbnail-Host/Abbruch und Legacy-Menüparität offen. |
| portables | WPD-FS-Panel für tragbare Geräte, Geräte-/Objektliste und Navigation | Offen. Kontrolliertes WPD-Gerät, exakte Ordneridentität und Abziehen während der Navigation prüfen. |
| regedt | FS-Panel für Registry, Liste, Navigation, Erstellen, Löschen, Umbenennen, Export/Move aus FS, Anzeigen, eigene Suche und Menü | Offen. Isolierter Testschlüssel, Unicode-Pfade, langer Schlüssel, Find/Export und Zugriff verweigert prüfen. |
| renamer | Menü für Batch-Umbenennung, Vorschau und Undo, W-Menü | Teilbelegt E3. Unicode-Namen, Baum, Vorschau, Namenskonflikte und Undo in bestehender Matrix. Vollständige Legacy-Regelparität und Varianten bleiben offen. |
| splitcbn | Menü für Split und Combine | Offen. Unicode-Datei aufteilen und bytegleich zusammenführen, fehlendes oder geändertes Teilstück und Zielkollision prüfen. |
| tar | Archiv L/E und Viewer für TAR und weitere Container | Offen. TAR und komprimierte TAR-Fixture, plus separate Viewerausgabe prüfen. |
| unarj | Archiv L/E für ARJ | Offen. ARJ-Fixture mit mehreren Einträgen und abgeschnittenem Archiv. |
| uncab | Archiv L/E für CAB | Offen. CAB-Fixture mit mehreren Einträgen und beschädigter Cabinet-Struktur. |
| unchm | Archiv L/E für CHM. Benutzerdefinierter Entpacker registriert, Panel-Zuordnung separat prüfen. | Offen. Gezielt CHM-Archivschnittstelle und Entpacker auslösen, HTML-Nutzdaten und unlesbare Inhalte prüfen. |
| undelete | FS-Panel, Liste, Navigation, View und Kopieren/Recovery aus dem Volume, Menü | Offen. Eigenes Testvolume/Volumeimage, exakt die ausgewählte eigene Datei wiederherstellen und ursprüngliches Medium unverändert prüfen. |
| unfat | Archiv L/E für FAT-Images | Offen. FAT-Image mit LFN und eindeutigen Nutzdaten, beschädigter Directory-Eintrag. |
| uniso | Archiv L/E und Viewer für optische Images, einschließlich ISO | Offen. ISO mit Joliet, exakte Namen und Daten, Inhaltsanzeige und abgeschnittenes Image. |
| unlha | Archiv L/E für LHA | Offen. LHA-Namenskodierung, reguläre Extraktion und fehlerhafte Prüfsumme. |
| unmime | Archiv L/E für MIME und weitere Mailformate | Offen. Unicode-Anhangname und Nutzdaten aus EML, fehlerhaftes Attachment und Zielkollision. |
| unole | Archiv L/E für OLE Compound Files | Offen. Unicode-Streamname in OLE-Fixture, Extraktion und beschädigter Compound-Header. |
| unrar | Archiv L/E für RAR mit UnRAR-Runtime | Offen. RAR4/5 im tatsächlichen Host extrahieren, Unicode-Namen, Verschlüsselung, falsches Passwort und Runtime-Identität prüfen. Loader-PASS allein belegt diese Fälle nicht. |
| wmobile | FS-Panel für Windows Mobile. Liste, Navigation, F5/F6, Löschen, Umbenennen, Anzeigen, Verzeichnisanlage und Attribute | Offen. Kontrolliertes RAPI-Gerät, Unicode-Rundtrip und Verbindungsverlust. |
| zip | Archiv L/E und M, Menü, W-Archivlisting/-panel/-extraktion/-delete/-create | Teilbelegt E4. W-Listing/F5, Datei-Create mit getrennten 442-Einheiten-Quell- und 447-Einheiten-Zielpfaden und Datei-Delete. W-Add [RED](Entwicklungsjournal.md#nachweis-2026-12-13-up-03-zip-add-red). W-Replace sowie Verzeichnisse, Mehrfachauswahl und weitere Mutations-/Menüparität offen. |

### Belegte Operationsgruppen

| Beleg | Ausgeführter Ausschnitt | Ergebnis und Referenz |
| --- | --- | --- |
| E1 | `--test-gui-7zip-host` im integrierten `--test-all`, x64 Debug/Release | PASS für registrierte Fälle auf `dc1375ef369e850a40de2e680c42bbf0a2fa692b`. [Lauf](Entwicklungsjournal.md#nachweis-2026-12-13-volltest-596) · [Grenzen](audit-details/AUD-PLUGIN-7Z-0002.md). |
| E2 | `--test-pictview` nativ Win32/x64 und registrierte F3-Hostfälle im integrierten `--test-all` x64 | Native Tests auf lokalem damaligem Korrekturstand vom 12.12. PASS, der Einzelnachweis weist keinen separaten Test-SHA aus. F3-Hostfälle im Volltest auf `dc1375ef369e850a40de2e680c42bbf0a2fa692b` PASS. [Nativ](Entwicklungsjournal.md#nachweis-2026-12-12-test-all) · [F3](Entwicklungsjournal.md#nachweis-2026-12-13-volltest-596). |
| E3 | `--test-gui-renamer` und native Renamer-Fälle im integrierten Volltest | Registrierte Hostfälle x64 Debug/Release PASS auf `dc1375ef369e850a40de2e680c42bbf0a2fa692b`. [Lauf](Entwicklungsjournal.md#nachweis-2026-12-13-volltest-596) · [Grenzen](audit-5.2/Renamer-Operationen.md). |
| E4 | `--test-gui-zip-host` und `--test-gui-zip-mutation` im integrierten Volltest, plus Session-Einzelfall | Registrierte Fälle Debug/Release x64 PASS auf `dc1375ef369e850a40de2e680c42bbf0a2fa692b`. Session UnicodeCreate Release x64 1/1 PASS auf Checkout `2f398fd4bf900010de7a45b5216629e4addb9fce`. [Volltest](Entwicklungsjournal.md#nachweis-2026-12-13-volltest-596) · [Session](Entwicklungsjournal.md#nachweis-2026-12-13-zip-session-green) · [Grenzen](audit-details/AUD-PLUGIN-ZIP-0001.md). [Langziel](Entwicklungsjournal.md#nachweis-2026-12-13-up-03-zip-create-langziel) · [Langquelle](Entwicklungsjournal.md#nachweis-2026-12-13-up-03-zip-create-langquelle) · [Optionsabbruch](Entwicklungsjournal.md#nachweis-2026-12-13-up-03-zip-create-abbruch) · [Kollision](Entwicklungsjournal.md#nachweis-2026-12-13-up-03-zip-create-kollision). |

## Reproduzierbare Bestandsprüfung

```powershell
pwsh -NoProfile -File .\tools\release\tests\Test-PluginCoverageInventory.ps1
pwsh -NoProfile -File .\tools\release\Invoke-PluginCoverageInventory.ps1
```

Der erste Aufruf testet Quellbaseline, synthetische Build-/Staging-Payloads, Negativfälle und Reports. Der zweite erfasst die Quellprojekte und erzeugt zwölf offene Operationsslots je Modul. Für echte Build-/Staging-Gleichheit `Invoke-PluginCoverageInventory.ps1` mit `-BuiltDirectory`, `-StagedDirectory`, `-RequireMatchingPayloads` und `-RequireSolutionPluginPayloads` ausführen. Für dieses Gate gehören Build und Stage zum selben nachgewiesenen Paketlauf.
