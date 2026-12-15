# Salamander 5.2 – Testlücken, Nachweise und Abnahmeplan

> A12, dritte Konsolidierung vom 09.12.2026 auf `1843580624d305e4bcacda886956630e282da6c6`. Originale im [Archivindex](archiv/INDEX.md); keine Statusänderung, kein neuer Laufzeitnachweis.


> Aktuelle Testergebnisse und nächster Schritt ausschließlich in der [Übergabe](Arbeitsstand-und-Uebergabe.md); Belege im [Journal](Entwicklungsjournal.md).

## 1. Zweck und Geltungsbereich

Einzige maßgebliche Gap-Liste: Status, Priorität und Checkbox pro ID; der vollständige verbindliche Abnahmevertrag steht in der direkt verlinkten Einzelkarte. Vor Bearbeitung diese Karte und relevante historische Belege lesen, mit HEAD abgleichen und Status hier fortschreiben. Die Arbeitsstandsblöcke der 35 Einzelkarten sind datierte Orientierung (Beleg mit Quell-SHA, Grenzen, nächste konkrete Abnahme), keine zweite Statusliste. Vollständigen Abnahmevertrag darunter weiterhin lesen; historische Angaben nicht als aktuellen Zustand übernehmen. Bei Fortschreibung den Arbeitsstandsblock und die führende Gap-Zeile zusammen abgleichen. Keine Abnahme aus einem Teilnachweis. [Anforderungen A0–A12](../../Anforderungen.md), [AGENTS.md](../../AGENTS.md) und [Release-Gates](../../tools/release/Release-5.2-Gates.md) gelten unverändert.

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

<a id="a0-01"></a>

### [ ] A0-01 – Vollständiger Legacy-Verhaltenskatalog (**P0**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [A0-01](abnahme-details/A0-01.md#a0-01).

<a id="a0-02"></a>

### [ ] A0-02 – Einstellungen, Upgrade und persistierte Daten (**P1**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [A0-02](abnahme-details/A0-02.md#a0-02).

## 4. A1/A2 – Unicode und lange Pfade im gesamten Produkt

<a id="up-01"></a>

### [ ] UP-01 – Vollständiges Produktions-/Plugin-Inventar (**P0**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [UP-01](abnahme-details/UP-01.md#up-01). Aktuelle Rollenmatrix für alle 33 SPLs und zugeordnete Funktionsnachweise: [Plugin-Inventar](Plugin-Inventar-und-Testmatrix-5.2.md). Die modulweise Abnahme bleibt offen.

<a id="up-02"></a>

### [ ] UP-02 – Unicode-Plugin-/SDK-Grenzen (**P0**, BLOCKIERT/TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [UP-02](abnahme-details/UP-02.md#up-02). Nativer Archiv-SDK-Vertrag einschließlich Panel V3, Create und Delete x64/Win32 GREEN. Ergänzter PE-Vertrag Debug/Release x64 je 33/33 GREEN. Der unveränderte GUI-Quellvertrag für das PE-Gate ist wieder GREEN. Gemischte Host-/SPL-Binärmatrix offen.

<a id="up-03"></a>

### [ ] UP-03 – Archive und externe/virtuelle Dateisysteme (**P0**, OFFEN)

