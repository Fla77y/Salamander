# Audit-Details – SHELL

> Führender Aufgabenindex: [Code-Audit](../Code-Audit-und-Massnahmenkatalog-5.2.md). Nur passende Karten und Fundstellen lesen. [Archivindex](../archiv/INDEX.md).

<a id="aud-shell-0001"></a>

## AUD-SHELL-0001 – Auswahl an SalOpen pro Start unveränderlich übergeben

> Vollständige ursprüngliche Karte: [Zeilen 1425–1436](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1425-L1436). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**08.12.2026 – `a0502f23` (UP-06, QA-01).** Eigene versionierte Nur-Lese-Übergabe für jeden Legacy-Start, explizite Handleliste, bestehende Byte-Identität und W-Route. Statischer RED auf `fad5adf3`; native verzögerte Empfänger, Bytegrenzen und Fehlstart auf Windows x64/Win32 GREEN. Helfer und Host in vier Konfigurationen gebaut und Helferargumente vor der Shell-Aktion negativ geprüft. Reale Zuordnungs-/DDE-Abnahme und verbleibende W-Längengrenze offen.

**P1 · CONFIRMED_STATIC · READY · ADVANCED · A0/A1/A2 · UP-06, QA-01.** Hohes Identitätsrisiko. Schätzung zwei bis vier Tage für Host, gemeinsam gebauten Helfer und isolierten Übergabetest. Keine SDK-Abhängigkeit.

1. **Datenfluss.** Bei aktivem `UseSalOpen` baut `ExecuteAssociation` einen schmalen Pfad auf. `SalOpenExecute` schreibt ihn vor jedem Start in dieselbe langlebige Abbildung. Nach erfolgreichem Prozessstart schließt der Host die Prozesshandles und kehrt zurück. Erst der Kindprozess dupliziert das Mapping und liest den Namen. Es fehlt die Garantie, dass ein Auftrag bis zur Übernahme durch seinen Empfänger denselben Inhalt behält. Zudem verlässt sich der Kopiercode auf einen Terminator und berücksichtigt die Kapazität des Zielfelds nicht korrekt. Welche Datei bei einer konkreten Benutzersitzung geöffnet wurde, ist nicht gemessen. [Host](https://github.com/Fla77y/Salamander/blob/bf51d3a696bb3e6641ff9df5ded8053ef10bf836/src/salamdr4.cpp#L1757) · [Empfänger](https://github.com/Fla77y/Salamander/blob/bf51d3a696bb3e6641ff9df5ded8053ef10bf836/src/salopen/salopen.cpp#L741)
2. **Änderung.** Pro Start ein eigenes Mapping mit Version, Nutzlänge in UTF-16-Codeeinheiten und terminierter Kopie erzeugen. Nur dessen lesbares Handle an das zugehörige Kind vererben, andere vererbbare Handles per expliziter Handleliste ausschließen. Das Kind hält so seine eigene Referenz bereits bei Rückkehr von CreateProcessW. Alle Teilfehler im Besitzer freigeben. Vor dem Kopieren Version, Region, Größenrechnung, Terminator und zulässige Länge prüfen. Unvollständige Angaben vor der Shell-Aktion abweisen. Keinen GUI-Thread auf das Ende der gestarteten Anwendung warten lassen. Den bestehenden Fallback nur mit gesicherter Identität verwenden. Die Eingangsseite der Shell-Aktion muss den ursprünglichen W-Pfad liefern, eine nachträgliche ACP-Konvertierung allein reicht nicht aus.
3. **Abnahme.** Erst ein isoliertes Übernahmemodell mit zwei regulären Aufträgen und unabhängigem, bestätigtem Empfang beider exakten Namen prüfen. Eine testseitige Schranke bestimmt die Leserreihenfolge, ohne reale Dateizuordnungen zu starten. Negative Vertragsdaten ausschließlich am neuen validierenden Decoder prüfen. Anschließend einen expliziten Testhelfer für ASCII, Nicht-ACP, lange Pfade, fehlgeschlagenen Kindstart und geschlossene Handles einsetzen. Debug/Release, Win32/x64 und DDE-kompatible asynchrone Rückkehr erhalten. Neue Testdateien in Registry und `Run-Tests` integrieren, danach `.\manage.cmd --test` und isolierte Shell-/Viewer-Regressionsläufe. Keine Änderung an fremden Standardzuordnungen.

<a id="aud-archiver-0001"></a>

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

- [07.12.2026 – P0 Unicode-Dateiöffnung: RED für `UnicodeName` bestätigt (UP-03/UP-06, QA-03, MGMT-03; A1/A2/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2354)
- [07.12.2026 – P0 Dateiöffnung: vollständige RED-Baseline, Produktfix-Kandidat (UP-03/UP-06, QA-03, MGMT-03; A0–A2/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2359)
- [08.12.2026 – SalOpen bekommt eine eigene Anforderung je Legacy-Start (AUD-SHELL-0001, UP-06, QA-01; A0–A4/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2510)
- [08.12.2026 – SalOpen bekommt eine eigene Anforderung je Legacy-Start (AUD-SHELL-0001, UP-06, QA-01; A0–A4/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Arbeitsstand-und-Uebergabe.md?plain=1#L192)
- [07.12.2026 – P0 Dateiöffnung: vollständige RED-Baseline, Produktfix-Kandidat (UP-03/UP-06, QA-03, MGMT-03; A0–A2/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Arbeitsstand-und-Uebergabe.md?plain=1#L286)
- [07.12.2026 – P0 Unicode-Dateiöffnung: RED für `UnicodeName` bestätigt (UP-03/UP-06, QA-03, MGMT-03; A1/A2/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Arbeitsstand-und-Uebergabe.md?plain=1#L288)
- [Audit-Fortsetzung vom 25.11.2026 auf bf51d3a6.](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L571)
- [08.12.2026 – AUD-SHELL-0001 auf `a0502f23`.](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L1775)
- [08.12.2026 – AUD-SHELL-0001 auf `a0502f23`.](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2766)
