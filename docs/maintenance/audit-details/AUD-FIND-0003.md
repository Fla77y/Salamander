# Auditdetail – AUD-FIND-0003

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-find-0003); [Gruppenindex](FIND.md#aud-find-0003); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L48-L106), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/FIND.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-find-0003"></a>

## AUD-FIND-0003 · Eigentum und Synchronisierung der Ignore-Regeln absichern

> Vollständige ursprüngliche Karte: [Zeilen 475–512](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L475-L512). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**08.12.2026 – Angrenzender Ganzwortbefund bei FIND-04/05, IMPLEMENTED_UNVERIFIED.** Auf `3913dbdc49bd65a1c508ed9c7af5b718f13ba336` adressierten die vier Ganzwortprüfungen der normalen und der Regex-Suche die 256-Werte-Tabelle mit `char`. Bei einem negativen Bytewert lag der Index außerhalb der Tabelle. Eine gemeinsame Abfrage verwendet jetzt einen vorzeichenlosen Byteindex und erhält die bisherigen Grenzen und die Sonderregel für Unterstriche. Zwei automatische Modusprüfungen verwenden die aktuelle Windows-ANSI-Klassifikation und vergleichen die erwarteten Ergebnisdateien. Laufzeit-, Locale- und Regex-Weiterentwicklung bleiben offen.

**08.12.2026 – Angrenzender Abbildungsfehler bei FIND-05, IMPLEMENTED_UNVERIFIED.** Auf `f936b5bc3ad7d550a144e3d27c81445b20d980fa` sicherte `TestFileContent` nach fehlgeschlagenem `MapViewOfFile` den Fehlercode, ließ aber die Schleife bei unveränderter Position weiterlaufen. Sie endet jetzt mit dem ursprünglichen Fehlercode und erreicht den vorhandenen Freigabe- und Meldungspfad. Der isolierte Test-Build erzwingt am gültigen schreibgeschützten Mapping ausschließlich der vorgesehenen Unicode-Fixture den fehlerhaften Zugriff. Die Testmatrix erwartet danach den Treffer der nächsten Wurzel und genau einen Fehler im Originaldialog. Windows-Ausführung und weitere Worker-Fehlerinjektionen bleiben offen.

**08.12.2026 – Angrenzender Regex-Worker-Befund bei FIND-04/05, IMPLEMENTED_UNVERIFIED.** Auf `677116bb47cb1c01e535886626f18fee3c0f3fda` behandelte `TestFileContentAux` die Zeilengrenze von 10.000 Bytes auch mitten in einer nichtletzten Dateiabbildung wie deren Ende. Bei einem Fragment am Anfang konnte der nächste Aufruf dieselbe Position verwenden. Der Worker verarbeitet das begrenzte Fragment sofort und lässt nur unvollständige Zeilen am tatsächlichen Abbildungsende erneut abbilden. Die ursprüngliche Segmentierung langer Zeilen bleibt maßgeblich. Automatische Baseline-Erweiterung mit Unicode-Datei und beiden Trefferpositionen sowie Nichttreffer vorhanden. Windows-Ausführung, tatsächliche Abbildungsfehler und weitergehende Regex-Parität bleiben offen.

**08.12.2026 – Angrenzender Worker-Befund bei FIND-05, IMPLEMENTED_UNVERIFIED.** Auf `7c9cddefa976c192a6ca437a027aab5b8623a954` stellt der Worker normale und fehlerbedingte Fertigmeldungen als unmarkierten Stopptastenbefehl in die Warteschlange. Eine verspätete Meldung konnte dadurch den nächsten Worker stoppen. Eigener Abschlussnachrichtentyp mit laufbezogener Kennung; nur der aktuelle Suchlauf wird abgeschlossen. Die Join-Schleife kehrt nach verschachtelter Nachrichtenverarbeitung zurück, wenn ein anderer Suchlauf gestartet wurde. Der Originalbefehl der Stopptaste bleibt wirksam. Quellvertrag und deterministische GUI-Probe der verspäteten Meldung sind ergänzt; Laufzeitnachweis offen.

**08.12.2026 – Angrenzender Worker-Befund bei FIND-05, IMPLEMENTED_UNVERIFIED.** Auf `2951c28df3d43c4dabffc867fc7cb4a4b88e06a7` liest der Worker `CGrepData::StopSearch` während der Ausführung, während `CFindDialog::StopSearch` den gewöhnlichen BOOL-Wert schreibt. Der Flagzugriff ist nun atomar und verwendet Relaxed-Semantik für das eigenständige Signal. Die Fertigmeldung und der Join des Workerthreads bleiben für den Ergebniszustand maßgeblich. Quellvertrag und wiederholter Stop-/Neustartfall im Originaldialog sind ergänzt. Parallelfenster, Fehleraufbereitung im Worker und Unterbrechung innerhalb einer laufenden Dateioperation bleiben offene Nachweise.

**08.12.2026 – `65f222a0`.** Der direkte native Test der vollständigen Regel-Snapshots und der Legacy-Find-Quellvertrag bestanden erneut auf x86/x64 beziehungsweise in PowerShell. Tests paralleler Originaldialoge und der Fehleraufbereitung im aktiven Worker bleiben offen.

- [Historischer Eintrag: 05.12.2026 – Statusabgleich auf 5295096829b2cca1af02d5cc1c6aed0020fd4ae3. Der bisherige Status READY im Index stammt vom ursprünglichen Befund. Besitz und …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L64) — vollständigen Wortlaut bei Bezug lesen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1651](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1651).

