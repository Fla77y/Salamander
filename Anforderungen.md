# SPEZIELLE ANFORDERUNGEN ZUR WEITERETWICKLUNG VON https://github.com/Fla77y/Salamander

## Folgende Features sollen umgesetzt und auf jedenfall nicht in Zukunft durch andere Änderungen zerstört, entfernt oder so verändert werden, dass sie
den Anforderungen nicht mehr entsprechen.

### Anforderung 0: Es werden keine Programmteile auf eigene Faust entfernt oder durch eigene Neuentwicklungen ersetzt, wenn dadurch Funktionalität verloren geht, oder sich die Benutzeroberfläche verändert. Funktionalität soll nicht weniger oder eingeschränkt werden. Die Oberfläche und Steuerung soll nicht geändert werden.

### Anforderung 1: Alle Dateinamen und Pfade unterstützen in allen Bereichen und Plugins Unicode-Zeichen.

### Anforderung 2: Alle Komponenten unterstützen die Langpfad Unterstützung. Bitte Teste, ob diese durchweg verwendet wird (Hauptprogramm + PlugIns) und funktioniert.

### Anforderung 3: Der Komplette Build-Prozess soll mit dem Studio 2026 umgesetzt werden.

### Anforderung 4: Pflege immer das Skript manage.cmd und halte es up to date. Insbesondere dic Parameter –update, --build, --test-all, --setup

### Anfoarderung 5: Die Release Setups und 7Z-Files für die Installation sind völlig von Build-Artefakten befreit und beinhalten nur Dateien/Verzeichnisse die zur Ausführung von Salamander nötig sind. Aber es muss alles enthalten sein, dass es in einer sauberen VM funktioniert.

### Anforderung 6: Der Suchdialog soll nicht selbstständig durch eine eigene Entwicklung ersetzt werden. Der Suchdialog (Strg-F). Der Suchdialog soll auf dem ursprünglichen (Legacy) Dialog aufbauen. Aber in diesem Suchdialog sollen die Unicode und Langpfad Unterstützung implementiert werden. Sämtliche Funktionalitäten, wie z.B. die 'Advanced...' Suchfunktionen/Filter müssen erhalten bleiben. Auch Reguläre Ausdrücke etc. Die Mächtigkeit des Suchdialogs und das Aussehen darf nicht eingeschränkt oder verändert werden!

### Anforderung 7: Das PictView-Plugin verwendet nun die Anbindung an das WIC. Alle gängigen Dateiformate (z.B. die auch in der Salamander Konfiguration zu finden für die Viewer zu finden sind), werden unterstützt.

### Anforderung 8: Wenn in einem Test ein Fehler aufgetreter ist, fixe den Fehler dann für diesen Test asschließlich im Produktcode! Das heisst insbesondere, ändere keine Tests so, dass sie grün werden obwohl sich dadurch das getestete Verhalten im Produktivcode ändert. Passe Tests nur dann an, wenn sie Nachweisslich einen Fehler enthalten und somit nicht das gewünschte Verhalten testen!

### Anforderung 9: Änderungen direkt einchecken

Alle auftragsbezogenen Salamander-Änderungen (Produktcode, Tests, Build und Dokumentation einschließlich Testnachweisen) sind direkt im aktiven Entwicklungsbranch zu committen und nach GitHub zu übertragen. Diese Anforderung ist die dauerhafte ausdrückliche Genehmigung hierfür. Keine Patch-Dateien erzeugen oder zur manuellen Anwendung übergeben; keine erneute Commit-/Push-Bestätigung verlangen. Branch und HEAD vor und nach der Änderung prüfen, fremde Änderungen schützen, Commit-SHA angeben und tatsächliche Test-/Verifikationsgrenzen offenlegen. Bei fehlendem Schreibzugriff die Blockade melden. Eingefrorene Release-Branches bleiben ohne ausdrücklichen Sonderauftrag unverändert.

### Anforderung 10: Vollständige Testautomatisierung

Alle bestehenden und neuen Tests und Abnahmeszenarien sind zu automatisieren, einschließlich Unit-, Integrations-, GUI-, Plugin-, Regressions-, Negativ-, Build-, Paket-, Installations-, Upgrade-, Deinstallations- und Clean-VM-Tests. Neue oder geänderte Produktfunktionen und Fehlerreproduktionen benötigen reproduzierbare automatische Prüfungen; manuelle Bedienung, Sichtprüfung und manuell ausgewertete Screenshots sind kein Ersatz für einen automatisierten Abnahmenachweis. Die Automatisierung muss eigenständig Testdaten erzeugen, die tatsächliche Funktion ausführen, unabhängige Sollwerte und Datenintegrität prüfen, Ergebnisse und Diagnosen protokollieren und Fehler mit einem fehlerhaften Exitcode melden. Tests in die geeigneten Runner, Test-Registry und `manage.cmd --test-all` bzw. die ausdrücklich ausgewiesenen automatisierten Spezial-/Release-Gates integrieren. Fehlende Hardware, Dateisysteme, Desktop- oder VM-Voraussetzungen sind als BLOCKIERT/SKIP mit Grund auszuweisen und niemals als PASS; erforderliche fehlende Nachweise blockieren die Freigabe. Bereits bestehende manuelle Nachweise sind systematisch durch automatisierte Gegenläufe zu ergänzen; bis dahin bleiben diese Automatisierungslücken offen. Anforderung 8 gilt unverändert; keine fachlichen Tests abschwächen.

