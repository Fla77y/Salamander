# Auditdetail – AUD-MGMT-0001

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-mgmt-0001); [Gruppenindex](MGMT.md#aud-mgmt-0001); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/MGMT.md?plain=1#L7-L35), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/MGMT.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-mgmt-0001"></a>

## AUD-MGMT-0001 – Einzelaufruf meldet nach erforderlichem GUI-SKIP erfolgreichen Abschluss

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** 48c3ffbb: synthetischer GUI-Kindprozess mit Exit 0/SKIP RED→GREEN; Einzelmodus Fehler, Sammlung erforderlicher SKIP, echter Exit 17 bleibt FAIL. 22502d0f bestätigte Vertrags-/Planprüfung. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2154).
- **Offen / nächster fachlicher Schritt:** Realen erforderlichen GUI-SKIP und tatsächlichen Gesamtlauf getrennt belegen; keine Testabschlußaufwertung aus Planprüfung. [Abnahmevertrag MGMT-02](../abnahme-details/MGMT-02.md#mgmt-02).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-mgmt-0001); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 382–401](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L382-L401). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 2154](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2154).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1601](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1601).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1533](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1533).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1525](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1525).


**P1 · CONFIRMED_RUNTIME · READY · STANDARD · A4/A8 · MGMT-02, MGMT-03.** Hohes Risiko für die Interpretation von Abnahmeläufen. Geschätzt ein Tag, zwei PowerShell-Funktionen und ein bestehender Regressionstest. Eigenständige Aufgabe.

1. **Befund und Ursache.** Der Zweig für `-ShortUnicodeParentOnly` kann bei verlustfrei darstellbarer Testwurzel eine SKIP-Zeile ausgeben und regulär zurückkehren. `Invoke-Native` erkennt den Marker eines direkt gestarteten GUI-Treibers ausschließlich im Sammelmodus. Ohne diesen Modus bleibt der Erfolgscode des Kindes wirksam. Der Manager erreicht seine allgemeine Erfolgsmeldung. Die SKIP-Zeile bleibt im Log sichtbar. Wer nur den Exitcode verwendet, kann einen ausgelassenen Einzeltest als erfolgreich verbuchen. [Manager, Zeilen 162–196](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/tools/Manage-Salamander.ps1#L162) · [GUI-Bedingung](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/tools/release/tests/Test-SalamanderGui-LongPaths.ps1#L4746)
2. **Realer Befund am Auditstand.** Auf Windows die unveränderte Funktion wie im bestehenden `Test-Manage-Native-Output.ps1` aus dem PowerShell-AST geladen, `Test-RunCollection.ps1` eingebunden und als Kind `cmd.exe /d /c echo SKIP: Fixture Test-SalamanderGui-LongPaths.ps1` über `Invoke-TestCase` und `Invoke-Native` ausgeführt. Ohne `-CollectFailures` normale Rückkehr. Mit `-CollectFailures` ein Ergebnis SKIP. Das ist ein Nachweis für den realen Auswertepfad mit synthetischem Kind. In diesem Versuch lief keine GUI.
3. **Änderung.** In `Invoke-Native` den Marker für den direkten GUI-Treiber unabhängig vom Sammelmodus lokal merken. Zuerst den realen Exitcode des Kindes auswerten. Anschließend beim erforderlichen SKIP im Einzelmodus die benannte Ursache an den Fehlerpfad geben, im Sammelmodus weiterhin `CurrentTestSkipReason` setzen. Die separate Liste zulässiger nativer Teil-SKIPs in `long_path_io` und die Reihenfolge von `Complete-TestRun` und Setup beibehalten.
4. **RED/GREEN und Abnahme.** In `tools/release/tests/Test-Manage-Native-Output.ps1` einen erfolgreichen Kindprozess mit SKIP-Ausgabe und GUI-Treiberargument einsetzen. Einzelmodus muss eine konkrete Auslassung signalisieren, Sammelmodus genau einen erforderlichen SKIP und null PASS für diesen Fall liefern. Negativkontrollen mit gewöhnlicher Erfolgszeile und echtem Kindfehler 17. Vor und nach der Änderung `pwsh -NoProfile -File tools/release/tests/Test-Manage-Native-Output.ps1`, dann `pwsh -NoProfile -File tools/release/tests/Test-TestRegistry.ps1`. Bestehende Registrierung über `--test` und `--test-all` nutzen. Anschließend auf einem geeigneten Windows-Testdesktop die Einzel- und Sammelausgabe vergleichen. Die Änderung betrifft den Manager, nicht den fachlichen GUI-Test.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/MGMT.md?plain=1#L27; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-MGMT-0001](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/MGMT.md?plain=1#L29-L35). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [4 historische Fundstelle(n), Originalzeilen 31–34](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/MGMT.md?plain=1#L31-L34).
