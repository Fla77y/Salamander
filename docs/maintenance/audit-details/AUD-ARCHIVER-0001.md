# Auditdetail – AUD-ARCHIVER-0001

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-archiver-0001); [Gruppenindex](ARCHIVER.md#aud-archiver-0001); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/ARCHIVER.md?plain=1#L7-L52), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/ARCHIVER.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-archiver-0001"></a>

## AUD-ARCHIVER-0001 – Externe Archiver ohne schmale Befehlszeilenkopie starten

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** 22502d0f SalSpawn W-Argumentgrenzen x64/Win32 Debug/Release RED→GREEN, b24fab31 Hilfetextlänge/Exit, d10b4161 fünf Längenfehlerdiagnosen und vier Hostbuilds PASS. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/audit-details/AUD-ARCHIVER-0001.md?plain=1#L16).
- **Offen / nächster fachlicher Schritt:** Vorgelagerte schmale Host-Befehlserzeugung/Makroexpansion/Arbeitsverzeichnis, tatsächliche externe Pack-/List- und GUI-Fehlerpfade weiter offen; Helfer-GREEN nicht als End-to-End-Abnahme zählen. [Abnahmevertrag UP-03](../abnahme-details/UP-03.md#up-03).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-archiver-0001); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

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

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/ARCHIVER.md?plain=1#L28; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-ARCHIVER-0001](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/ARCHIVER.md?plain=1#L30-L52). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [20 historische Fundstelle(n), Originalzeilen 32–51](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/ARCHIVER.md?plain=1#L32-L51).