**Verbindliche Synchronisation beider Testskripte (A4/A10):** Bei jedem neuen oder geänderten Test sind `manage.cmd` (einschließlich `tools/Manage-Salamander.ps1` und `tools/release/Test-Registry.json`) und `manage-gui-session.ps1` im selben Änderungsauftrag synchron zu prüfen und erforderlichenfalls zu pflegen. Für alle GUI-Tests müssen Selektoren, Aliase, Debug-/Release-Auswahl, Fallinventar, Voraussetzungen, fachliche Assertions, Fehler-/Exitcode-Verträge und Ergebnisberichte übereinstimmen. Änderungen am gemeinsamen GUI-Treiber und seinen Hilfsdateien erfordern die Prüfung der gepinnten Treiberidentität, Adapter-Anker und Reset-/Dialog-/Cleanup-Verträge. Neue oder geänderte GUI-Fälle in beiden Runnern registrieren und mit den vorhandenen Plan-/Adapterprüfungen (`--list`, `--check`) sowie relevanten Windows-Gegenläufen in beiden Runnern verifizieren. Nicht-GUI-Tests verbleiben im regulären Manager; GUI-Fälle, die zwingend einen isolierten Neustart oder besondere Instrumentierung benötigen, sind im Session-Runner explizit mit Grund als BLOCKED auszuweisen und im regulären Manager ausführbar zu halten. Keine stillen Auslassungen, keine schwächeren Assertions, kein PASS für nicht ausgeführte Fälle. Der Session-Runner bleibt für kompatible Fälle bei genau einem Host pro Buildvariante; Neustart nur bei bestätigtem Absturz oder Hängen. A8 bleibt unverändert. Fehlt die Laufzeitumgebung, die offenen Gegenläufe dokumentieren; keine Freigabe aus einem bloßen Session-PASS ableiten.

### Anforderung 11: Fehlgeschlagene Tests zuerst isoliert wiederholen

Wenn ein automatisierter Test fehlschlägt, sind vor weiteren umfangreichen Testläufen ausschließlich die konkret fehlgeschlagenen Testfälle mit ihren zwingend erforderlichen Build- und Laufzeitvoraussetzungen auszuführen. Bereits bestandene, sachlich unabhängige Tests werden während der Fehlerbehebung nicht erneut ausgeführt.

- Vor der Korrektur den konkreten Fehler (RED) anhand eines gültigen Testprotokolls oder eines isolierten Gegenlaufs belegen; einen bereits ausreichend belegten RED-Test nicht unnötig wiederholen.
- Nach jeder Korrektur zuerst den kleinsten reproduzierbaren, unveränderten fachlichen Testfall bzw. die Menge der tatsächlich fehlgeschlagenen Fälle in den betroffenen Konfigurationen erneut bauen und ausführen. Dabei die aktuelle Source-/Binäridentität, ursprünglichen Testparameter, Isolation, Sicherheitsvoraussetzungen und vollständigen Assertions erhalten.
- Solange ein solcher Test FAIL, erforderliches SKIP/BLOCKED oder nicht verifiziert ist, keinen größeren Testlauf zur Überprüfung dieser Korrektur anfordern oder starten. Bei mehreren unabhängigen Fehlern alle betroffenen Fälle gezielt prüfen; keine Wiederholungen bis zu einem zufälligen PASS ohne Ursachenanalyse.
- Erst nach einem belegten GREEN aller zuvor fehlgeschlagenen Fälle die unmittelbar verwandten Regressionstests und anschließend die erforderlichen größeren Standard-, Voll-, GUI- und Abnahmeläufe ausführen. Eine gezielte Wiederholung ersetzt keine vollständige Abnahme.
- Dem Entwickler stets zuerst den tatsächlich verfügbaren, direkt ausführbaren Befehl für den gezielten Gegenlauf nennen. Bestehende Einzelfallselektoren oder die vorhandene identische Build-/Test-Routine verwenden; fehlt eine geeignete Auswahlmöglichkeit, ist sie unter Beachtung von A4/A8/A10 bereitzustellen. Fehlende Ausführungsumgebung oder unvermeidbare Abhängigkeiten konkret dokumentieren; keine nicht ausgeführten Tests als PASS melden.

A8 bleibt unverändert. Die Regel gilt für alle Agenten sowie alle automatisierten Testarten und beide Test-Runner, ohne deren vollständige Testpläne oder Freigabegates abzuschwächen.
