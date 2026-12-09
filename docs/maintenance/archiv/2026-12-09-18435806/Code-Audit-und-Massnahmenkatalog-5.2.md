# Open Salamander 5.2 – Code-Audit und Maßnahmenkatalog

> Konsolidierter Stand: 09.12.2026, Ausgangs-HEAD `af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d`. Alle historischen Originale sind byteidentisch im [Archivindex](archiv/INDEX.md) erhalten. Kein neuer Laufzeitnachweis, keine Statusaufwertung. A12 regelt die laufende verlustfreie Pflege.


> Aktueller GUI-Filter-Release-Nachweis: 6/18 GREEN (IgnoreAds und DirectoryStreams Fixture-RED→GREEN, letzter Teststand `a4798ea3`), zwölf Fälle offen; kein Gap geschlossen. [Journalnachweis](Entwicklungsjournal.md#nachweis-2026-12-09-a12-directory-streams); beide Dokumentationsprüfungen PASS; nächster Schritt in der [Übergabe](Arbeitsstand-und-Uebergabe.md).

Der folgende Aufgabenindex übernimmt Rang, Zustand und Komplexität ohne Aufwertung. Zustandsangaben sind mit aktueller Karte, jüngeren Fundstellen und tatsächlichem HEAD abzugleichen. Die Audit-Karten sind fachlich verbindliche Arbeitsgrundlage; zweite A12-Konsolidierung: direkt die betroffene Einzelkarte lesen und fortschreiben. Die bisherigen Themenpfade/ID-Anker sind Gruppenindizes. Historische Quellbelege nur bei Bezug über die exakten Archiv-Fundstellen nachladen; der Index ersetzt ihre Lektüre bei betroffener ID nicht. [Querschnitt](audit-details/Querschnitt.md) enthält Methoden, Architektur, Erstbericht und übergreifende Verträge. [Abnahmeplan](Testluecken-und-Abnahmeplan-5.2.md) ist der führende Gap-Tracker; [Übergabe](Arbeitsstand-und-Uebergabe.md) bestimmt den nächsten Schritt.

## Aufgabenindex am aktuellen Auditstand

| ID | Aufgabe | Rang | Zustand | Komplexität |
| --- | --- | --- | --- | --- |
| [AUD-MGMT-0001](#aud-mgmt-0001) | Einzelaufruf meldet nach erforderlichem GUI-SKIP erfolgreichen Abschluss | P1 | IMPLEMENTED_UNVERIFIED | STANDARD |
| [AUD-TEST-0001](#aud-test-0001) | Kontinuitätsprüfung erkennt das Fehlen von A8 nicht | P2 | VERIFIED | SIMPLE |
| [AUD-CI-0001](#aud-ci-0001) | Vorprüfung am Entwicklungsbranch führt die tatsächliche Test-Registry nicht aus | P2 | IMPLEMENTED_UNVERIFIED | SIMPLE |
| [AUD-ARCH-0001](#aud-arch-0001) | Optionalen Archiv- und Auswahlvertrag für exakte Namen spezifizieren | P1 | OPEN | EXPERT_REQUIRED |
| [AUD-FIND-0001](#aud-find-0001) | Explizite Suchwurzel verliert ein abschließendes Leerzeichen | P1 | VERIFIED | STANDARD |
| [AUD-FIND-0003](#aud-find-0003) | Eigentum und Synchronisierung der Ignore-Regeln absichern | P1 | IMPLEMENTED_UNVERIFIED | ADVANCED |
| [AUD-FIND-0002](#aud-find-0002) | Ignore-Regeln durch Eingabe, Persistenz und Vergleich als UTF-16 führen | P1 | IMPLEMENTED_UNVERIFIED | ADVANCED |
| [AUD-FIND-0004](#aud-find-0004) | Focus File bindet das Trefferverzeichnis an ANSI | P1 | IMPLEMENTED_UNVERIFIED | STANDARD |
| [AUD-VIEW-0001](#aud-view-0001) | Abgelehnter SDK-103-Viewer bleibt als Auswahl erhalten | P1 | IMPLEMENTED_UNVERIFIED | STANDARD |
| [AUD-VIEW-0002](#aud-view-0002) | Fehlender optionaler Export beendet die automatische W-Viewer-Suche | P1 | IMPLEMENTED_UNVERIFIED | STANDARD |
| [AUD-TEST-PICTVIEW-0001](#aud-test-pictview-0001) | W-Viewer aus Find und Verhalten mehrerer Kandidaten absichern | P2 | READY | STANDARD |
| [AUD-SDK-0001](#aud-sdk-0001) | W-Viewer im ursprünglichen Find-Ergebnis verwenden | P1 | VERIFIED | ADVANCED |
| [AUD-PLUGIN-PICTVIEW-0001](#aud-plugin-pictview-0001) | Optionaler W-Export und Kopie des Pfads im Viewerthread | P1 | SUPERSEDED | ADVANCED |
| [AUD-PLUGIN-PICTVIEW-0002](#aud-plugin-pictview-0002) | WIC-Thumbnails übergehen die gespeicherte Bildgrößengrenze und Vorschauoption | P1 | IMPLEMENTED_UNVERIFIED | STANDARD |
| [AUD-PLUGIN-PICTVIEW-0003](#aud-plugin-pictview-0003) | Thumbnail-Abbruch wird erst nach vollständiger WIC-Dekodierung geprüft | P1 | IMPLEMENTED_UNVERIFIED | ADVANCED |
| [AUD-PLUGIN-PICTVIEW-0004](#aud-plugin-pictview-0004) | WIC-Viewer ignoriert gespeichertes JPEG-AutoRotate | P1 | IMPLEMENTED_UNVERIFIED | STANDARD |
| [AUD-PLUGIN-PICTVIEW-0005](#aud-plugin-pictview-0005) | Eingebettete ICC-Profile im WIC-Decoder berücksichtigen | P1 | IMPLEMENTED_UNVERIFIED | ADVANCED |
| [AUD-PLUGIN-PICTVIEW-0006](#aud-plugin-pictview-0006) | GIF-Teilbilder, Disposal und Verzögerungen berücksichtigen | P1 | IMPLEMENTED_UNVERIFIED | ADVANCED |
| [AUD-PLUGIN-PICTVIEW-0007](#aud-plugin-pictview-0007) | Originalfarben und Vollbild im WIC-Viewer übernehmen | P1 | IMPLEMENTED_UNVERIFIED | ADVANCED |
| [AUD-TEST-PLUGIN-0001](#aud-test-plugin-0001) | ZIP-Baselines gruppieren und 7z/Renamer funktional absichern | P2 | READY | STANDARD |
| [AUD-PLUGIN-7Z-0001](#aud-plugin-7z-0001) | Fehlerhafte Eintragszahl/Strukturmetadaten und unvollständiges Listing nicht als Erfolg melden | P1 | IMPLEMENTED_UNVERIFIED | STANDARD |
| [AUD-PLUGIN-ZIP-0001](#aud-plugin-zip-0001) | ZIP-Listing verliert den Namen bereits im zentralen Verzeichniseintrag | P1 | OPEN | ADVANCED |
| [AUD-PLUGIN-7Z-0002](#aud-plugin-7z-0002) | W-Archivlisting/-Extraktion teilweise umgesetzt; Recovery und W-Mutationen verbleiben | P1 | OPEN | ADVANCED |
| [AUD-PLUGIN-REN-0001](#aud-plugin-ren-0001) | Batch-Renamer benötigt einen exakten W-Schnappschuss der Auswahl | P1 | IMPLEMENTED_UNVERIFIED | ADVANCED |
| [AUD-PLUGIN-REN-0012](audit-5.2/Renamer-Regeln.md#aud-plugin-ren-0012) | Überlauf einer Regex-Gruppenreferenz kann einen falschen Capture adressieren | P1 | IMPLEMENTED_UNVERIFIED | STANDARD |
| [AUD-PKG-0001](#aud-pkg-0001) | Release-Positivliste und tatsächlichen VM-Lieferumfang abnehmen | P0 | IMPLEMENTED_UNVERIFIED | ADVANCED |
| [AUD-PKG-0002](#aud-pkg-0002) | Wiederverwendete Buildoutputs sind keinem Quellstand zugeordnet | P1 | IMPLEMENTED_UNVERIFIED | ADVANCED |
| [AUD-PKG-0003](#aud-pkg-0003) | Internes Paketmanifest zählt ältere Setup-Dateien mit | P1 | IMPLEMENTED_UNVERIFIED | STANDARD |
| [AUD-CACHE-0001](#aud-cache-0001) | Fehlgeschlagene Benachrichtigung blockiert weitere Bereinigungsaufträge | P2 | IMPLEMENTED_UNVERIFIED | STANDARD |
| [AUD-WORKER-0001](#aud-worker-0001) | Das Ziel ohne Stream-Unterstützung kann trotz benannter Quelldatenströme freigegeben werden | P0 | IMPLEMENTED_UNVERIFIED | STANDARD |
| [AUD-WORKER-0002](#aud-worker-0002) | Permanentes rekursives Unicode-Löschen umgeht Originalfortschritt und Worker | P1 | IMPLEMENTED_UNVERIFIED | ADVANCED |
| [AUD-WORKER-0003](#aud-worker-0003) | Synchrones Unicode-F5 berücksichtigt gespeicherte Filter und Kopieroptionen nicht | P1 | OPEN | ADVANCED |
| [AUD-WORKER-0004](#aud-worker-0004) | Synchrones Cross-Volume-F6 hat eine abweichende Quellfreigabe | P0 | IMPLEMENTED_UNVERIFIED | ADVANCED |
| [AUD-WORKER-0005](#aud-worker-0005) | Unicode-F6-Worker muss ein vorgefundenes Ziel auch vor Metadatenänderung und Löschung schützen | P0 | IMPLEMENTED_UNVERIFIED | STANDARD |
| [AUD-GUI-0001](#aud-gui-0001) | WIC-Fehlerdiagnose meldet historische PictView-Helfer als fehlend | P2 | IMPLEMENTED_UNVERIFIED | SIMPLE |
| [AUD-SHELL-0001](#aud-shell-0001) | Auswahl an SalOpen pro Start unveränderlich übergeben | P1 | IMPLEMENTED_UNVERIFIED | ADVANCED |
| [AUD-ARCHIVER-0001](#aud-archiver-0001) | Externe Archiver ohne schmale Befehlszeilenkopie starten | P1 | OPEN | ADVANCED |

Historische Verteilung des Erstkatalogs nach Priorität: P0 2, P1 15, P2 6, P3 0, P4 0. Nach Beweislage: CONFIRMED_RUNTIME 3, CONFIRMED_STATIC 10, REQUIREMENT_GAP 6, TEST_GAP 4. Nach Komplexität: ADVANCED 10, EXPERT_REQUIRED 1, SIMPLE 3, STANDARD 9. Historisch abgelöste Karten sind im Index gesondert markiert.

## Audit-Karten – stabile Einstiegspunkte

<a id="aud-mgmt-0001"></a>

## AUD-MGMT-0001 – Einzelaufruf meldet nach erforderlichem GUI-SKIP erfolgreichen Abschluss

[AUD-MGMT-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-MGMT-0001.md#aud-mgmt-0001).

<a id="aud-test-0001"></a>

## AUD-TEST-0001 – Kontinuitätsprüfung erkennt das Fehlen von A8 nicht

[AUD-TEST-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-TEST-0001.md#aud-test-0001).

<a id="aud-ci-0001"></a>

## AUD-CI-0001 – Vorprüfung am Entwicklungsbranch führt die tatsächliche Test-Registry nicht aus

[AUD-CI-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-CI-0001.md#aud-ci-0001).

<a id="aud-arch-0001"></a>

## AUD-ARCH-0001 – Optionalen Archiv- und Auswahlvertrag für exakte Namen spezifizieren

[AUD-ARCH-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-ARCH-0001.md#aud-arch-0001).

<a id="aud-find-0001"></a>

## AUD-FIND-0001 · Explizite Suchwurzel verliert ein abschließendes Leerzeichen

[AUD-FIND-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-FIND-0001.md#aud-find-0001).

<a id="aud-find-0003"></a>

## AUD-FIND-0003 · Eigentum und Synchronisierung der Ignore-Regeln absichern

[AUD-FIND-0003: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-FIND-0003.md#aud-find-0003).

<a id="aud-find-0002"></a>

## AUD-FIND-0002 · Ignore-Regeln durch Eingabe, Persistenz und Vergleich als UTF-16 führen

[AUD-FIND-0002: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-FIND-0002.md#aud-find-0002).

<a id="aud-view-0001"></a>

## AUD-VIEW-0001 – Abgelehnter SDK-103-Viewer bleibt als Auswahl erhalten

[AUD-VIEW-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-VIEW-0001.md#aud-view-0001).

<a id="aud-view-0002"></a>

## AUD-VIEW-0002 – Fehlender optionaler Export beendet die automatische W-Viewer-Suche

[AUD-VIEW-0002: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-VIEW-0002.md#aud-view-0002).

<a id="aud-test-pictview-0001"></a>

## AUD-TEST-PICTVIEW-0001 – W-Viewer aus Find und Verhalten mehrerer Kandidaten absichern

[AUD-TEST-PICTVIEW-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-TEST-PICTVIEW-0001.md#aud-test-pictview-0001).

<a id="aud-sdk-0001"></a>

## AUD-SDK-0001 – W-Viewer im ursprünglichen Find-Ergebnis verwenden

[AUD-SDK-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-SDK-0001.md#aud-sdk-0001).

<a id="aud-plugin-pictview-0001"></a>

## AUD-PLUGIN-PICTVIEW-0001 – Optionaler W-Export und Kopie des Pfads im Viewerthread

[AUD-PLUGIN-PICTVIEW-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PLUGIN-PICTVIEW-0001.md#aud-plugin-pictview-0001).

<a id="aud-test-plugin-0001"></a>

## AUD-TEST-PLUGIN-0001 – ZIP-Baselines gruppieren und 7z/Renamer funktional absichern

[AUD-TEST-PLUGIN-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-TEST-PLUGIN-0001.md#aud-test-plugin-0001).

<a id="aud-plugin-7z-0001"></a>

## AUD-PLUGIN-7Z-0001 – Fehlgeschlagene Ermittlung der Eintragszahl meldet ein leeres erfolgreiches Listing

[AUD-PLUGIN-7Z-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PLUGIN-7Z-0001.md#aud-plugin-7z-0001).

<a id="aud-plugin-zip-0001"></a>

## AUD-PLUGIN-ZIP-0001 – ZIP-Listing verliert den Namen bereits im zentralen Verzeichniseintrag

[AUD-PLUGIN-ZIP-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PLUGIN-ZIP-0001.md#aud-plugin-zip-0001).

<a id="aud-plugin-7z-0002"></a>

## AUD-PLUGIN-7Z-0002 – Von der Engine gelieferter W-Name wird vor der Panelübergabe verengt

[AUD-PLUGIN-7Z-0002: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PLUGIN-7Z-0002.md#aud-plugin-7z-0002).

<a id="aud-plugin-ren-0001"></a>

## AUD-PLUGIN-REN-0001 – Batch-Renamer benötigt einen exakten W-Schnappschuss der Auswahl

[AUD-PLUGIN-REN-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PLUGIN-REN-0001.md#aud-plugin-ren-0001).

<a id="aud-pkg-0001"></a>

## AUD-PKG-0001 – Release-Positivliste und tatsächlichen VM-Lieferumfang abnehmen

[AUD-PKG-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PKG-0001.md#aud-pkg-0001).

<a id="aud-cache-0001"></a>

## AUD-CACHE-0001 – Fehlgeschlagene Benachrichtigung blockiert weitere Bereinigungsaufträge

[AUD-CACHE-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-CACHE-0001.md#aud-cache-0001).

<a id="aud-worker-0001"></a>

## AUD-WORKER-0001 – Das Ziel ohne Stream-Unterstützung kann trotz benannter Quelldatenströme freigegeben werden

[AUD-WORKER-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-WORKER-0001.md#aud-worker-0001).

<a id="aud-gui-0001"></a>

## AUD-GUI-0001 – WIC-Fehlerdiagnose meldet historische PictView-Helfer als fehlend

[AUD-GUI-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-GUI-0001.md#aud-gui-0001).

<a id="aud-shell-0001"></a>

## AUD-SHELL-0001 – Auswahl an SalOpen pro Start unveränderlich übergeben

[AUD-SHELL-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-SHELL-0001.md#aud-shell-0001).

<a id="aud-archiver-0001"></a>

## AUD-ARCHIVER-0001 – Externe Archiver ohne schmale Befehlszeilenkopie starten

[AUD-ARCHIVER-0001: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-ARCHIVER-0001.md#aud-archiver-0001).

<a id="aud-worker-0002"></a>

## AUD-WORKER-0002 – Permanentes rekursives Unicode-Löschen umgeht Originalfortschritt

[AUD-WORKER-0002: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-WORKER-0002.md#aud-worker-0002).

<a id="aud-worker-0003"></a>

## AUD-WORKER-0003 – Synchrones Unicode-F5 berücksichtigt gespeicherte Filter und Kopieroptionen nicht

[AUD-WORKER-0003: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-WORKER-0003.md#aud-worker-0003).

<a id="aud-worker-0004"></a>

## AUD-WORKER-0004 – Synchrones Cross-Volume-F6 hat eine abweichende Quellfreigabe

[AUD-WORKER-0004: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-WORKER-0004.md#aud-worker-0004).

<a id="aud-worker-0005"></a>

## AUD-WORKER-0005 – Unicode-F6-Worker schützt belegte Ziele erst vollständig nach der ersten Zielöffnung

[AUD-WORKER-0005: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-WORKER-0005.md#aud-worker-0005).

<a id="aud-plugin-pictview-0002"></a>

## AUD-PLUGIN-PICTVIEW-0002 – WIC-Thumbnails übergehen die gespeicherte Bildgrößengrenze und Vorschauoption

[AUD-PLUGIN-PICTVIEW-0002: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PLUGIN-PICTVIEW-0002.md#aud-plugin-pictview-0002).

<a id="aud-plugin-pictview-0003"></a>

## AUD-PLUGIN-PICTVIEW-0003 – Thumbnail-Abbruch wird erst nach vollständiger WIC-Dekodierung geprüft

[AUD-PLUGIN-PICTVIEW-0003: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PLUGIN-PICTVIEW-0003.md#aud-plugin-pictview-0003).

<a id="aud-plugin-pictview-0004"></a>

## AUD-PLUGIN-PICTVIEW-0004 – WIC-Viewer ignoriert gespeichertes JPEG-AutoRotate

[AUD-PLUGIN-PICTVIEW-0004: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PLUGIN-PICTVIEW-0004.md#aud-plugin-pictview-0004).

<a id="aud-find-0004"></a>

## AUD-FIND-0004 – Focus File bindet das Trefferverzeichnis an ANSI

[AUD-FIND-0004: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-FIND-0004.md#aud-find-0004).

<a id="aud-pkg-0002"></a>

## AUD-PKG-0002 – Wiederverwendete Buildoutputs sind keinem Quellstand zugeordnet

[AUD-PKG-0002: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PKG-0002.md#aud-pkg-0002).

<a id="aud-pkg-0003"></a>

## AUD-PKG-0003 – Internes Paketmanifest zählt ältere Setup-Dateien mit

[AUD-PKG-0003: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PKG-0003.md#aud-pkg-0003).

<a id="aud-plugin-pictview-0005"></a>

## AUD-PLUGIN-PICTVIEW-0005 – Eingebettete ICC-Profile im WIC-Decoder berücksichtigen

[AUD-PLUGIN-PICTVIEW-0005: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PLUGIN-PICTVIEW-0005.md#aud-plugin-pictview-0005).

<a id="aud-plugin-pictview-0006"></a>

## AUD-PLUGIN-PICTVIEW-0006 – GIF-Teilbilder, Disposal und Verzögerungen berücksichtigen

[AUD-PLUGIN-PICTVIEW-0006: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PLUGIN-PICTVIEW-0006.md#aud-plugin-pictview-0006).

<a id="aud-plugin-pictview-0007"></a>

## AUD-PLUGIN-PICTVIEW-0007 – Originalfarben und Vollbild im WIC-Viewer übernehmen

[AUD-PLUGIN-PICTVIEW-0007: Befund, Ursachen, Maßnahmen, RED/GREEN, Restrisiken und Quellen](audit-details/AUD-PLUGIN-PICTVIEW-0007.md#aud-plugin-pictview-0007).

Die bereits ausgelagerte Karte [AUD-PLUGIN-REN-0012](audit-5.2/Renamer-Regeln.md#aud-plugin-ren-0012) bleibt an ihrem bisherigen Ort. Die historische Gesamtdokumentation liegt [unverändert im Archiv](archiv/2026-12-09-af4d0e1f/Code-Audit-und-Massnahmenkatalog-5.2.md).
