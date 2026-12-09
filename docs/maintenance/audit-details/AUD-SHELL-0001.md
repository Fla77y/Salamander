# Auditdetail – AUD-SHELL-0001

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-shell-0001); [Gruppenindex](SHELL.md#aud-shell-0001); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/SHELL.md?plain=1#L7-L32), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/SHELL.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-shell-0001"></a>

## AUD-SHELL-0001 – Auswahl an SalOpen pro Start unveränderlich übergeben

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** a0502f23: private schreibgeschützte versionierte SalOpen-Auswahl pro Start, explizite Handleliste; x64/Win32 verzögerte Empfänger, Bytegrenzen und Fehlstart RED→GREEN, vier Helfer-/Hostbuilds. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/audit-details/AUD-SHELL-0001.md?plain=1#L11).
- **Offen / nächster fachlicher Schritt:** Echter Shell-Zuordnungs-/DDE-Gegenlauf und verbleibende W-Längengrenze, exakte Identität und Cleanup; keine fremden Zuordnungen unautorisiert starten. [Abnahmevertrag UP-06](../abnahme-details/UP-06.md#up-06).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-shell-0001); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 1425–1436](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1425-L1436). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**08.12.2026 – `a0502f23` (UP-06, QA-01).** Eigene versionierte Nur-Lese-Übergabe für jeden Legacy-Start, explizite Handleliste, bestehende Byte-Identität und W-Route. Statischer RED auf `fad5adf3`; native verzögerte Empfänger, Bytegrenzen und Fehlstart auf Windows x64/Win32 GREEN. Helfer und Host in vier Konfigurationen gebaut und Helferargumente vor der Shell-Aktion negativ geprüft. Reale Zuordnungs-/DDE-Abnahme und verbleibende W-Längengrenze offen.

**P1 · CONFIRMED_STATIC · READY · ADVANCED · A0/A1/A2 · UP-06, QA-01.** Hohes Identitätsrisiko. Schätzung zwei bis vier Tage für Host, gemeinsam gebauten Helfer und isolierten Übergabetest. Keine SDK-Abhängigkeit.

1. **Datenfluss.** Bei aktivem `UseSalOpen` baut `ExecuteAssociation` einen schmalen Pfad auf. `SalOpenExecute` schreibt ihn vor jedem Start in dieselbe langlebige Abbildung. Nach erfolgreichem Prozessstart schließt der Host die Prozesshandles und kehrt zurück. Erst der Kindprozess dupliziert das Mapping und liest den Namen. Es fehlt die Garantie, dass ein Auftrag bis zur Übernahme durch seinen Empfänger denselben Inhalt behält. Zudem verlässt sich der Kopiercode auf einen Terminator und berücksichtigt die Kapazität des Zielfelds nicht korrekt. Welche Datei bei einer konkreten Benutzersitzung geöffnet wurde, ist nicht gemessen. [Host](https://github.com/Fla77y/Salamander/blob/bf51d3a696bb3e6641ff9df5ded8053ef10bf836/src/salamdr4.cpp#L1757) · [Empfänger](https://github.com/Fla77y/Salamander/blob/bf51d3a696bb3e6641ff9df5ded8053ef10bf836/src/salopen/salopen.cpp#L741)
2. **Änderung.** Pro Start ein eigenes Mapping mit Version, Nutzlänge in UTF-16-Codeeinheiten und terminierter Kopie erzeugen. Nur dessen lesbares Handle an das zugehörige Kind vererben, andere vererbbare Handles per expliziter Handleliste ausschließen. Das Kind hält so seine eigene Referenz bereits bei Rückkehr von CreateProcessW. Alle Teilfehler im Besitzer freigeben. Vor dem Kopieren Version, Region, Größenrechnung, Terminator und zulässige Länge prüfen. Unvollständige Angaben vor der Shell-Aktion abweisen. Keinen GUI-Thread auf das Ende der gestarteten Anwendung warten lassen. Den bestehenden Fallback nur mit gesicherter Identität verwenden. Die Eingangsseite der Shell-Aktion muss den ursprünglichen W-Pfad liefern, eine nachträgliche ACP-Konvertierung allein reicht nicht aus.
3. **Abnahme.** Erst ein isoliertes Übernahmemodell mit zwei regulären Aufträgen und unabhängigem, bestätigtem Empfang beider exakten Namen prüfen. Eine testseitige Schranke bestimmt die Leserreihenfolge, ohne reale Dateizuordnungen zu starten. Negative Vertragsdaten ausschließlich am neuen validierenden Decoder prüfen. Anschließend einen expliziten Testhelfer für ASCII, Nicht-ACP, lange Pfade, fehlgeschlagenen Kindstart und geschlossene Handles einsetzen. Debug/Release, Win32/x64 und DDE-kompatible asynchrone Rückkehr erhalten. Neue Testdateien in Registry und `Run-Tests` integrieren, danach `.\manage.cmd --test` und isolierte Shell-/Viewer-Regressionsläufe. Keine Änderung an fremden Standardzuordnungen.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/SHELL.md?plain=1#L19; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-SHELL-0001](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/SHELL.md?plain=1#L21-L32). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [9 historische Fundstelle(n), Originalzeilen 23–31](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/SHELL.md?plain=1#L23-L31).