| Merkmal | Wert |
|---|---|
| Vertrag | Laufzeitstabilität und konsistente Filter, A0/A6, FIND-05 |
| Einordnung | P1, nebenläufiger Zugriff auf veränderliche Daten, `CONFIRMED_STATIC`, `READY` |
| Umsetzung | `ADVANCED`, geschätzt 2–3 Entwicklungstage, etwa 5 Kerndateien, eigenständig vor AUD-FIND-0002 |

**Ursache und Nachweis.** Ein Suchdialog hat eine eigene Nachrichtenschleife. `StartSearch` startet einen weiteren Thread für `GrepData`. In diesem Worker liest `CFindIgnore::Prepare` die globale Instanz `FindIgnore` über `At(i)` und verwendet deren Eintrag über einen geliehenen Zeiger. Parallel kann der Ignore-Dialog seine private bearbeitete Liste mittels `GlobalIgnoreList->Load(IgnoreList)` übernehmen. Dieser Pfad zerstört erst alle bisherigen Einträge und kopiert dann einzeln. Der Logdialog hat einen weiteren Schreibzugang über `FindIgnore.AddUnique`. Die lokale Kopie ist erst *nach* ihrem Aufbau eigenständig. Die Bool-Variable `FindIgnoreInUse` wird vom Worker nicht geprüft. Der vorhandene `FindTextHistoryMutex` deckt ausschließlich die Textverläufe ab. Zusätzlich behandelt der Worker einen gescheiterten Kopiervorgang als fehlende Liste und sucht anschließend ohne Filter. Ein reproduzierter Absturz wird hier nicht behauptet. [Leser und Fehlerpfad](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/find.cpp#L2009) · [Kopie und Austausch](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/find.cpp#L535) · [Dialog-Übernahme](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/finddlg2.cpp#L1003)

**Implementierung und Abnahme.**

1. Für die Freigabe der Konfiguration eine besitzende Regelliste als Wert mit einem von den Verläufen getrennten Mutex kapseln (neu). Eine Funktion liefert eine konsistente vollständige Kopie oder einen expliziten Fehler. Kein ausgeliehener Eintragszeiger verlässt den geschützten Zugriff. Publikation erfolgt erst, wenn die vollständige neue Liste aufgebaut ist. Fehler lassen die vorige Liste gültig.
2. Alle globalen Übergänge einbeziehen. Das sind `src/find.cpp:22,2009–2024`, Bearbeiten in `src/finddlg1.cpp:3652–3662`, Laden/Übernehmen und Ergänzen in `src/finddlg2.cpp:975–1014,2094–2111` sowie Registry-Speichern/Laden in `src/mainwnd2.cpp:2128,3741`. Sperren nur für Zugriff bzw. Austausch der globalen Daten halten. UI-Aufrufe, Registry-I/O, `SendMessage`, Kompilieren der Regeln und Enumeration außerhalb ausführen. Den Bearbeitungsdialog über einen atomaren oder unter der gleichen Sperre geprüften Einzeldialogstatus öffnen und diesen auch im Fehlerpfad zurücksetzen. Die Eigenständigkeit der privaten Arbeitskopie und „Abbrechen“ erhalten.
3. Die Aktualisierungshäufigkeit bewahren. Heute liest der Worker einmal je Suchwurzel. Zu diesem Zeitpunkt jeweils eine unveränderliche Kopie nehmen, daraus die vorbereitete Liste erstellen und während dieser Wurzel weiterverwenden. Wenn der gültige Filterzustand nicht erstellt werden kann, die Wurzel mit sichtbarem Fehler auslassen. Eine absichtlich leere Liste bleibt ein gültiger Zustand.
4. Neue Tests an der Wertgrenze deterministisch ausführen. Zwei bekannte vollständige Zustände anlegen, A als Snapshot holen, B publizieren, dann die explizit festgehaltene Kopie A und den neuen Zustand B vergleichen. Kopier-/Vorbereitungsfehler über eine schmale injizierbare Fehlerstelle separat prüfen, alte gültige Konfiguration erhalten. Zwei reguläre Suchwurzeln mit aktivierter und deaktivierter Regel abdecken. Änderungen nur zwischen abgeschlossenen Snapshot-Operationen koordinieren. Fehler muss protokolliert sein, aus der übersprungenen Wurzel dürfen keine Treffer erscheinen. Keine Timing-Schleifen als Erfolgsnachweis.
5. Neue native Testquelle, falls angelegt, vor der Implementierung in den bestehenden nativen Runner und `tools/release/Test-Registry.json` aufnehmen. Bestehende Szenarien `Test-LegacyFindSavedOptionsAndIgnore` und `Test-LegacyFindUnicodeRootIgnore` behalten. `.\manage.cmd --test`, danach beide Legacy-Find-GUI-Varianten wie oben ausführen. Die Integration ist erst mit dokumentierten Debug-/Release-Läufen, auch für Abbruch/Fehler, überprüft.

**Grenze und Rücknahme.** Erst die Besitz-/Zugriffsverträge sichern. Die Unicode-Umstellung des Editors folgt getrennt. Bei Fehlern nur den abgegrenzten Synchronisationspatch rücknehmen. Änderungen der Laufzeitpriorität „explizite Wurzel geht vor“ sind außerhalb des Umfangs.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L86; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-FIND-0003](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L88-L106). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [12 historische Fundstelle(n), Originalzeilen 90–101](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L90-L101).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/FIND.md?plain=1#L105; kanonische ID-Anker im Gruppenindex. -->
