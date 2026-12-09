# Abnahmedetail – FIND-05

> A12/3: Verbindliche Kriterien aus dem bisherigen zentralen Plan unten; 0 historische Verweiszeilen wurden in die [unveränderte Originalkarte](../archiv/2026-12-09-18435806/abnahme-details/FIND-05.md) bzw. [deren festen Quellstand](https://github.com/Fla77y/Salamander/blob/1843580624d305e4bcacda886956630e282da6c6/docs/maintenance/abnahme-details/FIND-05.md) ausgelagert. Alle ursprünglichen Linkziele, Belege und Reihenfolgen sind dort erhalten. Bei Bezug gezielt lesen; keine Statusänderung.

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#find-05); [Gruppenindex](FIND.md#find-05); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L199-L244), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/FIND.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="find-05"></a>

### [ ] FIND-05 – Nebenläufigkeit und Fehlerpfade (**P2**, OFFEN)

#### Arbeitsstand und nächste Abnahme (09.12.2026)

- **Belegt / implementiert:** 08.12. native Suchregel-Snapshots und Suchabbruch auf 65f222a0 x64/Win32 PASS; neue Mapping-, Regex-Fortschritt-, verspätete Fertigmeldung- und Cancel-Fälle vorbereitet. [Maßgeblicher Nachweis](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/abnahme-details/FIND-05.md?plain=1#L31).
- **Offen / nächster fachlicher Schritt:** Mappingfehler-Injektion in Baseline Release/Debug RED, Unicode-Environment korrigiert; Debug-Gegenlauf RED (Modal-Timeout), Mapping-Handle-Wrapper produktseitig korrigiert, beide Baselines erneut gezielt prüfen ([Journal](../Entwicklungsjournal.md#nachweis-2026-12-09-find-map-quiet-fix)); keine Änderung der Assertions. Native Teilergebnisse nicht auf parallele Originaldialoge übertragen. Reale Fehler-/Nebenläufigkeits-/Abbruchtests und unabhängige Unicode-Ergebnis-/Quellassertions ausführen. [Ergänzende Fachquelle](../audit-details/AUD-FIND-0003.md).
- Status und Priorität führt allein der [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#find-05); kein neuer Lauf, keine Schließung. Datierte ältere Aussagen unten nur historisch verwenden; vor Bearbeitung HEAD und verlinkte Originalbelege abgleichen. Aktuelle projektweite Reihenfolge: [Übergabe](../Arbeitsstand-und-Uebergabe.md).

#### Verbindlicher Abnahmevertrag (aus zentralem Plan, unverändert)

- **Fälle:** Cancel während Enumeration/Content-Grep/Regex,
  Dateiänderung zwischen Suche und Aktion, Junction-Zyklus,
  Access Denied, gesperrte Quelle, verschwindender Netzwerkpfad.
- **Abnahme:** Keine falsche Resultatszuordnung, kein Hänger,
  unbeschädigte Daten, aussagekräftiges Fehlerlog, sauberes Ende.

#### Technische Details und Nachweise

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2541–2561](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2541-L2561). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**08.12.2026 – Fehlgeschlagene Ansichtsabbildung (FIND-05; IMPLEMENTED_UNVERIFIED).** Der isolierte Legacy-Find-Baseline-Fall fordert für eine Unicode-Fixture einen inkompatiblen Schreibzugriff auf deren schreibgeschütztes Mapping an. Er verlangt, dass die ursprüngliche Suche beendet wird und genau einen Logeintrag, den exakten Treffer aus der folgenden Wurzel, freigegebene Handles und unveränderte Quelldaten liefert. Gemeinsamer GUI-Treiber und Session-Adapteranker aktualisiert; Fall bleibt im Session-Runner wegen isolierter Instrumentierung BLOCKED. Windows-Gegenlauf samt Laufzeit-RED/GREEN ausstehend.

**08.12.2026 – Regex-Fortschritt bei mehreren Dateiabbildungen (FIND-04/05; IMPLEMENTED_UNVERIFIED).** Der isolierte Legacy-Find-Baseline-Fall erzeugt eine Unicode-Datei größer als der reguläre Abbildungsausschnitt und prüft je einen verankerten Treffer nach einer langen Zeile und über der Ausschnittgrenze, vollständigen Nichttreffer, exakte Ergebnisidentität und Quellhash. Die bestehende Manager-/Registry-Zuordnung bleibt gültig. Windows-Gegenlauf samt Laufzeit-RED/GREEN ausstehend.

**08.12.2026 – Verspätete Worker-Fertigmeldung, IMPLEMENTED_UNVERIFIED.** Der vorhandene `Cancel`-Fall liefert während des blockierten zweiten Suchlaufs eine Fertigmeldung mit der Kennung des ersten. Er prüft, dass der neue Suchlauf aktiv bleibt, der Stopptastenbefehl weiter wirkt und ein Folgelauf erfolgreich endet. Bestehende Registrierung in der isolierten Testsuite und BLOCKED-Regel im Session-Runner geprüft. Windows-/GUI-Ausführung und weitere Parallel- und Fehlerfälle stehen aus.

**08.12.2026 – Atomare Abbruchanforderung, IMPLEMENTED_UNVERIFIED.** Der vorhandene `Cancel`-Fall erhält einen zweiten deterministischen Stop vor der Enumeration bei aktivem Regex. Nach erneutem Start prüft er den exakten Unicode-Ergebnispfad und die Quelldaten. Der automatisierte Quellvertrag verlangt atomare Übergabe beim Threadstart, Stop und Workerabschluss. Der Manager erfasst den Fall über die isolierte Find-Suite. Der Session-Runner weist diese Suite weiterhin wegen ihrer Startprofile und Instrumentierung als BLOCKED aus. Keine Windows-/MSVC-/GUI-/CI-Ausführung.

**08.12.2026 – `65f222a0`.** Suchregel-Snapshots und Suchabbruch nativ unter x64/Win32 PASS, ebenso Ressourcen-/Quellvertrag des Legacy-Dialogs. Parallele Originaldialoge und Fehleraufbereitung im aktiven Worker weiterhin offen.

**05.12.2026 – AUD-FIND-0003.** Indexstatus auf implementiert/teilverifiziert nachgeführt. Die vorhandenen Snapshot- und Originaldialognachweise stehen in J-20261204-17. Parallele Dialoge und Filterfehler im echten Worker bleiben offen.

J-20261204-17 / AUD-FIND-0003: Besitzende Ignore-Snapshots je Suchwurzel und synchronisierte Veröffentlichung. Quellen-RED/GREEN, native x86/x64-Prüfung, vier VS-2026-Hostbuilds und Originaldialogfälle Baseline/UnicodeRootIgnore in Debug und Release x64 mit Workspace-TEMP auf `158258b366c2bca1e322618b50a33c96b543c74a` belegt. Produkt und Tests sind bei der Übernahme `81123da44def06c7c26ff9c8e44e1d9dadd263cd` identisch. Worker-Fehlerinjektion und Parallel-GUI-Matrix bleiben offen.
- **Fälle:** Cancel während Enumeration/Content-Grep/Regex,
  Dateiänderung zwischen Suche und Aktion, Junction-Zyklus,
  Access Denied, gesperrte Quelle, verschwindender Netzwerkpfad.
- **Abnahme:** Keine falsche Resultatszuordnung, kein Hänger,
  unbeschädigte Daten, aussagekräftiges Fehlerlog, sauberes Ende.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste FIND-05](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L222-L244). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [20 historische Fundstelle(n), Originalzeilen 224–243](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L224-L243).
