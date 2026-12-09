# Renamer: Unicode- und Langpfadumbau

> Historischer Migrationsnachweis vom 29./30.11.2026; kein aktueller Laufzeitstand. Maßgeblich für aktuelle Arbeit: [AUD-PLUGIN-REN-0001](audit-details/AUD-PLUGIN-REN-0001.md#aud-plugin-ren-0001), [AUD-TEST-PLUGIN-0001](audit-details/AUD-TEST-PLUGIN-0001.md#aud-test-plugin-0001), [AUD-PLUGIN-REN-0012](audit-5.2/Renamer-Regeln.md#aud-plugin-ren-0012), [UP-02](abnahme-details/UP-02.md#up-02), [UP-03](abnahme-details/UP-03.md#up-03), [QA-01](abnahme-details/QA-01.md#qa-01), [QA-03](abnahme-details/QA-03.md#qa-03) und [Übergabe](Arbeitsstand-und-Uebergabe.md). Die ältere Vollfassung ist [byteidentisch archiviert](archiv/2026-12-09-ea52c776/Renamer-Unicode-Status.md); dort vollständige Logs, SHA-/Binäridentitäten, Varianten, Fehler und konkrete Testbefehle lesen. Keine Statusaufwertung, Release NO-GO.

## Aktueller Stand 29.11.2026

Historischer Quellstand `907f2998beca8a79284c06f90ee6506698045a71`; nicht mit aktuellem HEAD oder nachfolgenden Windows-Nachweisen gleichsetzen. [Quellen- und Testidentität](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Renamer-Unicode-Status.md?plain=1#L3-L6).

### Win32-Fehlerdiagnose und Windows-Nachweis (J-20261130-01)

[Historischer RED/GREEN- und Diagnosenachweis, vollständiger Wortlaut](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Renamer-Unicode-Status.md?plain=1#L7-L12). Neuere Belege über die Einzelkarten prüfen.

### Neuer Windows-Nachweis und Korrekturkandidat (J-20261129-05)

[Historischer RED/GREEN- und Diagnosenachweis, vollständiger Wortlaut](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Renamer-Unicode-Status.md?plain=1#L13-L18). Neuere Belege über die Einzelkarten prüfen.

### Verbundene Implementierung

- Exakter UTF-16-Auswahlsnapshot vor dem Dialogthread; optionaler Menüvertrag V2 einschließlich ursprünglicher Fehler-/Overwrite-Dialoge und Hostsortierung. Normale, letzte und verzögerte Menüaufrufe verhandeln dieselbe Erweiterung. SDK 103, CFileData-Layout und V1 bleiben unverändert.
- Originaldialog und Bedienabläufe mit W-Regel-ComboBoxen, W-Manual-Edit, CR/LF-Snapshot, Variablen/Regex, Masken, rekursivem Einlesen, Vorschau, Sortierung, Dateiscript, Zyklusnamen und Undo verbunden. Regex verwendet dieselbe Engine, instanziiert für UTF-16-Code-Units; keine Behauptung einer neuen Codepoint-Regex-Semantik. Ressourcen unverändert. Die erlaubte WinLibLT-Erweiterung wählt A/W-Dispatch nach dem tatsächlichen Fenster, ohne Ownership- oder SDK-VTable-Umbau.
- Versionierte UTF-16-Persistenz für Regeln, Historien und Editor-Konfiguration. Legacy-Werte nur bei verlustfreiem ACP-Roundtrip innerhalb der alten Puffergrenze. W-Prozessstart, W-Temppfade, exklusiv erzeugte Dateien und nichtrekursiver Cleanup nur bekannter eigener Namen. Originale Editorvariablen einschließlich DOS-/Umgebungsvariablen und Breitenangaben erhalten. Editorlisten explizit UTF-16LE mit BOM; Filter behalten verlustfrei darstellbares ACP, andernfalls UTF-8. Externe Tools müssen das Format unterstützen; mehrdeutiges UTF-8 ohne BOM aus einem ACP-Filter wird nicht geraten.
- Aktive Verzeichnisidentitäten verhindern Rekursionszyklen; neu erzeugte Tempverzeichnisse werden vor Nutzung auf Directory-/Reparse-Attribute geprüft, und der Vergleichspuffer beim Textimport wird vor der Edit-Mutation reserviert; Find- und Prozess-/Pipe-/Dateihandles werden auch bei Allokationsfehlern freigegeben. Zu große stderr-Dateien werden vor Allokation abgewiesen. Überlaufende Capture-Referenzen werden in ANSI-/W-Validierung und Expansion begrenzt und als ungültige Referenz abgelehnt (AUD-PLUGIN-REN-0012).
- CreateProcess besitzt eine gesonderte Pfadgrenze. Ein vom Dateisystem gelieferter kurzer Prozess-/Arbeitsverzeichnispfad wird ausschließlich nach Nachweis derselben Volume-/File-ID verwendet; der ursprüngliche Handle bleibt gegen Ersetzung gehalten. Fehlt ein brauchbarer Pfad oder lehnt Windows den Start ab, bleibt es bei einer Fehlermeldung, ohne alternative Dateiidentität. Relative Editor-/Shellbefehle behalten die bisherige Suche.

### Ausgeführte Nachweise

[Alle damaligen Build-, ABI-, nativen und GUI-Nachweise mit exakten Zahlen, Logs und Grenzen](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Renamer-Unicode-Status.md?plain=1#L27-L50). Spätere Nachweise können einzelne RED/BLOCKED-Fälle überholen; keinen historischen Gesamt-PASS behaupten.

### Konkrete Blockaden und nächster Schritt

Die damaligen konkreten Blockaden einschließlich unabhängiger CreateProcessW-Fehler 3/267, Desktopaktivierung und Standardrunner-RED sind [vollständig erhalten](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Renamer-Unicode-Status.md?plain=1#L51-L57). Weiterhin vor Freigabe prüfen: UNC/SMB/ReFS, Mehrvolumen/ADS, Reparse-/Ersetzungsrennen, Speicher-/Crash-/Abbruchfehler, vollständige externe Tool-Parität; AUD-PLUGIN-REN-0002/0004/0006 bleiben in ihrer ursprünglichen Aufgabenlage zu prüfen. Ein älterer vorgeschlagener Folgebefehl ist nicht der aktuelle nächste Schritt; A11 und Übergabe gelten.

## Arbeitsschritte

[Historischer Zwischenstand, vollständiger Wortlaut](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Renamer-Unicode-Status.md?plain=1#L58-L64).

## Nachweise und Grenzen

[Historischer Zwischenstand, vollständiger Wortlaut](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Renamer-Unicode-Status.md?plain=1#L65-L74).

Erstarchiv: [Fassung vor A12](archiv/2026-12-09-af4d0e1f/Renamer-Unicode-Status.md).
