# Auditdetail – AUD-WORKER-0002

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-worker-0002); [Gruppenindex](WORKER.md#aud-worker-0002); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L138-L188), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/WORKER.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-worker-0002"></a>

## AUD-WORKER-0002 – Permanentes rekursives Unicode-Löschen umgeht Originalfortschritt

> Vollständige ursprüngliche Karte: [Zeilen 1458–1493](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L1458-L1493). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**P1 · CONFIRMED_RUNTIME · IMPLEMENTED_UNVERIFIED · ADVANCED · A0/A1/A2 · UP-07, QA-03.**

> Historischer identischer Nachweis: [Originaljournal, Zeile 1045](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1045).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1047](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1047).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1051](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1051).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1055](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1055).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1063](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1063).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1067](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1067).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1071](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1071).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1405](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1405).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1409](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1409).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1663](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1663).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1665](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1665).

**04.12.2026 – GUI-Session Release-Gesamtlauf RED beim ersten Baseline-Fall (MGMT-03 / QA-03; A4/A8/A10). Nutzerkonsole gui-session-20261204-190150-8c6d6b1e: 186 Planplätze, 0 PASS / 1 FAIL / 185 BLOCKED (19 planmäßig, 166 Folgeblockaden), ein Initial-Start PID 28516, Gesamtlaufzeit 4,590 s. Der Host antwortet; Vordergrund und erwartetes Haupt-HWND identisch, enabled, nicht hung, kein Dialog; exakter rechter Panelpfad erfolgreich gelesen. Fokus vor und nach WM_ACTIVATE auf identischem Edit-HWND (eigener PID). Initialer Set-SessionPanels und Cleanup scheitern an Restore-FilePanelFocus vor fachlicher Testaktion. Kein Neustart eines responsiven Hosts, keine unsicheren Tastatur-/Dateioperationsbefehle. Remote-HEAD bei Analyse 252bc41d731248689095f66b69c523c6bde9ede5; Treiberblob 823c9542277612ba3da4548c1c11197c82cc3d00. Lokaler Test-HEAD/Binärhash nicht separat belegt; JSON und Screenshot noch nicht eingelesen. Quellbefund: Restore-FilePanelFocus sendet einmal WM_ACTIVATE/WA_ACTIVE, liest den Pfad und verlangt IDC_FILES-Fokus; src/mainwnd3.cpp WM_ACTIVATE fokussiert bei EditMode absichtlich EditWindow statt GetActivePanel. Ob EditMode aktiv war bzw. welcher Edit-Control den Fokus hatte, ist noch offen; kein Beweis eines Produktfehlers und keine spekulative Teständerung. Nächster Schritt: vorhandenen Screenshot OpenSal-GuiLong-ae2a9751fe194ddc94f09299f2d4b19f-gui-failure.png und results.json sichern, regulär .\manage.cmd --test-gui-baseline --release, anschließend .\manage-gui-session.ps1 --test-gui-baseline --release ohne Desktop-Eingriff. Erst nach Ursachenbeleg korrigieren; kein Rebuild, kein eigener Windows-Lauf, keine Gap-ID geschlossen.**

