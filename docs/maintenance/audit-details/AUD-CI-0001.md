# Auditdetail – AUD-CI-0001

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-ci-0001); [Gruppenindex](CI.md#aud-ci-0001); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/CI.md?plain=1#L7-L30), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/CI.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-ci-0001"></a>

## AUD-CI-0001 – Vorprüfung am Entwicklungsbranch führt die tatsächliche Test-Registry nicht aus

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** 4923e678 Registry-/Kontinuitätsintegration lokal PASS; fe97e3d1 Push-/PR-Filter beider öffentlichen Testeinstiege RED→GREEN (137 Quellen, 94 Skripte, Session --check). Kein GitHub-Push-Run nachgewiesen. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2158).
- **Offen / nächster fachlicher Schritt:** Tatsächlichen Workflow-Run auf zutreffendem SHA/Trigger nachweisen; fehlende Runs/Berechtigungen untersuchen, keine lokale Vertragsprüfung als CI-PASS werten. [Abnahmevertrag BUILD-02](../abnahme-details/BUILD-02.md#build-02).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-ci-0001); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 414–427](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L414-L427). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 2158](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2158).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1597](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1597).

**P2 · TEST_GAP · READY · SIMPLE · A3/A4/A8 · BUILD-02, MGMT-03.** Mittleres Risiko für unbemerkte Auslassungen. Schätzung ein halber Tag, ein Workflow und dessen Vorprüfung. Unabhängig.

1. **Nachweis.** Der Job `contracts` im Workflow `pr-test-gap-preflight.yml` startet acht benannte Skripte, darunter den Gap-Tracker und das Plugin-Inventar. `Test-TestRegistry.ps1` ist nicht in der Liste. Die Trigger berücksichtigen Änderungen an `tools/release/**`, aber alleinige Änderungen an `tools/Manage-Salamander.ps1`, `tools/tests/**` und `src/vcxproj/tests/**` lösen diesen Job nicht aus. Dadurch kann ein Einzel-Push die Zuordnung zwischen Manager, Quellen und Registry ändern, ohne dass dieser Job den echten Registry-Vertrag prüft. Lokal hat der Registry-Test am Auditstand bestanden. [Trigger und Job](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/.github/workflows/pr-test-gap-preflight.yml#L6) · [Registry und Negativkontrollen](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/tools/release/tests/Test-TestRegistry.ps1#L10)
2. **Umsetzung.** Die drei genannten Trigger bei Push und PR ergänzen, `Test-TestRegistry.ps1` in die bestehende Liste aufnehmen, die Exitcode-Prüfung beibehalten. Neue Testquelle, die unregistriert bleibt, muss auch dann im CI auffallen, wenn sich ausschließlich `tools/tests` ändert.
3. **Abnahme.** Zuerst die drei im vorhandenen Registry-Test injizierten Fälle (fehlend, zusätzlich, doppelt) nachvollziehen. `pwsh -NoProfile -File tools/release/tests/Test-TestRegistry.ps1` ausführen. Nach der Änderung tatsächlichen CI-Lauf des Jobs mit SHA, Trigger und Ergebnis verlinken. Lokaler Parserfolg allein reicht für diesen Workflow-Vertrag nicht. Keine Änderungen am Testselektor und keine neuen Opt-ins erforderlich.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/CI.md?plain=1#L21; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-CI-0001](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/CI.md?plain=1#L23-L30). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [5 historische Fundstelle(n), Originalzeilen 25–29](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/CI.md?plain=1#L25-L29).
