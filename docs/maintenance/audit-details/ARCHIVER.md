# Audit-Details – ARCHIVER

> Führender Aufgabenindex: [Code-Audit](../Code-Audit-und-Massnahmenkatalog-5.2.md). Nur passende Karten und Fundstellen lesen. [Archivindex](../archiv/INDEX.md).

<a id="aud-archiver-0001"></a>

## AUD-ARCHIVER-0001 – Externe Archiver ohne schmale Befehlszeilenkopie starten

> Vollständige ursprüngliche Karte: [Zeilen 1437–1457](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1437-L1457). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 2632](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2632).

> Historischer identischer Nachweis: [Originaljournal, Zeile 2564](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2564).


**08.12.2026 – Archiviererdiagnose auf `d10b4161` (UP-03/06, QA-01).** Ausgangsstand `735db920`: Fünf Längenfehlerpfade kopierten in zu kleine Felder; der feste Formatierungspuffer führte zusätzlich zu fehlerhafter Ausgabe. Direkte Übergabe an den bisherigen Callback und größenabhängige Win32-Formatierung mit geprüftem Rückgabewert. Isolierter RED/GREEN-Nachweis x64/Win32, vier Hostbuilds und registrierter Nativtest mit passenden Manager-Plänen. Der vorgelagerte schmale Pfad und der reale GUI-Fehlerdialog bleiben offene Abnahmepunkte.

**08.12.2026 – SalSpawn-Hilfe auf `b24fab31`.** Separater Befund im Hilfsprozess beim aktuellen Gegenlauf: Der fest kodierte Wert 221 kürzte die letzte Zeile von `-?`, Exitcode 10001 war korrekt. Debug x64 RED auf Produktbasis `1c00ecb1`; vier MSVC-Konfigurationen danach mit tatsächlicher Textlänge, UTF-16-Argumentmatrix und Exitcodeprüfung GREEN. Die schmale Aufrufergrenze im Hauptprogramm bleibt offen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 2150](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2150).

**P1 · REQUIREMENT_GAP · OPEN · ADVANCED · A0/A1/A2 · UP-03, UP-06.** Hohes Risiko für Namensverlust beim externen Packen. Schätzung zwei bis fünf Tage für einen durchgängigen Startpfad und Regressionen. Unabhängig von der ZIP-Plugin-ABI.

