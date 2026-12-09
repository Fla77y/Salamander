# Auditdetail – AUD-VIEW-0001

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-view-0001); [Gruppenindex](VIEW.md#aud-view-0001); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/VIEW.md?plain=1#L7-L31), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/VIEW.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-view-0001"></a>

## AUD-VIEW-0001 – Abgelehnter SDK-103-Viewer bleibt als Auswahl erhalten

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** c4675e26: extrahierte produktive Kandidatenblöcke x86/x64 RED→GREEN, vier Hostbuilds und Verträge PASS; synthetischer Adapter ersetzt echte UI/SPL-Aufrufe. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1623).
- **Offen / nächster fachlicher Schritt:** Echte gemischte SPL-Hostmatrix für Normal-/Alternativliste, Ablehner/akzeptierten Kandidaten und explizite Handler-ID; null falsche View-/Verlaufseinträge. [Abnahmevertrag A0-01](../abnahme-details/A0-01.md#a0-01).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-view-0001); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 606–619](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L606-L619). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1623](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1623).

**P1 · CONFIRMED_STATIC · READY · STANDARD · A0/A8 · A0-01.** Risiko mittel, falscher Viewer und unzutreffender Verlauf. Schätzung 0,5–1,5 Tage. Minimaler Kontext sind `ViewFileInt`, SDK-103-`CanViewFile` und sein Hosttest. Unabhängig vom W-Dispatch.

Bei automatischer Auswahl eines passenden Maskeneintrags setzt `ViewFileInt` den endgültigen Zeiger auf den Kandidaten. Nach abgelehntem `CanViewFile` überspringt `continue` den Rest der Iteration. Ohne weiteren akzeptierten Treffer bleibt der Kandidat gesetzt, erreicht den Verlauf und später den produktiven `ViewFile`-Aufruf. Die Auswahl nach ausdrücklich angegebener Handler-ID hat einen eigenen Vertrag. [Zuweisung und Ablehnung](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/fileswn5.cpp#L1456) · [Öffnung](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/fileswn5.cpp#L1604) · [SDK](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/plugins/shared/spl_view.h#L60)

1. Im Testhost einen alten Viewer mit zählendem CanView/View und eine kurze ASCII-Datei verwenden. Normal- und Alternativliste jeweils mit genau einem Ablehner, Ablehner vor akzeptierendem Kandidaten und ohne Maskentreffer prüfen. Die ausdrückliche Handler-ID getrennt charakterisieren.
2. RED ist ein Öffnungsversuch für den abgelehnten letzten Kandidaten. Nur den automatischen Pfad ändern. Erst den lokalen Kandidaten prüfen, dann bei Akzeptanz den endgültigen Zeiger setzen. Gültige Listenreihenfolge und explizite ID erhalten. Ist kein Kandidat übrig, soll der bestehende Pfad für fehlenden Viewer greifen.
3. GREEN verlangt null View-Aufrufe und null neue Verlaufszeilen für den Ablehner sowie genau eine Öffnung des akzeptierenden Kandidaten. Ergänzung beim bestehenden Hostrunner registrieren. Native Teile über `.\manage.cmd --test`, Hostmatrix über Debug/Release ausführen. Bestehende SDK-103-Plugins, UI und Maskensyntax beibehalten.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/VIEW.md?plain=1#L21; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-VIEW-0001](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/VIEW.md?plain=1#L23-L31). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [2 historische Fundstelle(n), Originalzeilen 25–26](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/VIEW.md?plain=1#L25-L26).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/VIEW.md?plain=1#L30; kanonische ID-Anker im Gruppenindex. -->
