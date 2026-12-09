# Abnahmedetail – FIND-04

> Führender Status: [Abnahmeplan](../Testluecken-und-Abnahmeplan-5.2.md#find-04); [Gruppenindex](FIND.md#find-04); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L70-L198), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/abnahme-details/FIND.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="find-04"></a>

### [ ] FIND-04 – Erweiterte Funktionen und Ergebnisaktionen (**P1**, TEILBELEGT)

> Vollständige ursprüngliche ID-Sektion: [Zeilen 2473–2540](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2473-L2540). Historische Aussagen sind mit neueren Nachweisen und HEAD abzugleichen; "Dokumentkopf" verweist auf den archivierten Originalstand.

**08.12.2026 – Ganzwortgrenzen bei ANSI-Bytewerten (FIND-04/05; IMPLEMENTED_UNVERIFIED).** Zwei zusätzliche Abfragen im isolierten Baseline-Fall vergleichen links und rechts von einem Wort Buchstaben, Trennzeichen und Unterstriche in normaler und Regex-Suche. Die unabhängige Windows-Klassifikation des Testprozesses bestimmt die verwendeten Bytewerte. Der Manager erfasst dieselbe Baseline, der Session-Runner blockiert den isolierten Fall weiterhin. Windows-Gegenlauf samt Laufzeit-RED/GREEN ausstehend.

**05.12.2026 – AUD-FIND-0004.** Statischer Neuabgleich auf `5295096829b2cca1af02d5cc1c6aed0020fd4ae3` belegt die ANSI-Verzeichnisgrenze des Originalbefehls Focus File. Unterlagen zum notwendigen GUI-Fall mit Unicode-Elternverzeichnis sind im Audit verlinkt.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1627](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1627).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1607](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1607).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1605](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1605).

**25.11.2026 – neuer Teilnachweis:** Vollregression `bf51d3a696bb3e6641ff9df5ded8053ef10bf836` 132/0/33; siehe QA-03 und Entwicklungsjournal J-20261125-33. Kein Abschluss dieser ID; bisherige offene Abnahmebedingungen bleiben bestehen.

- [Historischer Eintrag: 25.11.2026 – Vollregression GREEN auf 8c136b618abe727e92243bd215941afb40bbdbb2: sauberer Quellstand; isolierter ShellClipboard Debug 50/50 und Release 50/5 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L86) — vollständigen Wortlaut bei Bezug lesen.

**25.11.2026 – Recycle-Restore Opt-in GREEN auf `1d278190`:** `--test-recycle-restore --debug/--release` je vier Fälle PASS (kurze Unicode-Datei, lange Unicode-Datei/-Verzeichnis, Legacy Find RecycleRestore), 411 UTF-16-Einheiten, 17,874/16,747 s (`manage-20261125-140706-101-2d215e.log`, `manage-20261125-140724-414-85c282.log`).

Technische Maßnahmen: [AUD-FIND-0001](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-find-0001), [AUD-FIND-0002](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-find-0002), [AUD-FIND-0003](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-find-0003).

