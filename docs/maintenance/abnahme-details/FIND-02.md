# Abnahmedetail – FIND-02

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 0 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/FIND-02.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/FIND-02.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#find-02); [Gruppenindex](FIND.md#find-02); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L33-L54), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/FIND.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="find-02"></a>

### [ ] FIND-02 – Positiver EFS-Fall (**P1**, TEILBELEGT)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **12.12., `24700ea0`:** Die bisher konfigurierte Datei fehlt. Windows ließ die genehmigte Ersatzdatei unverschlüsselt, sodass die EFS-Vorprüfung `--test-all` vor dem Plan stoppte. Eine lesbare, echte EFS-Fixture im Testkonto ist für den unveränderten Originaldialogtest erforderlich. [Nachweise](../Entwicklungsjournal.md#nachweis-2026-12-12-test-all).
- **Belegt / implementiert:** Kein separater positiver EFS-End-to-End-Nachweis in dieser Karte; Status TEILBELEGT ist keine EFS-Freigabe. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/FIND-02.md?plain=1#L24).
- **Offen / nächster fachlicher Schritt:** Geeignetes Volume, echte test-eigene verschlüsselte Datei mit Key/Userzugriff und Originaldialog EncryptedFixture prüfen; bei fehlender EFS-Fähigkeit BLOCKIERT statt PASS.
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#find-02); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Testeigene EFS-verschlüsselte Datei auf geeignetem Volume
  inklusive Key/Userzugriff; `EncryptedFixture` im ursprünglichen
  Legacy-Find; Attribute und Inhalt, Suchoptionen, Rechtefehler.
- **Abnahme:** Reale EFS-Fixture nachgewiesen, korrekte Suchtreffer und
  identische Bytes; fehlende EFS-Unterstützung nicht als PASS buchen.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2454–2464](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2454-L2464). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1433](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1433).
- **Fälle:** Testeigene EFS-verschlüsselte Datei auf geeignetem Volume
  inklusive Key/Userzugriff; `EncryptedFixture` im ursprünglichen
  Legacy-Find; Attribute und Inhalt, Suchoptionen, Rechtefehler.
- **Abnahme:** Reale EFS-Fixture nachgewiesen, korrekte Suchtreffer und
  identische Bytes; fehlende EFS-Unterstützung nicht als PASS buchen.
- **Quellen:** `LegacyFind-GuiCases.ps1`,
  `Test-SalamanderGui-LongPaths.ps1`.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste FIND-02](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L46-L54). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [2 historische Fundstelle(n), Originalzeilen 48–49](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L48-L49).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L53; kanonische ID-Anker im Gruppenindex. -->
