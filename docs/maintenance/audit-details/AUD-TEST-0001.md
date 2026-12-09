# Auditdetail – AUD-TEST-0001

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-test-0001); [Gruppenindex](TEST.md#aud-test-0001); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/TEST.md?plain=1#L7-L29), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/TEST.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-test-0001"></a>

## AUD-TEST-0001 – Kontinuitätsprüfung erkennt das Fehlen von A8 nicht

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** 4923e678: Kontinuitäts-Negativkontrolle RED→GREEN für A8–A10. Aktuelle unveränderte Prüfroutine enthält A0–A11 und Negativkontrollen A8–A11; Windows-PASS auf a4798ea3 dokumentiert. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1597).
- **Offen / nächster fachlicher Schritt:** Der historische Auftrag A8 ist VERIFIED; nicht neu implementieren. Bei Dokumentpflege unveränderte Strukturtests ausführen, kein Produkt-PASS daraus ableiten. [Abnahmevertrag MGMT-03](../abnahme-details/MGMT-03.md#mgmt-03).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-test-0001); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 402–413](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L402-L413). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1597](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1597).

**P2 · TEST_GAP · READY · SIMPLE · A8 · MGMT-03.** Mittleres Risiko für den Erhalt des Testvertrags. Schätzung ein halber Tag, eine Testdatei und die zugehörige Dokumentation. Unabhängig.

1. **Nachweis.** `Anforderungen.md` enthält A8 als eigenen Abschnitt. In `Test-DevelopmentContinuity.ps1` durchläuft die Prüfung fest `0..7`. Ein isoliertes Entfernen der achten Anforderung aus dem eingelesenen Text würde sämtliche geprüften Ausdrücke unverändert lassen. Der Test prüft außerdem für die bisherigen Vorgaben lediglich die Existenz der Überschriften. Dies belegt eine strukturelle Lücke, keine nachgewiesene Manipulation vorhandener Produkttests. [Vertragstest](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/tools/release/tests/Test-DevelopmentContinuity.ps1#L34)
2. **Umsetzung.** Die vorhandene Prüfung in derselben Datei auf den eingelesenen Text parametrieren und die erwartete Menge auf 0 bis 8 erweitern. Den historischen Schreibfehler in der Überschrift von A5 wie bisher akzeptieren. Eine Kopie des Eingabetextes ohne A8 im Speicher prüfen und die konkrete Fehlermeldung für A8 verlangen. Die Nutzerdatei bleibt die Quelle. Hieraus keine neue Behauptung über bestandene Produktregressionen ableiten.
3. **Test und Abschluss.** RED ist die noch akzeptierte A8-Entfernung. GREEN verlangt PASS für den aktuellen Originaltext und Ablehnung der Negativkontrolle aus dem richtigen Grund. `pwsh -NoProfile -File tools/release/tests/Test-DevelopmentContinuity.ps1`, anschließend `pwsh -NoProfile -File tools/release/tests/Test-TestGapTracker.ps1`. Dieselbe Testdatei läuft bereits über `Run-Tests`. Architekturunabhängiger Skripttest. Im Abnahmeplan nur MGMT-03 fortschreiben.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/TEST.md?plain=1#L19; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-TEST-0001](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/TEST.md?plain=1#L21-L29). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [2 historische Fundstelle(n), Originalzeilen 23–24](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/TEST.md?plain=1#L23-L24).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/TEST.md?plain=1#L28; kanonische ID-Anker im Gruppenindex. -->
