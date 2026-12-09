# Salamander 5.2 – Testlücken, Nachweise und Abnahmeplan

> Konsolidierter Stand: 09.12.2026, Ausgangs-HEAD `af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d`. Alle historischen Originale sind byteidentisch im [Archivindex](archiv/INDEX.md) erhalten. Kein neuer Laufzeitnachweis, keine Statusaufwertung. A12 regelt die laufende verlustfreie Pflege.


> Aktueller GUI-Filter-Release-Nachweis: 6/18 GREEN (IgnoreAds und DirectoryStreams Fixture-RED→GREEN, letzter Teststand `a4798ea3`), zwölf Fälle offen; kein Gap geschlossen. [Journalnachweis](Entwicklungsjournal.md#nachweis-2026-12-09-a12-directory-streams); beide Dokumentationsprüfungen PASS; nächster Schritt in der [Übergabe](Arbeitsstand-und-Uebergabe.md).

## 1. Zweck und Geltungsbereich

Einzige maßgebliche Gap-Liste; zweite A12-Konsolidierung: Jede Gap-ID hat eine direkt verlinkte Einzelkarte. Alte Themenpfade und ID-Anker bleiben als Gruppenindizes erreichbar. Historische Nachweislisten in den Originalen nur gezielt nachladen; neue Nachweise und Verträge in der betreffenden Einzelkarte pflegen, nicht im Gruppenindex. alle 35 bestehenden IDs, Prioritäten und Checkboxen unverändert. Die nachstehende Liste enthält den übernommenen Status sowie die zentralen Abnahmebedingungen; vollständige fachliche Detailverträge, zusätzliche Fälle und Belege sind unter jeder ID verlinkt und verbindlich zu lesen, wenn die ID bearbeitet wird. Keine Abnahme aus einem Teilnachweis ableiten. A0–A12 in [Anforderungen.md](../../Anforderungen.md), [AGENTS.md](../../AGENTS.md) und [Release-Gates](../../tools/release/Release-5.2-Gates.md) gelten unverändert bzw. ergänzend.

Historische Ausgangsbasis, globale M0/M1-Arbeitsfortschritte und vollständige Nachweisketten: [Originalplan](archiv/2026-12-09-af4d0e1f/Testluecken-und-Abnahmeplan-5.2.md); [Journal](Entwicklungsjournal.md), [Übergabe](Arbeitsstand-und-Uebergabe.md), [Audit](Code-Audit-und-Massnahmenkatalog-5.2.md).

### 1.2 Status- und Prioritätsregeln

- **OFFEN:** Testfall/Nachweis fehlt oder ist auf dem aktuellen Stand nicht belegt.
- **VORBEREITET:** Test liegt in einem nicht gemergten PR oder ist nur statisch geprüft.
- **BLOCKIERT:** Benötigte Umgebung, Voraussetzung, ABI- oder Produktentscheidung fehlt.
- **TEILBELEGT:** Einzelne Fälle sind ausgeführt; das Abnahmekriterium insgesamt fehlt.
- **BESTANDEN:** Alle für die ID definierten Fälle auf der angegebenen SHA,
  Konfiguration und Umgebung ausgeführt; Negativfälle und Nachweise dokumentiert.
- **P0:** Datenverlust, grundlegender Vertragsbruch oder Release-Blocker.
  **P1:** hoher Funktions-/Kompatibilitätsbedarf. **P2:** weitere Robustheit/Diagnostik.

Alle nachfolgenden Checkboxen sind **offen**, soweit nicht explizit anders
markiert. Ein vorbereiteter Test wird **nicht** allein durch Merge oder
erfolgreichen Build zu BESTANDEN. Testumgebungsfehler sind BLOCKIERT/FAIL,
nicht SKIP=PASS.

## 2. Querschnittsmatrix und Testdaten

Für jede relevante Dateioperation den jeweils anwendbaren Satz ausführen:

| Dimension | Minimale Testfälle |
| --- | --- |
| Zeichen / Identität | ASCII; CP1252 mit Umlaut; `東京`; nicht-ACP-Zeichen/Emoji; gleich aussehende oder durch ANSI-Best-Fit kollidierende Namen; kombinierende Zeichen; exakte UTF-16-Identität |
| Pfadlänge | Kurz; Gesamtpfad 259/260/263; kurzer Ordner + langer Dateiname; 255 UTF-16-Einheiten im einzelnen Namen; >260; 32.700 UTF-16-Einheiten, **wenn das Dateisystem/OS die Fixture zulässt** |
| Pfadart | Laufwerk, `\\?`-Laufwerkpfad, gültiger UNC-/SMB-Pfad, `\\?\UNC`-Pfad, unterschiedliche Laufwerke, Reparse Point/Junction; ungültige Device-/Dot-Segmente ablehnen |
| Inhalt / Größe | 0 B; 1 B; 16-/32-MiB-Grenzen; große Datei; binärer Inhalt/ADS, soweit vom konkreten Dateisystem unterstützt |
| Operation | Öffnen/Lesen, Anzeigen, Kopieren, Verschieben, Umbenennen, Löschen/Papierkorb, Suchen, Archivieren/Extrahieren, Clipboard/Editor/Shell, **je nach Modulvertrag** |
| Fehler | Bereits vorhandenes Ziel; Access Denied; gesperrte/geänderte Quelle; Abbruch; volles Volume; Offline-Netzwerk; fehlender Codec/Plugin; kaputtes Archiv/Bild; ungültige Namen |
| Korrektheit | Quell-/Ziel-SHA-256, Größe, Name, vollständiger Pfad, keine stille Trunkierung, keine Überschreibung ohne Zustimmung, unveränderte Nachbar-/Originaldateien; kontrollierter Cleanup |
| Laufzeit | Release/Debug und Win32/x64 **soweit unterstützt**; Windows-Codepage/Locale, LongPathsEnabled; realer GUI-Host, wo die Funktion GUI-/Plugin-gebunden ist |

**Sicherheit:** Ausschließlich GUID-eigene Wegwerf-Fixtures einsetzen.
Vor destruktiven Aktionen Eigentümerschaft, Pfad und unveränderte
Dateiidentität prüfen. Fremde Salamander-Prozesse nie automatisch beenden.
EFS, Papierkorb-Wiederherstellung, Netzlaufwerke, Plugin-Load, Installer und
VM-Snapshots bleiben ausdrücklich kontrollierte **Opt-in**-Prüfungen.
Bei nicht erstellbarer 32.700er-Fixture den Win32-Fehler protokollieren;
eine kürzere Fixture erfüllt den Grenzfall **nicht**.

**A10:** Alle noch rein manuellen Abnahmeszenarien automatisieren; fehlende Hardware, VM, Desktop, Dateisystem- oder andere erforderliche Voraussetzungen als BLOCKIERT/SKIP mit Grund, nie als PASS. Beide Test-Runner gemäß A4/A10 synchron halten. A11: bei FAIL zuerst isoliert.

## 3. A0 – Unveränderte Originalfunktionen und Benutzeroberfläche

### [ ] A0-01 – Vollständiger Legacy-Verhaltenskatalog (**P0**, TEILBELEGT)

- **Arbeit:** Version 5.0/Altverhalten gegen 5.2 inventarisieren;
  Charakterisierungstests je tatsächlich vorhandener Funktion; UI-Struktur,
  Dialogtexte und Tastaturbedienung nicht stillschweigend ändern.
- **Abnahme:** Jede relevante Alt-Funktion ist als erhalten und geprüft
  dokumentiert oder mit konkretem Defekt/Entscheidungsbedarf vermerkt.
  Beleg: Testfälle, Screenshots/Bedienprotokolle, Ausgangs- und Zielversion.

**Verbindliche Details und Nachweise:** [A0-01](abnahme-details/A0-01.md#a0-01). Aktueller F5-/Worker-Gegenlauf siehe [Übergabe](Arbeitsstand-und-Uebergabe.md). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] A0-02 – Einstellungen, Upgrade und persistierte Daten (**P1**, TEILBELEGT)

- **Fälle:** Gesicherte 5.0-Konfiguration; Unicode-Historien/Pfade;
  Suchfilter; Plugin-Einstellungen; Abbruch der Migration; Wiederstart und
  Rollback; 5.0-Daten bleiben unverändert.
- **Abnahme:** Alle definierten Einstellungen identisch oder verlustfrei
  migriert, keine alte Registry überschrieben; VM-Nachweis je Scenario.

**Verbindliche Details und Nachweise:** [A0-02](abnahme-details/A0-02.md#a0-02). Kein neuer Gap-Abschluss durch die Konsolidierung.

## 4. A1/A2 – Unicode und lange Pfade im gesamten Produkt

### [ ] UP-01 – Vollständiges Produktions-/Plugin-Inventar (**P0**, TEILBELEGT)

- **Arbeit:** Aus Solution/Projektdateien, gebauter `.spl`-Liste und
  Release-Manifest für **jedes** Modul Rolle, SDK-Schnittstelle,
  Dateisystem-/Archiv-/Viewer-Funktionen und benötigte Matrix erfassen;
  Quellverzeichnis allein ist kein Beweis für ein ausgeliefertes Plugin.
- **Abnahme:** Versionierte Matrix `Modul → Operationen → Fälle → Testergebnis
  → SHA/Log`; jedes ausgelieferte Modul erscheint darin, nicht anwendbare
  Operationen begründet. Kein reiner Export-/ABI-Test als End-to-End-PASS.

**Verbindliche Details und Nachweise:** [UP-01](abnahme-details/UP-01.md#up-01). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] UP-02 – Unicode-Plugin-/SDK-Grenzen (**P0**, BLOCKIERT/TEILBELEGT)

- **Fälle:** Nicht-ACP-Namen und Best-Fit-Kollisionen in List/Fokus/Öffnen/
  Copy/Move/Rename/Delete; valide Unicode-Namen durch Plugin-Roundtrips,
  auch bei gleichnamigen ANSI-Aliasen.
- **Abnahme:** Eindeutige UTF-16-Identität über den gesamten Aufrufweg oder
  nachweislich sichere, explizite Ablehnung **als noch offene A1-Abweichung**;
  für vollständige A1-Erfüllung ist eine kompatible Produktlösung plus
  positiver End-to-End-Test nötig. ABI- und Regressionstests ergänzen.

**Verbindliche Details und Nachweise:** [UP-02](abnahme-details/UP-02.md#up-02). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] UP-03 – Archive und externe/virtuelle Dateisysteme (**P0**, OFFEN)

- **Fälle:** Für jedes betroffene Archiv-/VFS-Plugin Dateien mit Unicode/
  langen Pfaden auflisten, öffnen, packen, entpacken, umbenennen und löschen;
  verschachtelte Archivpfade, Kollisionen, beschädigte Archive, Dateirechte,
  Cancel und Quellwechsel prüfen; Remote-Plugins zusätzlich Offline/Timeout.
- **Abnahme:** Byte-/Namensgleichheit beim Roundtrip, keine Trunkierung,
  keine Fehlzuordnung, keine ungefragte Zielüberschreibung; pro Plugin und
  Operation unabhängige reproduzierbare Protokolle. **Abhängig von:** UP-01.

**Verbindliche Details und Nachweise:** [UP-03](abnahme-details/UP-03.md#up-03). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] UP-04 – Kopieren/Bewegen über Volume- und Worker-Grenzen (**P0**, TEILBELEGT)

- **Fälle:** F5/F6 0/1/16/17/32/33 MiB, gleiches/anderes Volume,
  Unicode/Longpath, ADS soweit NTFS, gesperrte oder währenddessen
  veränderte Quelle, Abbruch, Zielkollision und Wiederaufnahme.
- **Abnahme:** SHA-256 von Quelle/Ziel; bei verweigerter Aktion bleiben
  Original und fremde Ziele unverändert; kein permanenter Datenverlust,
  keine unfertigen Stagingdateien. Cross-Volume-Fall ist bis zum
  Produktnachweis **OFFEN**, nicht durch Same-Volume-F6 abgedeckt.

**Verbindliche Details und Nachweise:** [UP-04](abnahme-details/UP-04.md#up-04). Aktueller F5-/Worker-Gegenlauf siehe [Übergabe](Arbeitsstand-und-Uebergabe.md). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] UP-05 – UNC/SMB, Reparse Points und Pfadnormalisierung (**P1**, TEILBELEGT)

- **Fälle:** Echte erreichbare UNC-Freigabe, `\\?\UNC`, Netzwerkfehler,
  Junction-/Symlink-Zyklen, Rechte, Pfadwechsel während Operation,
  ungültige Device-Namespaces und relative Dot-Segmente.
- **Abnahme:** Verlustfreie Pfadidentität, kein Ausbrechen aus test-eigenen
  Wurzeln, bounded recursion, korrekte Fehlermeldungen/kein Hängen;
  echter SMB-Nachweis getrennt vom rein synthetischen UNC-Pfadtest.

**Verbindliche Details und Nachweise:** [UP-05](abnahme-details/UP-05.md#up-05). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] UP-06 – Shell, Zwischenablage, externe Programme, Dateiattribute (**P1**, OFFEN)

- **Fälle:** Datei-Eigenschaften, Öffnen, Drag/Drop, Viewer/Editor,
  Copy Full Name/Path, Papierkorb, ADS, EFS, ACLs, alternierende
  Unicode-/ANSI-Codepages bei langen Resultaten.
- **Abnahme:** Exakte Identität oder kontrollierte Ablehnung; Rückkehr aus
  Shell/Editor ändert nie eine andere Datei; Originalbytes bei Fehlern
  unverändert. Vorhandene positive Einzeltests nicht doppelt zählen.

**Verbindliche Details und Nachweise:** [UP-06](abnahme-details/UP-06.md#up-06). Aktueller F5-/Worker-Gegenlauf siehe [Übergabe](Arbeitsstand-und-Uebergabe.md). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] UP-07 – Pfadgrenzwerte und Dateisystembedingungen (**P1**, TEILBELEGT)

- **Fälle:** 259/260/263, 255-Komponentenlimit, echte 32.700er-Pfade,
  Varianten mit und ohne LongPathsEnabled; NTFS/ReFS/SMB nur soweit
  relevant und tatsächlich vorhanden. UTF-16-Längen statt Codepoints.
- **Abnahme:** Jeder Wert gehört einer klaren positiven/negativen
  Erwartung; bei unmöglicher Fixture dokumentierter Environment-Blocker.
  Der positive 32.700er-GUI-Navigationstest **ersetzt nicht** FIND-01.

**Verbindliche Details und Nachweise:** [UP-07](abnahme-details/UP-07.md#up-07). Kein neuer Gap-Abschluss durch die Konsolidierung.

## 5. A3 – Vollständiger Visual-Studio-2026-Build

### [ ] BUILD-01 – Komplette Vierfach-Buildmatrix (**P0**, TEILBELEGT)

- **Fälle:** Clean-Checkout/Solution mit Win32/x64 × Debug/Release; alle
  zugehörigen Projekte/Plugins/Ressourcen/Help; Warnungen als Fehler,
  exakte Toolset-/SDK- und CRT-Abhängigkeiten protokollieren.
- **Abnahme:** Vier erfolgreiche Builds auf **demselben SHA** mit
  Binärinventar und Buildlogs, kein ausgelassenes Projekt. PR #14
  erweitert die CI-Matrix, ist aber nicht gemergt/auf Ziel-SHA verifiziert.

**Verbindliche Details und Nachweise:** [BUILD-01](abnahme-details/BUILD-01.md#build-01). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] BUILD-02 – CI-Gates und reproduzierbare Artefakte (**P1**, OFFEN)

- **Fälle:** Alle verpflichtenden PR-Workflows auf endgültigem Commit,
  native Tests x86/x64, Release-Paketerzeugung, Artefakt-Hashvergleich,
  Hilfedateien, Abhängigkeiten/CRT und fehlende Toolchain.
- **Abnahme:** Vollständige Actions-Run-IDs/Logs zum identischen SHA;
  kein grüner Check von älterem Commit als Release-Freigabe ausgeben.

**Verbindliche Details und Nachweise:** [BUILD-02](abnahme-details/BUILD-02.md#build-02). Kein neuer Gap-Abschluss durch die Konsolidierung.

## 6. A4 – manage.cmd und Teststeuerung

### [ ] MGMT-01 – Gesamter Update-/Build-/Test-/Setup-Ablauf (**P1**, OFFEN)

- **Fälle:** Autorisiert auf sauberem Test-Checkout
  `manage.cmd --update --build --test-all --setup`; zusätzlich
  `--build-clean`, Delta/Normal-Build und deren wiederholte Aufrufe.
- **Abnahme:** Eindeutiger Commit vor/nach Update, korrekte Reihenfolge,
  alle Outputs und Fehlercodes, keine nicht autorisierten Änderungen.
  `--update` nur nach ausdrücklicher Zustimmung.

**Verbindliche Details und Nachweise:** [MGMT-01](abnahme-details/MGMT-01.md#mgmt-01). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] MGMT-02 – Fehler- und Isolationsverhalten (**P1**, TEILBELEGT)

- **Fälle:** Vorhandene Salamander-Instanz, gesperrter Desktop, fehlendes
  MSVC/SDK, ungültige Parameter, fehlgeschlagener Worker, Unterbrechung,
  abweichender SHA, verlorenes Plugin; Clipboard/Temp/Registry-Snapshot.
- **Abnahme:** Nonzero-Exit, verständliche Diagnose, keine fremden Prozesse
  beendet, keine unbeabsichtigte Löschung, kontrolliertes Cleanup und
  keine gefälschten PASS-Meldungen.

**Verbindliche Details und Nachweise:** [MGMT-02](abnahme-details/MGMT-02.md#mgmt-02). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] MGMT-03 – Test-Registry gegen unbemerkte Auslassungen (**P2**, TEILBELEGT)

- **Fälle:** Neu registrierte automatische GUI-Szenarien werden durch
  `--test-all` erfasst; Opt-ins bleiben separat; fehlende Testskripte,
  unbekannte Parameter, doppelte Testregistrierung.
- **Abnahme:** Ein Regressionstest lässt die Pipeline bei Coverage-Drift
  fehlschlagen. Grundlage: `Expand-AutomatedTestActions` und
  `Invoke-IsolatedLegacyFind.ps1`.

**Verbindliche Details und Nachweise:** [MGMT-03](abnahme-details/MGMT-03.md#mgmt-03). Aktueller F5-/Worker-Gegenlauf siehe [Übergabe](Arbeitsstand-und-Uebergabe.md). Kein neuer Gap-Abschluss durch die Konsolidierung.

## 7. A5 – Release-7z/Setup/saubere VM

### [ ] PKG-01 – Vollständiges und byteidentisches Plugin-Paket (**P0**, TEILBELEGT)

- **Fälle:** Geändertes, fehlendes, zusätzliches oder an falscher Stelle
  befindliches Plugin; SHA-256 aller Module; ABI/Export-Prüfung.
- **Abnahme:** Stagingliste = Buildliste, SHA-256 je Modul gleich,
  alle Pflichtplugins enthalten; negative Regressionen erzwingen FAIL.
  Die Staging-/Plugin-Inventarprüfungen aus PR #14 und #16
  wurden in `bugfix/v5.2` integriert. Der kombinierte Windows-Lauf
  scheiterte noch vor der Paketphase an einem synthetischen
  Verzeichnis-Fixture; echte Paketabnahme steht aus.

**Verbindliche Details und Nachweise:** [PKG-01](abnahme-details/PKG-01.md#pkg-01). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] PKG-02 – Allowlist, Abhängigkeiten, Lizenzdateien (**P0**, TEILBELEGT)

- **Fälle:** Release-only-Manifest; verbotene `.pdb/.lib/.exp/.obj/.pch/
  .idb/.ilk/.tlog/.lastbuildstate`, Debug CRT, private Logs/Secrets;
  Vollständigkeit von EXE/DLL/SPL/Sprachen/Help/EXIF/THIRD_PARTY;
  rekursive PE-Dependencies, Lizenz-/Redistributionsrechte.
- **Abnahme:** Positive Allowlist und negative Fixturetests,
  unabhängig geladenes GitHub-Release-Artefakt und SHA-256-Matching;
  kein Blindvertrauen in lokales `dist`.

**Verbindliche Details und Nachweise:** [PKG-02](abnahme-details/PKG-02.md#pkg-02). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] PKG-03 – Saubere Windows-11-VM: portable Variante (**P0**, TEILBELEGT)

- **Fälle:** Frischer Snapshot ohne VS, Windows SDK oder separat
  installiertes VC++-Redist; heruntergeladenes finales 7z prüfen,
  entpacken/starten, F1-Hilfe, Plugins, F3 für BMP/PNG/JPEG/TIFF,
  Unicode/Langpfade, normal schließen, Event Viewer/DLL-Fehler prüfen.
- **Abnahme:** Vollständiger protokollierter PASS auf **exakten finalen
  Artefakthashes**. Eine CI-Runner-VM mit Entwicklerwerkzeugen zählt nicht.

**Verbindliche Details und Nachweise:** [PKG-03](abnahme-details/PKG-03.md#pkg-03). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] PKG-04 – Saubere VM: Installer, Deinstallation, Upgrade (**P0**, TEILBELEGT)

- **Fälle:** Separater frischer Snapshot; interaktive Installation,
  Verknüpfungen, Start/F1/F3/Plugins, vollständige Deinstallation;
  separater 5.0→5.2-Upgrade-/Rollback-Snapshot.
- **Abnahme:** Programmdateien/Shortcuts bereinigt; Benutzerdaten und
  fremde Installationen unberührt; alter Registry-Stand erhalten;
  Protokoll, Screenshots, OS-Build, Datum, SHA, Hashes.

**Verbindliche Details und Nachweise:** [PKG-04](abnahme-details/PKG-04.md#pkg-04). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] PKG-05 – Authenticode, rechtliche Freigabe, Public Artifact (**P0**, BLOCKIERT)

- **Fälle:** Signatur der finalen EXE/DLL/SPL/Setup **oder** ausdrücklich
  akzeptierte Veröffentlichung ohne Signatur; Lizenz- und Herkunftsprüfung;
  öffentliches ZIP enthält ausschließlich Release-7z, Release-Setup
  und `SHA256SUMS-Release.txt`.
- **Abnahme:** Dokumentierte Signing-/Redistribution-Entscheidung,
  validierte Signaturen bzw. offengelegter Unsigned-Status,
  sauberes finales Release-Manifest. Produkt-/Rechtsentscheidung
  kann kein automatisierter Test ersetzen.

**Verbindliche Details und Nachweise:** [PKG-05](abnahme-details/PKG-05.md#pkg-05). Kein neuer Gap-Abschluss durch die Konsolidierung.

## 8. A6 – Originaler Strg+F-Suchdialog

### [ ] FIND-01 – Echte 32.700-UTF-16-Suchtreffer (**P1**, TEILBELEGT)

- **Fälle:** Ergebnis aus 32.700-UTF-16-Pfad mit 255er-Unicode-Dateiname,
  Treffertext, negative Decoys, Resultat-/Clipboard-/Action-Identität.
- **Abnahme:** Tatsächlich erzeugte Fixture + Original-Legacy-Find
  findet exakt den Treffer; kein Ersatz durch reine Panel-Navigation;
  bei Umgebungsfehler dokumentierter BLOCKIERT-Status.

**Verbindliche Details und Nachweise:** [FIND-01](abnahme-details/FIND-01.md#find-01). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] FIND-02 – Positiver EFS-Fall (**P1**, TEILBELEGT)

- **Fälle:** Testeigene EFS-verschlüsselte Datei auf geeignetem Volume
  inklusive Key/Userzugriff; `EncryptedFixture` im ursprünglichen
  Legacy-Find; Attribute und Inhalt, Suchoptionen, Rechtefehler.
- **Abnahme:** Reale EFS-Fixture nachgewiesen, korrekte Suchtreffer und
  identische Bytes; fehlende EFS-Unterstützung nicht als PASS buchen.

**Verbindliche Details und Nachweise:** [FIND-02](abnahme-details/FIND-02.md#find-02). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] FIND-03 – Suche in Plugin-Dateisystemen (**P0**, OFFEN)

- **Fälle:** Originales Strg+F aus echten Plugin-Panels;
  Archive/Remote-VFS, Unicode/Longpath, Masken, Inhalt/Regex sofern
  unterstützt, Advanced/Filter, Abbruch, Resultatsaktionen.
- **Abnahme:** Legacy-Dialog bleibt erhalten; Plugin-Resultate exakt,
  keine A1/A2-Verletzung und keine unbemerkte ANSI-Umdeutung.
  Plugin-Fähigkeiten je Modul vorher spezifizieren; **UP-01/UP-02**.

**Verbindliche Details und Nachweise:** [FIND-03](abnahme-details/FIND-03.md#find-03). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] FIND-04 – Erweiterte Funktionen und Ergebnisaktionen (**P1**, TEILBELEGT)

- **Abnahme:** Relevante Legacy-Verhaltensmatrix mit positiven,
  negativen und kombinierten Fällen; GUI/A11y-Ergebnistext,
  Fokus und Shortcut-Treue; kein Ersatzdialog.

**Verbindliche Details und Nachweise:** [FIND-04](abnahme-details/FIND-04.md#find-04). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] FIND-05 – Nebenläufigkeit und Fehlerpfade (**P2**, OFFEN)

- **Fälle:** Cancel während Enumeration/Content-Grep/Regex,
  Dateiänderung zwischen Suche und Aktion, Junction-Zyklus,
  Access Denied, gesperrte Quelle, verschwindender Netzwerkpfad.
- **Abnahme:** Keine falsche Resultatszuordnung, kein Hänger,
  unbeschädigte Daten, aussagekräftiges Fehlerlog, sauberes Ende.

**Verbindliche Details und Nachweise:** [FIND-05](abnahme-details/FIND-05.md#find-05). Kein neuer Gap-Abschluss durch die Konsolidierung.

## 9. A7 – WIC-PictView-Plugin

### [ ] WIC-01 – Native Codec-/Negativmatrix (**P1**, VORBEREITET)

- **Fälle:** Alle **13 derzeit registrierten Endungen**
  `bmp,dib,png,jpg,jpeg,jpe,gif,tif,tiff,ico,jxr,wdp,hdp`
  über echten WIC-Decoder; richtige BGRA-Pixel, Unicode-/Langpfad;
  ungültige Frames/Null-/Leereingabe/kaputtes Bild; kein stale Output;
  unveränderte Quellbytes.
- **Abnahme:** MSVC x86/x64 PASS mit tatsächlichem Windows-Codec;
  jeder beworbene Codec verfügbar oder Produktentscheidung/Registrierung
  korrigiert. JPEG XR/WMP darf auf einem Rechner ohne Codec
  **nicht** stillschweigend als bestanden gelten.

**Verbindliche Details und Nachweise:** [WIC-01](abnahme-details/WIC-01.md#wic-01). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] WIC-02 – Echter F3-Host über mehrere Bildformate (**P0**, TEILBELEGT)

- **Fälle:** BMP, PNG, JPEG, GIF, TIFF, ICO über echten PictView-
  Host, nicht allein `DecodeFrame`; Abmessungen, Anzeige,
  HWND-/SPL-/PID-Identität, Close/Lock und unveränderte Dateien.
- **Abnahme:** Alle Formate auf frisch gebautem Release-x64 mit
  `manage.cmd --test-pictview-host --release` erfolgreich;
  kein Modalfehler, keine fremden GUI-Prozesse beeinflusst.
  Opt-in, **nicht Bestandteil von `--test-all`**.

**Verbindliche Details und Nachweise:** [WIC-02](abnahme-details/WIC-02.md#wic-02). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] WIC-03 – Thumbnail-Host und Lebenszyklus (**P1**, OFFEN)

- **Fälle:** Thumbnail über Salamanders echten Host,
  BMP/PNG/JPEG/TIFF/GIF/ICO, fehlerhafte Bilder,
  Cancel während Decode, mehrfaches Öffnen/Schließen,
  Resize/Redraw, COM-/HWND-/Thread-Ownership.
- **Abnahme:** Sichtbare korrekte Thumbnails ohne Crash,
  Hänger, Leaks oder Änderung von Quelldateien.
  Native Decoder-Unit-Tests allein reichen nicht.

**Verbindliche Details und Nachweise:** [WIC-03](abnahme-details/WIC-03.md#wic-03). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] WIC-04 – Mehrbilddateien und Animation (**P1**, VORBEREITET/BLOCKIERT)

- **Fälle:** Animierte GIFs mit mehreren Frames/Farben/Delays und
  Disposal, mehrseitige TIFFs, Navigation, invalid Frame, Quelle
  unverändert, Anzeige im echten Viewer.
- **Abnahme:** Erst konkreten Legacy-Verhaltensvertrag festhalten,
  Funktion implementieren, dann echte GUI-Animation inkl.
  Timing/Abbruch/Close testen. A0/A7-Konflikt nicht stillschweigend ausklammern.

**Verbindliche Details und Nachweise:** [WIC-04](abnahme-details/WIC-04.md#wic-04). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] WIC-05 – Bildbearbeitung, Export, Zwischenablage (**P1**, TEILBELEGT)

- **Fälle:** Rotate/Mirror/Zoom/Fit, Save Copy PNG/BMP/JPEG/TIFF,
  Ziel bereits vorhanden, Alpha, EXIF-Fälle, Clipboard
  Copy/Paste, ungültige DIBs, wiederholter Export.
- **Abnahme:** Byte-/Pixelrichtigkeit, keine Quellüberschreibung,
  kein Crash bei fehlerhaften Metadaten, Originaldaten bleiben;
  reale Tastatur-/Menüaktionen zusätzlich zu nativen Tests.
  PR #14 erweitert native Exportfälle; GUI-Parität fehlt.

**Verbindliche Details und Nachweise:** [WIC-05](abnahme-details/WIC-05.md#wic-05). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] WIC-06 – Historische PictView-Funktionen und Codec-Parität (**P0**, BLOCKIERT)

- **Abnahme:** Je Alt-Funktion entweder **nachweislich erhalten**
  und regressionsgetestet oder eine **ausdrückliche Produktentscheidung**
  über Abweichung dokumentiert. A0 untersagt eigenmächtige
  Funktionseinschränkungen; Veröffentlichung ohne Parität
  nicht mit „vollständig getestet“ gleichsetzen.

**Verbindliche Details und Nachweise:** [WIC-06](abnahme-details/WIC-06.md#wic-06). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] WIC-07 – ANSI-Plugingrenze und Systemcodecs (**P0**, BLOCKIERT)

- **Fälle:** WIC-Host mit nicht-ACP-Bildpfad, 260+/UNC,
  unterschiedliche Windows-Codepages, Codec installiert/
  nicht installiert, Registry-Viewerassoziationen.
- **Abnahme:** Positiver UTF-16-End-to-End-Pfad oder
  nachgewiesene kompatible SDK-Erweiterung; sichere
  Ablehnung ist Datenintegrität, aber **keine** vollständige
  A1/A2-Unterstützung. System-Codec-Abhängigkeit dokumentiert.

**Verbindliche Details und Nachweise:** [WIC-07](abnahme-details/WIC-07.md#wic-07). Kein neuer Gap-Abschluss durch die Konsolidierung.

## 10. Weitere übergreifende Nachweise

### [ ] QA-01 – Fehler-/Abbruch- und Sicherheitsmatrix (**P0**, OFFEN)

- **Fälle:** Fehler 5/32/80/112, ACL, offene Handle-Locks,
  unerwartetes Prozessende, Quelle verändert, ADS/Reparse Point,
  Quell-/Zielkollision und unzuverlässige SMB-Verbindung.
- **Abnahme:** Bei Fehlern keine Datenverluste oder unautorisierte
  Änderungen, Stagingdateien bereinigt, genaue Fehlerursache
  und Regressionstest je entdecktem Defekt.

**Verbindliche Details und Nachweise:** [QA-01](abnahme-details/QA-01.md#qa-01). Aktueller F5-/Worker-Gegenlauf siehe [Übergabe](Arbeitsstand-und-Uebergabe.md). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] QA-02 – Gemessene Branch-/Funktionsabdeckung (**P2**, OFFEN)

- **Arbeit:** Messbares Coverage-Konzept für native C++-Logik und
  PowerShell; Source-/Branch-Coverage nach Komponente, nicht
  „100 %“ ohne Instrumentierung behaupten.
- **Abnahme:** Reproduzierbarer Report mit abgedeckten/unabgedeckten
  Pfaden, priorisierte kritische Zweige, dokumentierte
  Ausschlüsse (WinAPI-/GUI-Boundaries).

**Verbindliche Details und Nachweise:** [QA-02](abnahme-details/QA-02.md#qa-02). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] QA-03 – Wiederholbarkeit, GUI-Flakiness und Ressourcen (**P1**, TEILBELEGT)

- **Fälle:** Wiederholte paarweise `--diagnose-gui`- und
  `--test-all`-Läufe, Cold/Warm-Start, Fokus, Clipboard,
  Hintergrundthreads/Plugin-Load, Handles/COM/Memory.
- **Abnahme:** Fehlerrate pro Test und reproduzierbarer Fehlerlog;
  Timing-/Retry-Verhalten nicht allein durch längere Timeouts
  kaschieren. Fremde Prozesse nicht beenden.

**Verbindliche Details und Nachweise:** [QA-03](abnahme-details/QA-03.md#qa-03). Aktueller F5-/Worker-Gegenlauf siehe [Übergabe](Arbeitsstand-und-Uebergabe.md). Kein neuer Gap-Abschluss durch die Konsolidierung.

### [ ] QA-04 – Umgebungs-/Locale-Matrix (**P1**, OFFEN)

- **Fälle:** Windows 11 Build, CP1252 und nichtwesteuropäische
  ACP, LongPathsEnabled ein/aus, 100/125/200 %-DPI,
  Netzwerk/Offline, unterstützte Architekturen.
- **Abnahme:** Abweichende Ergebnisse je Umgebung erfasst;
  korrekte UI-Bedienung und Sicherheitsverträge.

**Verbindliche Details und Nachweise:** [QA-04](abnahme-details/QA-04.md#qa-04). Kein neuer Gap-Abschluss durch die Konsolidierung.

## 11. Arbeitsreihenfolge und Meilensteine

| Phase | IDs / Ergebnis | Vorgänger / Verifikation |
| --- | --- | --- |
| **M0** – Inventar/Beweislage | UP-01, QA-02, MGMT-03; ausgeführte vs. nur registrierte Tests erfassen | Prüfen: `a7ab5b40`, offene PRs, exakte Build-/Testlogs |
| **M1** – Vorbereitete Tests sicher übernehmen | PR #14 und #16 vor dem gemeinsamen Volltest in `bugfix/v5.2` integriert; BUILD-01, PKG-01, WIC-01/WIC-04/WIC-05 weiter prüfen | Die Integration ist kein Abnahme-PASS; vollständige MSVC-/GUI-/Setup-Ausführung auf einheitlichem SHA erforderlich |
| **M2** – Datenintegrität und Plugin-Operationen | UP-02…UP-07, QA-01, WIC-07, FIND-03 | Vollständiges Plugininventar; pro Modul reproduzierbare Matrix |
| **M3** – Originalfunktionen und GUI | A0-01/A0-02, FIND-01/FIND-02/FIND-04/FIND-05, WIC-02…WIC-06 | EFS/32.700/Host nur in geeigneter kontrollierter Umgebung |
| **M4** – CI/Build/Steuerung | BUILD-01/BUILD-02, MGMT-01…MGMT-03, QA-03/QA-04 | Vollständige Testmatrix auf demselben SHA |
| **M5** – Release-Artefakte und Endnutzer-VM | PKG-01…PKG-05; finaler Snapshot A/B und 5.0-Upgrade | Erst nach M1–M4, finaler Source-SHA und SHA-256-Artefakte |
| **M6** – GO/NO-GO | Jede A0–A7-ID mit Beleg oder ausdrücklich akzeptierter Abweichung; signierte/freigegebene Artefakte | `tools/release/Release-5.2-Gates.md`; Entscheidung dokumentieren |

Meilensteine sind Priorisierung, **keine** Erlaubnis zu ungeprüften
Großumbauten oder impliziten Systemeingriffen. Kritische Datenintegritäts-
und Regressionstests haben vor Feature-Ausbau Vorrang.

## 12. Nachweise, Pflege und Abschlussregel

Wenn eine Checkbox einer ID auf **[x]** gesetzt wird, muss **in derselben
ID-Sektion** mindestens eine ausführungsbezogene Nachweiszeile stehen,
damit der automatische Tracker-Vertrag keine unbelegten PASS-Meldungen
akzeptiert. Das maschinenprüfbare Format ist:

    - **Nachweis:** SHA=0123456789abcdef0123456789abcdef01234567; Test=manage.cmd --test-all; Log=logs/actual-run.log

Das Beispiel ist **kein echtes Testergebnis** und darf nicht als Beleg
übernommen werden. Die Felder müssen auf den **wirklich ausgeführten**
Test und dessen belegten Quellstand verweisen; relevante Umgebung, Ergebnis
und Risiken stehen ergänzend in der untenstehenden Tabelle.

Für jede abgeschlossene ID den folgenden **Belegblock** eintragen; ohne
Beleg verbleibt sie offen:

| Feld | Pflichtinhalt |
| --- | --- |
| ID / Anforderung | z. B. UP-04 / A1+A2 |
| Status / Datum | BESTANDEN am YYYY-MM-DD oder BLOCKIERT + Ursache |
| Commit und Binäridentität | vollständiger SHA; Build-Konfiguration/Architektur; ggf. Binärhash |
| Umgebung | OS-Build, Locale/ACP, VS-/SDK-Version, Dateisystem und Flags |
| Ausführung | vollständiger CLI-Aufruf, Testfallnamen, Positiv-/Negativfälle |
| Ergebnis | tatsächlicher Exitcode, PASS/FAIL/SKIP-Grund, beobachtete Werte |
| Belege | Log-/CI-Run-ID, Hashes, Screenshots, kontrollierte Fixture |
| Residualrisiko / Folge-ID | nicht getestete Grenzfälle und nächste konkrete Maßnahme |

**Vorgehen bei jeder Folgeaufgabe:**

1. Dokument, betroffene Detailkarte und Originalanforderungen lesen; betroffene IDs nennen.
2. Produktcode, Tests, Aufrufstellen und offene PRs **aktuell** prüfen;
   der Stand vom 23.11.2026 ist nur ein Snapshot.
3. Erst reproduzierenden RED-Test, dann kleinen Fix, GREEN, Regressionen,
   Review und sichere Integration; tatsächliche Ausführung belegen.
4. IDs, Status, Nachweise und Abhängigkeiten **im selben PR/Commit**
   aktualisieren; bei neu entdeckter Lücke neue dauerhafte ID anlegen.
5. Nach erfolgreichem Volltest einen eindeutigen grünen Baseline-Commit
   sichern; ein Dokumentationscommit selbst ist **kein** neuer Testbeleg.
6. Erst wenn sämtliche zutreffenden Release-Gates und die Endnutzer-VM
   belegt sind, Release-Freigabe erwägen; ansonsten **NO-GO** dokumentieren.

**Wichtig:** Dieser Katalog ist ein lebendes Repository-Dokument, keine
automatisch laufende Prüfung. Nachfolgende ChatGPT-/Codex-Sitzungen müssen
das aktuelle Dokument über das GitHub-Repository lesen. Verlinkung in
`AGENTS.md` und `README.md` erleichtert das Auffinden; sie ersetzt
weder Projektzugriff noch eine explizite Berechtigung für Systemeingriffe.