1. **Befund.** `pack1.cpp` startet den Archivierungsprozess mit schmaler Befehlszeile und vererbten Ausgabekanälen. Der Hilfsprozess `salspawn.exe` liest die Kommandozeile schmal, kopiert den Rest in ein festes Array und startet so das eigentliche Programm. Die Schleifengrenze lässt keinen verlässlichen Platz für den Terminator. Der Host interpretiert Fehlergruppen anhand von `SPAWN_ERR_BASE`. Die getrennte Existenz von Unicode-Panelfunktionen sichert diese Aufrufkette nicht. [Host](https://github.com/Fla77y/Salamander/blob/bf51d3a696bb3e6641ff9df5ded8053ef10bf836/src/pack1.cpp#L670) · [Helfer](https://github.com/Fla77y/Salamander/blob/bf51d3a696bb3e6641ff9df5ded8053ef10bf836/src/salspawn/salspawn.cpp#L75)
2. **Umsetzung.** Zuerst einen Testarchiver definieren, der Argumentwerte und Exitcode über die bestehenden Kanäle meldet. Aufrufer in `pack1.cpp` und `pack3.cpp` sowie Makroexpansion und Arbeitsverzeichnis bis zur ursprünglichen Auswahl verfolgen. `GetCommandLineW`, geprüfte Länge und einen ausreichend großen beschreibbaren W-Puffer für `CreateProcessW` verwenden. Nur die eigenen Hilfsschalter parsen. Das Quoting des restlichen Archivkommandos sowie die produktspezifischen Grenzen älterer Archiver erhalten. Das Projekt linkt ohne Standardbibliotheken. Speicher mit zum Modul passenden Win32-Funktionen verwalten. Kontrollhandler, Pipe-Vererbung, Fehlerbasis, Warte- und Rückgabeverhalten erhalten.
3. **RED/GREEN.** Sicheren Argument-Roundtrip in einem Testprozess mit Unicode-Namen, Leerzeichen und langem zulässigem Argument testen, einschließlich Quotes und leerem Parameter. Erfolg und absichtlichen Archiver-Exitcode getrennt vom Fehler bei fehlendem Programm prüfen. Zu große Eingaben am neuen Parser ohne Prozessstart zurückweisen. Die Assertions vergleichen die empfangene Zeichenfolge und den dekodierten Fehler, nicht einen bloßen Starterfolg. Test im vorhandenen Runner und Registry registrieren, `.\manage.cmd --test` und eine reale isolierte Pack-/Listenoperation je Variante anschließen. Historische Archiver ohne Unicode-Unterstützung ausdrücklich getrennt abnehmen.

<a id="aud-worker-0002"></a>

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

- [30.11.2026 – J-20261130-05; UP-03 / QA-01 / AUD-ARCHIVER-0001 (A1/A2/A8).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1059)
- [30.11.2026 – J-20261130-09; UP-03 / QA-01 / AUD-ARCHIVER-0001, zusätzlich QA-03 / MGMT-03.](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1075)
- [30.11.2026 – J-20261130-10; UP-03 / QA-01 / AUD-ARCHIVER-0001 (A1/A2/A8), QA-03 / MGMT-03.](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1079)
- [30.11.2026 – J-20261130-11; UP-03 / QA-01 / AUD-ARCHIVER-0001 (A1/A2/A8).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1083)
- [30.11.2026 – J-20261130-13; UP-03 / QA-01 / AUD-ARCHIVER-0001 (A1/A2/A8).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1091)
- [30.11.2026 – J-20261130-14; UP-03 / QA-01 / AUD-ARCHIVER-0001 (A1/A2/A8).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1095)
- [30.11.2026 – J-20261130-15; UP-03 / QA-01 / AUD-ARCHIVER-0001 (A1/A2/A8).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1099)
- [05.12.2026 – AUD-ARCHIVER-0001, SalSpawn (UP-03 / UP-06 / MGMT-03; A0–A4/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2150)
- [08.12.2026 – ZIP-Plugin geprüft, SalSpawn-Hilfe vervollständigt (AUD-PLUGIN-ZIP-0001, AUD-ARCHIVER-0001, UP-03/06; A0–A4/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2504)
- [08.12.2026 – Meldungen für abgewiesene Archivierer-Kommandos ohne feste Zwischenpuffer (AUD-ARCHIVER-0001, UP-03/06, QA-01; A0/A3/A4/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2506)
- [08.12.2026 – Externer Archiver: W-Prozessstart und sichere Programmdiagnose (AUD-ARCHIVER-0001, UP-03/06, QA-01; A0/A1/A2/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2564)
- [08.12.2026 – Externer Archiver: automatisierter Host-Kommandoaufbereitungsvertrag (AUD-ARCHIVER-0001, UP-03/06, QA-01, MGMT-03; A0/A1/A2/A4/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2632)
- [09.12.2026 – Debug-x64-Rebuild RED: W-Handle-Monitor und PictView-Debug-Allocation korrigiert (BUILD-01, MGMT-03, QA-01/03, AUD-FIND-0002/0003, AUD-ARCHIVER-0001, WIC-06/07; A0–A4/A7/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2666)
- [08.12.2026 – Meldungen für abgewiesene Archivierer-Kommandos ohne feste Zwischenpuffer (AUD-ARCHIVER-0001, UP-03/06, QA-01; A0/A3/A4/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Arbeitsstand-und-Uebergabe.md?plain=1#L196)
- [08.12.2026 – ZIP-Plugin geprüft, SalSpawn-Hilfe vervollständigt (AUD-PLUGIN-ZIP-0001, AUD-ARCHIVER-0001, UP-03/06; A0–A4/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Arbeitsstand-und-Uebergabe.md?plain=1#L198)
- [Audit-Fortsetzung vom 25.11.2026 auf bf51d3a6.](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L571)
- [08.12.2026 – AUD-ARCHIVER-0001 auf `d10b4161`.](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L1244)
- [08.12.2026 – AUD-PLUGIN-ZIP-0001 und AUD-ARCHIVER-0001.](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L1246)
- [05.12.2026 – AUD-ARCHIVER-0001.](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L1248)
- [05.12.2026 – AUD-ARCHIVER-0001.](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L1805)
