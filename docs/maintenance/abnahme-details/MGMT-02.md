# Abnahmedetail – MGMT-02

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 1 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/MGMT-02.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/MGMT-02.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#mgmt-02); [Gruppenindex](MGMT.md#mgmt-02); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/MGMT.md?plain=1#L49-L90), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/MGMT.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="mgmt-02"></a>

### [ ] MGMT-02 – Fehler- und Isolationsverhalten (**P1**, TEILBELEGT)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **Belegt / implementiert:** 05.12. Cross-Volume-Preflight auf 72d870e5 RED→GREEN; 05.12. Standard-Preflight auf a4d85b48 81/81 GREEN (stale Pfade). [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/MGMT-02.md?plain=1#L24).
- **Offen / nächster fachlicher Schritt:** Fehler-/Help-/Isolationsmatrix auf aktuellen Stand; required GUI-SKIP darf nicht als Erfolg gelten. Fremde Prozesse niemals beenden. [Ergänzende Fachquelle](../audit-details/AUD-MGMT-0001.md).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#mgmt-02); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Vorhandene Salamander-Instanz, gesperrter Desktop, fehlendes
  MSVC/SDK, ungültige Parameter, fehlgeschlagener Worker, Unterbrechung,
  abweichender SHA, verlorenes Plugin; Clipboard/Temp/Registry-Snapshot.
- **Abnahme:** Nonzero-Exit, verständliche Diagnose, keine fremden Prozesse
  beendet, keine unbeabsichtigte Löschung, kontrolliertes Cleanup und
  keine gefälschten PASS-Meldungen.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2071–2095](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2071-L2095). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**05.12.2026 – `72d870e5afce16b5d774a7bd57a9796711e7cdd1`.** Shared Win32-Volume-GUID statt administrativer Storage-CIM-Abfrage im Cross-Volume-Preflight und der isolierten GUI-Fixture. Vertrag RED → GREEN, regulärer rekursiver Preflight PASS, Session-Plan unverändert. Standard-TEMP-Startblockaden bleiben offen.

Technische Maßnahmen: [AUD-MGMT-0001](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-mgmt-0001).

**24.11.2026, `28c18a48`, `--build-clean --test --setup` PASS, Log `manage-20261124-215448-380-d3341c.log`:** Laufzeitausgabe erneut bei Erfolg belegt. Fehler-/Help-Gegenlauf weiterhin offen.

**24.11.2026, `aae7e76c`, `--test-all` 109/0/32, Log `manage-20261124-212327-502-ccc951.log`:** Aggregations-, Exitcode-, GUI-Warte- und Isolationsverträge PASS; neue Laufzeitausgabe bei Erfolg bestätigt, Fehler-/Help-Gegenlauf offen.

**24.11.2026, Nutzerauftrag (A4 / MGMT-01, MGMT-02):** Gesamtlaufzeit eines `manage.cmd`-Aufrufs am Ende ausgeben. In `tools/Manage-Salamander.ps1` startet eine monotone `System.Diagnostics.Stopwatch` am Skripteinstieg; der bestehende `finally`-Block gibt vor `Stop-Transcript` die Laufzeit als `Gesamtlaufzeit: HH:mm:ss.fff` (Gesamtstunden auch über 24 h) aus, auch bei regulär abgefangenen Fehlern und Hilfe. Die Zeit umfasst alle angeforderten Schritte einschließlich Wartezeiten, nicht den nachgelagerten Transcript-Abschluss/Clipboard-Export oder den Prozessstart des CMD-Wrappers. Exitcodes, bestehende Protokollierung und Clipboard-Verhalten unverändert. Keine Testdateien geändert (A8), kein neuer Windows-Lauf belegt. Nächster Schritt: `manage.cmd --help` (Exit 0), `manage.cmd --invalid-option` (Exit 1), jeweils Laufzeit im Terminal/Log prüfen; anschließend der noch ausstehende `manage.cmd --test-all`. Release NO-GO unverändert.
- **24.11.2026, neu implementiert, Windows-GREEN ausstehend:** `manage.cmd` wartet vor GUI-sensitiven Testaktionen bei bereits laufenden `salamand.exe`-Prozessen mit einmaliger PID-Meldung und 1-s-Polling auf deren reguläres Schließen; setzt anschließend ohne Rückfrage fort. Keine Prozesse werden beendet, Ctrl+C bleibt wirksam. Nach einem GUI-Fall verbleibende Prozesse werden weiterhin als Sicherheitsfehler behandelt, nicht als normales Warten kaschiert. Neuer simulierter Regressionstest `Test-Manage-GuiWait.ps1` in `--test` registriert, statisch geprüft.
- **24.11.2026, 14:02, SHA `a928794c`:** `manage.cmd --test` tatsächlich **PASS**; 66 Skripte vom PowerShell-AST-Parser geprüft, fehlerhafte Negativfixture erkannt; Fehleraggregation/GUI-Sicherheitsvertrag und Kontinuitätstest PASS. Parserfehler von 13:56 damit behoben. Vollständige Fehler-/Isolationsmatrix bleibt TEILBELEGT.
- **24.11.2026, 13:56:** `--test` auf `8a5cb99d` **FAIL** wegen ungültiger `$id:`-Interpolation im neuen Kontinuitätstest. `${id}:` korrigiert. Neue PowerShell-AST-Parser-Vorprüfung sammelt Syntaxfehler vor dem Restlauf; auf Windows nach Fix noch nicht ausgeführt. Status bleibt TEILBELEGT.
- **24.11.2026:** Sammeltest-Infrastruktur mit PASS/FAIL/SKIP-JSON und nonzero-Gesamtergebnis implementiert; Windows-Sammlertest im `--test` PASS; isolierte Legacy-Find-Szenarien laufen nach FAIL weiter (36 PASS/1 FAIL). Cancellation/GUI-Sicherheitsmatrix nicht vollständig bewiesen.

- **Fälle:** Vorhandene Salamander-Instanz, gesperrter Desktop, fehlendes
  MSVC/SDK, ungültige Parameter, fehlgeschlagener Worker, Unterbrechung,
  abweichender SHA, verlorenes Plugin; Clipboard/Temp/Registry-Snapshot.
- **Abnahme:** Nonzero-Exit, verständliche Diagnose, keine fremden Prozesse
  beendet, keine unbeabsichtigte Löschung, kontrolliertes Cleanup und
  keine gefälschten PASS-Meldungen.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste MGMT-02](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/MGMT.md?plain=1#L76-L90). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [8 historische Fundstelle(n), Originalzeilen 78–85](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/MGMT.md?plain=1#L78-L85).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/MGMT.md?plain=1#L89; kanonische ID-Anker im Gruppenindex. -->