- [Historischer Eintrag: 25.11.2026, verbleibender ShellClipboard-RED nach direkter IDataObject-Publikation (22279c58bd24a2af626d191fb0b22680a37b58dc): sauberer Windows-Checkout, m …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L92) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 25.11.2026, erneuter Debug-ShellClipboard-RED auf produktgleichem Stand e4a1413be17caccde7535daeb92fac10c9f83b3f: uninstrumentiert 1 PASS/1 FAIL/8 nicht au …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L94) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 25.11.2026, 02:52:46–03:09:42 CET: instrumentierte Vollregression RED 129 PASS / 1 FAIL / 35 SKIP; neuer F8-Fehler. Originaltranskript manage-20261125-0252 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L96) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 25.11.2026, instrumentierter Debug-ShellClipboard-Wiederholungslauf GREEN (10/10 PASS). Benutzerprotokoll: Fast-forward 625abf6→97a2750fa2ac5a6b4e09f3d6a62 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L98) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 25.11.2026, instrumentierter Debug-ShellClipboard-Lauf RED (0 PASS / 1 FAIL / 9 nicht ausgeführt). Fast-forward d1ab20b→625abf62e69043306ff4faa4c21164fe88a …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L100) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 25.11.2026, Debug-ShellClipboard-Wiederholung RED (1 PASS / 1 FAIL / 8 nicht ausgeführt). Benutzerprotokoll: Fast-forward 33a7b97→d1ab20bc623c6a12f86e30dc0 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L102) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 25.11.2026, isolierter Debug-ShellClipboard-Gegenlauf GREEN (1/1). Benutzerprotokoll: Fast-forward 85d81c1→33a7b974b2bfc9fcd0925d985c1e62b4f2509f81 (kein s …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L104) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 25.11.2026, 02:21:43–02:38:01 CET: Vollregression RED, 129 PASS / 1 FAIL / 35 SKIP. Sauberer HEAD 85d81c1c7fb21de2962668af718f6fa83cd4c989, manage.cmd --te …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L106) — vollständigen Wortlaut bei Bezug lesen.

**25.11.2026, `51683c3`, Vollregression 110 PASS/0 FAIL/35 SKIP:** Legacy Find 74/74 inklusive UnicodeFindShortcut, ViewUnicode 10/10, keine überlebenden Prozesse; EFS/NearLimit/Restore-Opt-ins SKIP. Siehe J-20261125-06. Keine pauschale Schließung.

**25.11.2026, `48db923`:** Release-Gegenlauf 37/37 PASS ohne Produkt-/Teständerung, einschließlich zuvor am Fokusguard abgebrochenem UnicodeFindShortcut. Debug 37/37 auf `2ecd472`; Volltest und übrige Abnahme offen. Siehe QA-03/J-20261125-05.

**25.11.2026, `2ecd472`:** Legacy Find Release 36/37 (UnicodeFindShortcut vor Shortcut am Fokusguard abgebrochen), Debug 37/37, ViewUnicode je 5/5. Externe Desktop-Interferenz im selben Volltest belegt; isolierter Release-Gegenlauf offen. Siehe QA-03/J-20261125-04.

**25.11.2026, `8b9a31b`:** Legacy Find 37/37 Debug und 37/37 Release; ViewUnicode je fünf Wiederholungen PASS, keine überlebenden Prozesse. Gesamtregression 108/2/35; keine pauschale Find-Abnahme.