Volltest 0fc342b2: reguläre ZIP-Fälle einschließlich W-F8 Debug/Release GREEN; Debug 7z UnicodeDirectoryMerge RED durch Fortschrittsdialog-Rennfenster im Test, gezielter Gegenlauf offen. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-15-volltest-608-red)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [UP-03](abnahme-details/UP-03.md#up-03). ZIP-W-Panel mit regulären `/`-Pfaden: RED (123) auf `de19b691`, Fix `0a3efa9a`, regulär und Session Debug/Release 4/4 GREEN; verwandte Sessionregression 78/80, UnicodeDelete Debug/Release Panel-RED, isoliert 4/4 GREEN; veraltetes Panel bestätigt, synchrones W-F8-Relisting `0fc342b2`, Build und isolierte Session 2/2 GREEN; regulär und integrierter Gegenlauf offen. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-15-up-03-zip-delete-refresh-session-green). ZIP-SPL inkl. AES-Kombinationsmatrix Debug x64 GREEN auf cf2e4a71; produktive ZIP-W-Panel-/F5-Anbindung mit V3-Decline und Passwortdialog Debug/Release x64 je 4/4 GREEN (87a5a929/888475be); UnicodeDelete Debug RED auf 5f1a42cc (Fehler 50, unverändertes Archiv); W-Dateilöschung transaktional implementiert, unveränderter Debug/Release-Gegenlauf je 1/1 GREEN auf c4b2cb4f/86943148; Session 18/18 GREEN auf d0aca422 (2 Starts); reguläre Regression 18/18 GREEN auf fe3bd9e1; UnicodeCreate RED auf 5e92fe63 (ANSI-Pack-Subject, Ziel nicht erstellt), W-Create für einzelne reguläre Datei implementiert; ZIP-/7z-Hostmatrizen auf `65b04e33` GREEN. Native Archiv-ADS-Veröffentlichung RED→GREEN auf `fd3fd70a`/`41881555`, 1/1. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-archiv-ads-green). Verwandte Archivregression auf `35bd7e03` 3/3 GREEN; integrierter Volltest `dc1375ef` 596/596 einschließlich ZIP-/7z-Hostmatrizen und Archiv-ADS GREEN. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-volltest-596) Privilegiertes Archiv-Gate 4bf20e37 3/3 GREEN, produkt-/build-/testgleich zum Volltest. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-privileged-green) Release-ZIP-UnicodeCreate Session 2f398fd4 1/1 GREEN, exakter UTF-16-Member, unabhängige SHA-256-Prüfung. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-zip-session-green) W-Create getrennt an 447 UTF-16-Zieleinheiten und aus 442 Quelleinheiten in beiden Runnern und x64-Varianten GREEN. Optionsabbruch und während der Optionen belegtes Ziel sind ebenso GREEN. Separater W-Add-Abnahmefall RED, [Beleg](Entwicklungsjournal.md#nachweis-2026-12-13-up-03-zip-add-red). [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-up-03-zip-create-langziel). Restparität offen. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-12-zip-unicode-create-red).

<a id="up-04"></a>

### [ ] UP-04 – Kopieren/Bewegen über Volume- und Worker-Grenzen (**P0**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [UP-04](abnahme-details/UP-04.md#up-04). Native ADS-Regression samt direkter Kollisionsprobe am 12.12. x64 und Win32 GREEN; Archiv-ADS-Sharing-Korrektur lässt diese Standardroute unverändert, verwandte ADS-/Kompressionsregression auf `35bd7e03` 2/2 GREEN. Filtergegenläufe vom 09.12. kumulativ 36/36; integrierter Volltest `dc1375ef` 596/596 einschließlich ADS-/Kompressions- und Filterfälle GREEN. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-volltest-596) Weitere Abnahme offen, siehe [Übergabe](Arbeitsstand-und-Uebergabe.md).

<a id="up-05"></a>

### [ ] UP-05 – UNC/SMB, Reparse Points und Pfadnormalisierung (**P1**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [UP-05](abnahme-details/UP-05.md#up-05).

<a id="up-06"></a>

### [ ] UP-06 – Shell, Zwischenablage, externe Programme, Dateiattribute (**P1**, OFFEN)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [UP-06](abnahme-details/UP-06.md#up-06). Native 8.3-Papierkorbregression auf x64 und Win32 gezielt GREEN. GUI-Abnahme offen.

<a id="up-07"></a>

### [ ] UP-07 – Pfadgrenzwerte und Dateisystembedingungen (**P1**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [UP-07](abnahme-details/UP-07.md#up-07).

## 5. A3 – Vollständiger Visual-Studio-2026-Build

<a id="build-01"></a>

### [ ] BUILD-01 – Komplette Vierfach-Buildmatrix (**P0**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [BUILD-01](abnahme-details/BUILD-01.md#build-01). Full-Rebuild Debug/Release x64, 24 Win32-SFX-Projektaufrufe und 32 HTML-Help-Projekte GREEN; vollständige Clean-/Vierfachmatrix offen. SHA `218bec2ec`. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-full-build-setup-green)

<a id="build-02"></a>

### [ ] BUILD-02 – CI-Gates und reproduzierbare Artefakte (**P1**, OFFEN)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [BUILD-02](abnahme-details/BUILD-02.md#build-02). Realer Full-Buildrecord, SkipBuild mit 242 Hashes, vier Artefakte und interne Provenienz GREEN; lokaler Release-Hashabgleich und vollständige Provenienz-JSON GREEN auf `35aa99fb`; öffentliche Attestierung und finale CI offen. SHA `218bec2ec`. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-full-build-setup-green)

## 6. A4 – manage.cmd und Teststeuerung

<a id="mgmt-01"></a>

### [ ] MGMT-01 – Gesamter Update-/Build-/Test-/Setup-Ablauf (**P1**, OFFEN)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [MGMT-01](abnahme-details/MGMT-01.md#mgmt-01). Kombinierter `--build --setup` GREEN, geprüfter SkipBuild statt Doppelrebuild; autorisierter Update-/Test-/Setup-Gesamtablauf und Clean-Nachweis offen. SHA `218bec2ec`. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-full-build-setup-green)

<a id="mgmt-02"></a>

### [ ] MGMT-02 – Fehler- und Isolationsverhalten (**P1**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [MGMT-02](abnahme-details/MGMT-02.md#mgmt-02).

<a id="mgmt-03"></a>

### [ ] MGMT-03 – Test-Registry gegen unbemerkte Auslassungen (**P2**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [MGMT-03](abnahme-details/MGMT-03.md#mgmt-03). Registry (169 Quellen), Session `--check` und `--list` PASS. Volltest auf `65b04e33` 595/1/0 von 596, alle Voraussetzungen erfüllt; Archiv-ADS (83) isoliert GREEN auf `41881555`; kumulativ 596/596; verwandte Regression 5/5 GREEN auf `35bd7e03`, integrierter Volltest `dc1375ef` 596/0/0 (13.12.), Registry 169 Quellen, alle Voraussetzungen erfüllt. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-volltest-596) Privilegiertes Gate 4bf20e37 3/3 GREEN (Dokumentationsdiff zum Volltest); [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-privileged-green) Release-ZIP-UnicodeCreate Session 2f398fd4 1/1 GREEN; [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-zip-session-green) fünf weitere separate Gate-Kategorien und CI nicht vollständig belegt. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-12-volltest-595).

## 7. A5 – Release-7z/Setup/saubere VM

<a id="pkg-01"></a>

### [ ] PKG-01 – Vollständiges und byteidentisches Plugin-Paket (**P0**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [PKG-01](abnahme-details/PKG-01.md#pkg-01). Je Variante 33 SPLs, 40 Sidecars, fünf Pflichtmodule und SFX-/UnRAR-Payload GREEN; beide 7z-Tests und Installer-Kompilierungen GREEN; installierter Inhalt und Funktionsparität offen. SHA `218bec2ec`. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-full-build-setup-green)

<a id="pkg-02"></a>

### [ ] PKG-02 – Allowlist, Abhängigkeiten, Lizenzdateien (**P0**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [PKG-02](abnahme-details/PKG-02.md#pkg-02). Release: 53 PE, 280 Payload-Dateien, unabhängige Positivliste/Origin-SHA, extrahierte 281 Dateien inkl. Manifest und 280 interne Hashes GREEN; lokaler Release-Manifestabgleich GREEN auf `35aa99fb`; öffentlicher Artefakt-/Lizenz-/VM-Nachweis offen. Artefakt-SHA `218bec2ec`. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-artifact-provenance-green) [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-full-build-setup-green)

<a id="pkg-03"></a>

### [ ] PKG-03 – Saubere Windows-11-VM: portable Variante (**P0**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [PKG-03](abnahme-details/PKG-03.md#pkg-03).

<a id="pkg-04"></a>

### [ ] PKG-04 – Saubere VM: Installer, Deinstallation, Upgrade (**P0**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [PKG-04](abnahme-details/PKG-04.md#pkg-04).

<a id="pkg-05"></a>

### [ ] PKG-05 – Authenticode, rechtliche Freigabe, Public Artifact (**P0**, BLOCKIERT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [PKG-05](abnahme-details/PKG-05.md#pkg-05).

## 8. A6 – Originaler Strg+F-Suchdialog

<a id="find-01"></a>

### [ ] FIND-01 – Echte 32.700-UTF-16-Suchtreffer (**P1**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [FIND-01](abnahme-details/FIND-01.md#find-01).

<a id="find-02"></a>

### [ ] FIND-02 – Positiver EFS-Fall (**P1**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [FIND-02](abnahme-details/FIND-02.md#find-02). EFS-Gegenlauf am 12.12. vor Planerstellung blockiert. Die Testdatei konnte nicht verschlüsselt werden.

<a id="find-03"></a>

### [ ] FIND-03 – Suche in Plugin-Dateisystemen (**P0**, OFFEN)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [FIND-03](abnahme-details/FIND-03.md#find-03).

<a id="find-04"></a>

### [ ] FIND-04 – Erweiterte Funktionen und Ergebnisaktionen (**P1**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [FIND-04](abnahme-details/FIND-04.md#find-04). Baseline Debug/Release inklusive Ganzwortgrenzen/Settings auf 7c6af489 GREEN. Volltest 0fc342b2: Release UnicodeMasks RED nur MSAA-Anzeigename, Suchidentität PASS; Ursache offen, exakte Assertion unverändert, gezielte Diagnose. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-15-volltest-608-red)

<a id="find-05"></a>

### [ ] FIND-05 – Nebenläufigkeit und Fehlerpfade (**P2**, OFFEN)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [FIND-05](abnahme-details/FIND-05.md#find-05). Mappingfehler-Baselines Debug/Release auf 7c6af489 GREEN; weitere Nebenläufigkeits-/Fehlerpfade offen.

## 9. A7 – WIC-PictView-Plugin

<a id="wic-01"></a>

### [ ] WIC-01 – Native Codec-/Negativmatrix (**P1**, VORBEREITET)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [WIC-01](abnahme-details/WIC-01.md#wic-01).

<a id="wic-02"></a>

### [ ] WIC-02 – Echter F3-Host über mehrere Bildformate (**P0**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [WIC-02](abnahme-details/WIC-02.md#wic-02). Volltest a67c3589: 14 Fokus-REDs, gezielt 14/14 GREEN auf 7c88f549; Ausgangsfokus Edit in allen Fällen bestätigt. Testisolation/integrierter GREEN offen.

<a id="wic-03"></a>

### [ ] WIC-03 – Thumbnail-Host und Lebenszyklus (**P1**, OFFEN)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [WIC-03](abnahme-details/WIC-03.md#wic-03).

<a id="wic-04"></a>

### [ ] WIC-04 – Mehrbilddateien und Animation (**P1**, VORBEREITET/BLOCKIERT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [WIC-04](abnahme-details/WIC-04.md#wic-04).

<a id="wic-05"></a>

### [ ] WIC-05 – Bildbearbeitung, Export, Zwischenablage (**P1**, TEILBELEGT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [WIC-05](abnahme-details/WIC-05.md#wic-05).

<a id="wic-06"></a>

### [ ] WIC-06 – Historische PictView-Funktionen und Codec-Parität (**P0**, BLOCKIERT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [WIC-06](abnahme-details/WIC-06.md#wic-06).

<a id="wic-07"></a>

### [ ] WIC-07 – ANSI-Plugingrenze und Systemcodecs (**P0**, BLOCKIERT)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [WIC-07](abnahme-details/WIC-07.md#wic-07).

## 10. Weitere übergreifende Nachweise

<a id="qa-01"></a>

### [ ] QA-01 – Fehler-/Abbruch- und Sicherheitsmatrix (**P0**, OFFEN)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [QA-01](abnahme-details/QA-01.md#qa-01).

<a id="qa-02"></a>

### [ ] QA-02 – Gemessene Branch-/Funktionsabdeckung (**P2**, OFFEN)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [QA-02](abnahme-details/QA-02.md#qa-02).

<a id="qa-03"></a>

### [ ] QA-03 – Wiederholbarkeit, GUI-Flakiness und Ressourcen (**P1**, TEILBELEGT)

Volltest 0fc342b2: 606/608, zwei GUI-REDs; ein belegtes Test-Rennfenster (7z), MSAA-Find-Ursache offen. Keine allgemeine Isolationsfreigabe. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-15-volltest-608-red)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [QA-03](abnahme-details/QA-03.md#qa-03). Volltest a67c3589 569/14/0; 14/14 Fokus-REDs gezielt GREEN auf 7c88f549. Registry-Snapshot 1/1 und Strukturprüfungen GREEN auf e2b5be2d; letzter regulärer Vorgänger Slot 130, konkrete Schreibursache und vollständige Testisolation offen; Sonderdiagnose auf Nutzerwunsch zurückgestellt; lesender Smoke und Runner-Verträge GREEN auf b250518a; in den fünf ZIP-Läufen 87a5a929/888475be/5f1a42cc/c4b2cb4f/86943148 insgesamt 22 reguläre Fokus-Snapshots (inkl. UnicodeDelete RED/GREEN) konstant 1/0, zwei Debug-Clipboard-Retry-Warnungen ohne FAIL, Release und W-F8-GREEN ohne Warnung; Session d0aca422 18/18 GREEN mit weiteren 57 konstanten 1/0-Snapshots (kumulativ 79), keine Warnung; reguläre Regression fe3bd9e1 18/18 GREEN, weitere 36 konstante Snapshots (gesamt 115), keine Warnung; UnicodeCreate-RED 5e92fe63 zwei weitere 1/0-Snapshots (117), ein erfolgreicher Clipboard-Retry; Ursache/integrierte Stabilität offen. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-12-zip-unicode-create-red). Environment/Find/Filter/Renamer im Volltest PASS. Nutzervolltest `65b04e33`: sämtliche GUI-Fälle GREEN, 1192 Fokus-Snapshots konstant 1/0; weiterer Volltest `dc1375ef` 596/596, 1192 weitere konstante 1/0-Snapshots, neun Navigations- und zwei Sentinel-Clipboard-Retry-Warnungen ohne FAIL. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-volltest-596) Privilegierter Lauf 4bf20e37: sechs weitere konstante 1/0-Snapshots, kein GUI-Host. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-privileged-green) ZIP-Session 2f398fd4 fünf weitere konstante 1/0-Snapshots, ohne Clipboard-Retry-Warnung. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-13-zip-session-green) Keine allgemeine Isolationsfreigabe. [Nachweis](Entwicklungsjournal.md#nachweis-2026-12-12-volltest-595).

<a id="qa-04"></a>

### [ ] QA-04 – Umgebungs-/Locale-Matrix (**P1**, OFFEN)

**Verbindlicher Abnahmevertrag, Fälle und Nachweise:** [QA-04](abnahme-details/QA-04.md#qa-04).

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

