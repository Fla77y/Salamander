# Audit-Details – GUI

> Führender Aufgabenindex: [Code-Audit](../Code-Audit-und-Massnahmenkatalog-5.2.md). Nur passende Karten und Fundstellen lesen. [Archivindex](../archiv/INDEX.md).

<a id="aud-gui-0001"></a>

## AUD-GUI-0001 – WIC-Fehlerdiagnose meldet historische PictView-Helfer als fehlend

> Vollständige ursprüngliche Karte: [Zeilen 1401–1410](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1401-L1410). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 2144](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2144).

**P2 · CONFIRMED_STATIC · READY · SIMPLE · A4/A7/A8 · WIC-02, QA-03.** Mittleres Diagnoserisiko. Geschätzter Aufwand ein halber Tag für Treiber, bestehenden Vertragscheck und eine positive und negative Textfixture. Keine Abhängigkeit von einer Produktänderung.

1. **Ursache und Reichweite.** Der Manager setzt `$verifiedWic` erst nach erfolgreichem PictView-Hostaufruf und reicht `-WicViewerVerified` weiter. `Get-MissingPictViewRuntimeFiles` kehrt bei diesem Flag sofort zurück. Erhält der nachgeschaltete `Test-PluginLoadSmoke` anschließend einen blockierenden Dialog mit Text „PictView“, zählt sein Diagnosezweig trotzdem `SalPVEnv.exe` und `PVW32Cnv.dll` als Runtime-Dateien auf und kennzeichnet regulär fehlende Dateien mit „MISSING“. Das verschleiert die Ursache eines tatsächlichen Initialisierungsfehlers. Der vorhandene Fehler bleibt ein FAIL. Dieser statische Befund erklärt keinen der elf gemeldeten Fehlschläge. [Manager](https://github.com/Fla77y/Salamander/blob/bf51d3a696bb3e6641ff9df5ded8053ef10bf836/tools/Manage-Salamander.ps1#L794) · [Treiber](https://github.com/Fla77y/Salamander/blob/bf51d3a696bb3e6641ff9df5ded8053ef10bf836/tools/release/tests/Test-SalamanderGui-LongPaths.ps1#L3882).
2. **Korrektur.** In diesem Diagnosezweig bei bestätigtem WIC-Host den tatsächlichen Dialogtext, fehlende deklarierte Modulpfade und das Ergebnis des WIC-Vorlaufs ausgeben. Die beiden historischen Dateien ausschließlich im bestehenden, ausdrücklich unbestätigten Legacy-Vorlauf behandeln. Keine neue Runtime-Datei einführen. Erfolgsmeldung, Testtimeout, Ownerprüfung und unveränderte Unicode-Fixture bleiben gleich.
3. **RED/GREEN.** Den Aufbau der PictView-Fehlermeldung für einen synthetischen blockierenden Dialog mit und ohne WIC-Flag ausführen. Der WIC-Fall muss die ursprüngliche Dialogmeldung enthalten und darf fehlende proprietäre Helfer nicht als Laufzeitvoraussetzung benennen. Ein Fehler anderer Plugins behält dessen ursprüngliche Diagnose. Beide verweigerten Initialisierungen bleiben FAIL. Für eine UI-freie Fixture die reine Diagnoseformatierung innerhalb des Treibers separieren und über den bestehenden Vertragstest ausführen. Reihenfolge: `pwsh -NoProfile -File tools/release/tests/Test-GuiDriver-Contract.ps1`, `pwsh -NoProfile -File tools/release/tests/Test-PictViewRuntime-Prerequisites.ps1`, dann am Testdesktop `.\manage.cmd --test-plugin-load --debug` und `.\manage.cmd --test-plugin-load --release`. Bestehende Registrierung beibehalten. Kein ABI- oder Installer-Eingriff.

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

- [05.12.2026 – AUD-GUI-0001 (WIC-02 / QA-03 / MGMT-03; A4/A7/A8/A10).](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L2144)
- [Audit-Fortsetzung vom 25.11.2026 auf bf51d3a6.](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L571)
- [05.12.2026 – AUD-GUI-0001.](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2599)
- [05.12.2026 – AUD-GUI-0001.](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Testluecken-und-Abnahmeplan-5.2.md?plain=1#L2890)