**24.11.2026, `aae7e76c`, `--test-all` 109/0/32, Log `manage-20261124-212327-502-ccc951.log`:** Legacy Find 37/37 je Variante und ViewUnicode 5/5 je Variante PASS; Opt-ins und verbleibende Funktionen offen.
- **24.11.2026, `ae0a043a`, `--test-all` 97/0/0 auf Sammlungsebene:** 74/0/0, beide Editorfälle mit nicht-MSIX-Host PASS. Log `manage-20261124-175557-853-fded7d.log`.
> Historischer identischer Nachweis: [Originaljournal, Zeile 566](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L566).
> Historischer identischer Nachweis: [Originaljournal, Zeile 560](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L560).
> Historischer identischer Nachweis: [Originaljournal, Zeile 554](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L554).
> Historischer identischer Nachweis: [Originaljournal, Zeile 540](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L540).
> Historischer identischer Nachweis: [Originaljournal, Zeile 534](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L534).
> Historischer identischer Nachweis: [Originaljournal, Zeile 528](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L528).
> Historischer identischer Nachweis: [Originaljournal, Zeile 522](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L522).
> Historischer identischer Nachweis: [Originaljournal, Zeile 516](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L516).
> Historischer identischer Nachweis: [Originaljournal, Zeile 509](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L509).
- **24.11.2026, SHA `8a6de88`, 15:28–15:32:** Debug-Editor-GUI trotz erfolgreichem PowerShell-Kontrollstart weiterhin `NOT_STARTED`; eigener Dialog `Open Salamander` sichtbar. Produktkorrektur mit explizitem `lpApplicationName` kompiliert nun, beseitigt Fehler aber **nicht**. Neue diagnose-only Abfrage beschrifteter Static-Controls des test-eigenen Dialogs über PID-geprüftes `SendMessageTimeout(WM_GETTEXT, 750 ms)`, ohne Dismiss/Retry; Windows-Nachtest ausstehend. FIND-04 bleibt offen.
- **24.11.2026, 15:12, SHA `3820e636`:** Neuer `CreateConfiguredEditorProcessA`-Aufruf innerhalb `HANDLES(...)` **C2039, Debug-Build FAIL**, isolierter Legacy-Find-GUI-Build ebenfalls FAIL; keine neuen GUI-Produktbelege. **Korrektur nach dem Lauf:** direkter `HANDLES(CreateProcess(GetExplicitEditorApplicationName(expCommand), ...))`, mit unverändertem Handle-Monitoring und Legacy-Fallback; Test ergänzt, nicht unter Windows ausgeführt. FIND-04 bleibt TEILBELEGT.
- **24.11.2026, 15:02; SHA `3119af03`, realer Debug-GUI-Lauf:** 36 PASS/1 FAIL/0 SKIP; PowerShell-Host-Preflight erfolgreich, `ExternalEditorNative` erfolgreich, *nur* tatsächlicher `ExternalEditor` FAIL mit `NOT_STARTED`. Neuer enger Produkt-Fix (absolute existierende `.exe` als explizites `lpApplicationName` in `CreateProcessA`; sonst Legacy-Fallback), nativer Test `editor_process_launch.cpp`, statischer Vertrag und Eigentümer-Fensterdiagnose eingecheckt, **MSVC-/GUI-GREEN auf neuem HEAD ausstehend**. Nicht als geschlossen markieren.
- **24.11.2026, SHA `9f524264`:** Die PowerShell-Editor-Kontraktprüfungen im echten Windows-`--test` sind PASS, aber der GUI-Editorlauf wurde wegen vorhandener Salamander-Instanz **vor Produktausführung blockiert**; die eigentliche Änderung ist nicht GUI-verifiziert. Der PowerShell-Editor erhält einen absoluten, korrekt zitierten `-File`-Pfad; vor dem eigentlichen GUI-Edit-Befehl wird der konkrete `pwsh.exe`-Host mit einem test-eigenen File unabhängig geprüft und die Fixture nachweisbar zurückgesetzt. So unterscheiden wir Host-/Policy-Fehler von Produkt-CreateProcess-Fehlern. Die Vertragsprüfung erzwingt Vorlauf und Zurücksetzen des Statusmarkers (`be853b54`). Beide Editorvarianten bleiben erhalten; Ausführungsrichtlinie bleibt unverändert. `ExternalEditorNative` und strenge Original-/Nachbar-/Argumentprüfungen bleiben bestehen. Vorhandenes Debug-FAIL `NOT_STARTED` nicht als behoben markieren, bis erneuter realer Lauf bestanden ist.
- **24.11.2026:** Debug-Legacy-Find 36 PASS, 1 FAIL; originaler PowerShell-`ExternalEditor` meldet `NOT_STARTED`, Native-Vergleich PASS. Beide Szenarien bleiben erhalten, Verhalten und Root Cause offen.

- **Lücke:** 72 GUI-Szenarien bestanden, aber nicht alle Kombinationen
  von Advanced, Regex, Ignore, zeitlichen Attributen, Mehrfachauswahl,
  Viewer, Editor, Shell, Clipboard und langen Treffern.
- **Abnahme:** Relevante Legacy-Verhaltensmatrix mit positiven,
  negativen und kombinierten Fällen; GUI/A11y-Ergebnistext,
  Fokus und Shortcut-Treue; kein Ersatzdialog.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste FIND-04](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L140-L198). Die einschlägigen Belege und früheren Entscheidungen bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [52 historische Fundstelle(n), Originalzeilen 142–193](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L142-L193).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/abnahme-details/FIND.md?plain=1#L197; kanonische ID-Anker im Gruppenindex. -->
