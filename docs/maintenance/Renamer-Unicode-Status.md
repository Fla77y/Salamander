# Renamer: Unicode- und Langpfadumbau

Stand: 28.11.2026. Ausgangs-HEAD `15cbbbf1` auf `bugfix/v5.2`, nach autorisiertem Fetch und Fast-Forward; Arbeitsbaum zuvor sauber.

Auftrag: aktuellen GitHub-Stand prüfen und Renamer gemäß A0/A1/A2/A8 durchgängig auf Unicode und lange Pfade umstellen. Originaldialog, Regelgrammatik, Auswahlidentität, Vorschau, Kollisionsbehandlung und Undo erhalten; SDK-103-ABI unverändert.

## Arbeitsschritte

- Erledigt: Anforderungen, AGENTS, Übergabe, Abnahmeplan, Journal und Renamer-Auditkarten mit aktuellem Quellstand abgeglichen. Letzte historische Hostbaseline: 114/120 je Variante, sechs Unicode-/Langpfadfälle offen; kein aktueller PASS daraus abgeleitet.
- Implementiert, noch nicht freigegeben: UTF-16-Identität im Quellmodell, W-Regelengine, zweite Instanziierung derselben Regex-Implementierung, W-Script/Undo, W-Rekursion/-Masken/-Vorschau, versionierte UTF-16-Regeln und Historien sowie kompatibler Menüvertrag V2 mit ursprünglichen W-Pfaddialogen und Hostsortierung. Menüexport und ANSI-Schutzguard bleiben bis zur Prüfung deaktiviert.
- In Arbeit: gespeicherte CR/LF-Zeilen statt interner Edit-Zeilen verwenden; das native Edit hält 32767 Einheiten, meldet aber 32 interne Zeilen. Zwei neue Grenztests sind hierfür fachlich RED (nicht auf PASS abgeschwächt).
- Offen: Builds x64/x86, native und Hostregressionen, Negativfälle, Audit-/Gap-/Journalfortschreibung und abschließendes Diffreview.

## Nachweise und Grenzen

Arbeitsbaum auf Basis `15cbbbf1`, uncommittet: native Legacy-Verträge Debug/Release zunächst je 21229 PASS; neue Identitäts-/Zyklusverträge RED 38/2, nach synchronem Namenstausch GREEN 40/0 (gesamt Debug 21269/0). Gelinkte W-Regeln/Regex und isolierte W-Langpfad-Rename/Kollision/inverser Rename 57/0 PASS. Erweiterung mit Manual-Edit-/Persistenzprüfungen zuletzt 73/2 RED, ausschließlich die zwei langen Edit-Zeilen betroffen. Fehlender Common-Control-Header und Host-Trace-Anbindung waren zuvor Testaufbaufehler, kein fachlicher RED.

Debug-x64-Renamer mit SLG sowie isolierter Debug-x64-Host mit VS2026/v143 gebaut. Erster Buildversuch scheiterte im FileTracker; prozesslokale existierende TEMP-Wurzel im Buildbereich behebt dies ohne Systemänderung. Erster vorhandener Prefix-Hostlauf mit GUID-Konfiguration vor Fachprüfung am Input-Idle-Gate blockiert; keine Hostabnahme daraus. Laufzeitressourcen werden geprüft. Schutz der echten Konfiguration und Clipboard-Restore im vorhandenen Treiber erhalten.

Automatische Prüfung lehnte den ersten Generator ab; Nutzer hat automatisierte Portierung mit Review/Tests danach ausdrücklich freigegeben. Das temporäre Generierungsskript ist entfernt. Prüfung lehnt beide Unicode-Combo-Wrapper-Varianten ab; separate Nutzerfrage zur gezielten WinLibLT-Erweiterung ist offen. Keine abgelehnte Wrapper-Änderung angewendet. Bestätigte Dateiüberschreibung behält ihren bestehenden Freigabevertrag; nach Quell-/Testnachweis wurde die risikoärmere atomare Ersetzung regulärer Dateien akzeptiert. Keine Commits oder Veröffentlichungen autorisiert. Release NO-GO bleibt bestehen. AUD-PLUGIN-REN-0002/0004/0006 erfordern weiterhin eigene Fehler- und Mehrvolumennachweise; keine Karte geschlossen.