**04.12.2026 – GUI-Baseline-Fokusfehler in beiden Runnern reproduziert, gezielte Teststeuerungskorrektur (MGMT-03 / QA-03; A4/A8/A10). Nutzerkonsole SHA-256 eb95daa325fcc0efbe03c62e86e7c4ee015a9b7a194abcffaa898ef6584ac9da, Fast-Forward 252bc41d..e63a48b8, regulärer Manager bestätigt sauber getrackten HEAD e63a48b8414431bfe1a938158cf02cf00cbe23fd. Release-Baseline regulär 0 PASS / 1 FAIL, Exit 1, 3,055 s, Log manage-20261204-190710-783-a1b0c2.log; Session 0 PASS / 1 FAIL / 0 BLOCKED, ein Start PID 25420, 2,634 s, gui-session-20261204-190714-f516f06a/results.json. In beiden Fällen exakter Panelpfad, responsives und aktives Hauptfenster, kein Dialog; FocusClass=Edit vor/nach WM_ACTIVATE. Screenshot des vorherigen Gesamtlaufs zeigt Eingabecursor in der unteren Kommandozeile, beide neutralen Panels, keine modale Meldung. Quellnachweis src/mainwnd3.cpp WM_ACTIVATE erhält EditMode absichtlich; src/mainwnd4.cpp ShowCommandLine erzeugt IDC_EDITWINDOW=955; src/editwnd.cpp CEditWindow::Create erzeugt ComboBox mit internem Edit, CEditLine::WindowProc behandelt VK_ESCAPE bei geschlossener Historie durch Leeren und FocusPanel(GetActivePanel()). Die Aktivierungs-only-Annahme im gemeinsamen Treiber ist damit unzutreffend, kein belegter Produktfehler. Fix 6ad81c837f4e486577a1c57f6dfb3647ea5fbd97: nach bisheriger einmaliger WM_ACTIVATE-Wiederherstellung nur bei weiter fehlendem IDC_FILES-Fokus und ohne Dialog einmal synchrones WM_KEYDOWN/VK_ESCAPE an das exakte fokussierte Edit-Kind der verifizierten ComboBox 955 (gleicher PID/GUI-Thread, Hauptfenster aktiv, sichtbar, enabled, nicht hung, kein Menü/Capture, geschlossene Historie, WM_GETTEXTLENGTH=0, erneute Identitätsprüfung und keine Modifier). Keine globale Tastatureingabe, kein WM_CHAR, keine Wiederholung nach Timeout, nichtleere/unbekannte Eingaben werden nicht verworfen. Unveränderte IDC_FILES-, exakte Pfad- und Dialogassertions, zusätzliche abschließende Vordergrundprüfung. Session-Pin in 7a4d09f800bd3238e15309c6a7346d86d04e7841 auf Treiberblob 5f151eb2037346677e7c19137e25948ef3a47f5e synchronisiert, Test-GuiDriver-Contract in 6cb4cefa629c9b1f183b6681d52962dcefef31cc um additive Schutzprüfungen ergänzt, bestehende fachliche Assertions nicht abgeschwächt. Registry und regulärer Manager nutzen unverändert den gemeinsamen Treiber und bereits registrierten Contract. Statische JavaScript-Nachprüfung aller sechs wörtlichen Adapteranker, Pin und neuer Regex-Guards erfolgreich; PowerShell/C#-/Windows-Lauf hier nicht verfügbar, Contract und tatsächliche GUI-Wiederherstellung noch nicht ausgeführt. Kein Produktcode/Rebuild. Nächster Schritt: git pull --ff-only origin bugfix/v5.2; pwsh -NoProfile -File .\tools\release\tests\Test-GuiDriver-Contract.ps1; .\manage-gui-session.ps1 --check; .\manage.cmd --test-gui-baseline --release; .\manage-gui-session.ps1 --test-gui-baseline --release. Bei GREEN entsprechende Debug-Gegenläufe, danach Release-Gesamtlauf Ziel 167 PASS/0 FAIL/19 erwartete BLOCKED/ein Start. JSON/Binärhash nicht unabhängig verifiziert; keine Gap-ID geschlossen, Release NO-GO.**

- [Historischer Eintrag: 04.12.2026 – GUI-Baseline-Fokuskorrektur Release in beiden Runnern GREEN (MGMT-03 / QA-03; A4/A8/A10). Nutzerkonsole Fast-Forward e63a48b8..aefb4042; regul …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L170) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Debug-Baseline in beiden Runnern und Release-Session-Gesamtregression GREEN (MGMT-03 / QA-03 / UP-03 / AUD-TEST-PLUGIN-0001; A4/A8/A10). Nutze …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L172) — vollständigen Wortlaut bei Bezug lesen.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L174; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-WORKER-0002](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L176-L188). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [6 historische Fundstelle(n), Originalzeilen 178–183](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L178-L183).

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/WORKER.md?plain=1#L187; kanonische ID-Anker im Gruppenindex. -->
