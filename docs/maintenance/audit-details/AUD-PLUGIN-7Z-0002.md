# Auditdetail – AUD-PLUGIN-7Z-0002

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-7z-0002); [Gruppenindex](PLUGIN-7Z.md#aud-plugin-7z-0002); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L187-L541), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/PLUGIN-7Z.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-plugin-7z-0002"></a>

## AUD-PLUGIN-7Z-0002 – Von der Engine gelieferter W-Name wird vor der Panelübergabe verengt

> Vollständige ursprüngliche Karte: [Zeilen 975–1192](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L975-L1192). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**05.12.2026 – Standardregression: 7-Zip-Quellvertrag GREEN / long_path_io RED (AUD-PLUGIN-7Z-0001/0002 / UP-02/03 / QA-01 / QA-03 / MGMT-03; A0/A3/A4/A8/A10). Nutzerprotokoll manage-20261205-030017-568-3ce64b.log: Fast-forward 7efcd9d9..b4eac062, sauberer tracked HEAD b4eac062daa5ffea877c8981770e59ccf71bf461, Remote identisch. Test-GuiDriver-Contract.ps1 einzeln und im Manager PASS einschließlich sechs negativer Quellfixtures; Testkorrektur nachgewiesen. --test mit 81 geplanten Fällen: erste 45 Testgruppen erfolgreich, Test 46 tools/tests/long_path_io.cpp kompiliert, Laufzeit FAIL open source and second-volume test directories (GetLastError=2), Exitcode 1, Gesamtzeit 91,175 s; 35 spätere Gruppen nicht erreicht, Owner-Helper-Managerintegration weiterhin nicht nachgewiesen. Quellbefund long_path_io.cpp: Fehler vor eigentlicher Cross-Volume-F6-Operation beim Öffnen von sourceDirectoryExtended oder otherDirectoryExtended; verwendete OPENSAL_CROSS_VOLUME_TEST_DIR nicht leer. Gemeinsame Fehlerausgabe nach Handle-Cleanup erlaubt keine sichere Zuordnung zum konkreten CreateFileW. Test-EnvironmentPreflight.ps1 importiert Prozess-/Benutzerwerte auch bei --test, validiert den nativen Zielpfad jedoch nur bei --test-all; stale gespeicherter Zielpfad ist plausible, noch nicht bestätigte Ursache. Nächster Schritt: bestehende Preflight-Funktionen in gleicher erhöhter Konsole laden, effektive Einstellung und TEMP-Volume ermitteln, Test-NativeVolumeDirectory prüfen; bei ungültigem Ziel nur nach expliziter Zustimmung neues GUID-Testverzeichnis auf ausdrücklich gewähltem geeigneten zweiten Volume mit Resolve-TestEnvironmentSetting/New-TestOwnedDirectory einrichten, validieren und speichern. Keine Datenträgerformatierung, keine Löschung. Danach vorhandene frisch vom Manager kompilierte long_path_io.exe direkt gegenlaufen lassen; falls weiter RED gezielte Handle-Diagnose, andernfalls --test wiederholen und Standard-Preflight-Lücke bearbeiten. Kein Produktfehler nachgewiesen, keine Test-/Produkt-/Runneränderung auf Verdacht. Kein eigener Windows-Lauf. Audit-SACL-Verlust ohne Privileg, Standardbenutzer-Owner-Fixtures und übrige Risiken bleiben offen. Nur Dokumentation, keine Gap-ID geschlossen, Release NO-GO.**

**05.12.2026 – Standardregression RED, 7-Zip-Quellvertrag nachweislich veraltet / Testkorrektur (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A3/A4/A8/A10). Nutzerprotokoll manage-20261205-025624-631-de67ba.log: sauberer tracked HEAD 7efcd9d9078063b7637c1e9e62b77a7beb17400d, Remote identisch, --test mit 81 geplanten Fällen; 24 vorherige Testgruppen erfolgreich, Abbruch Test 25 Test-GuiDriver-Contract.ps1 Zeile 1376, Exitcode 1, 31,202 s. PowerShell-Syntax 93 Skripte und Registry 136 Quellen PASS, Plan all=511/Release=298/Debug=298/Renamer=248 PASS; keine späteren Tests einschließlich neuer Owner-Helper-Managerintegration erreicht. Ursache: alter Regex verlangt unmittelbar if (archive->GetNumberOfItems(&itemCount) != S_OK || itemCount > INT_MAX), obwohl GetArchiveItemList inzwischen zusätzlich !archive und UINT64-Zeigerarraygröße > SIZE_MAX vor Allokation prüft. Quellprüfung bestätigt beide bisherigen Guards, OPER_CANCEL und spätere RAII-Allokation; beide Update-/Delete-Aufrufer brechen bei OPER_CANCEL ab. Nachgewiesener False Negative im Test, A8-Ausnahme: ausschließlich betroffenen Quellvertrag aktualisieren, ausdrücklich Nullprüfung, HRESULT, INT_MAX, SIZE_MAX, initialisierte Ausgaben, Fehlerabbruch vor erster Allokation prüfen; sechs negative Quellfixtures (je fehlender Guard, fehlender Abbruch, vorgezogene Allokation) müssen scheitern. Statischer Regex-Gegenlauf am unveränderten HEAD in JavaScript: alter Regex false, neuer true, sechs Negative tatsächlich verändert und abgewiesen. Kein eigener PowerShell-/MSVC-/Windows-Lauf; keine Aussage über dynamische Handler-Fehlerinjektion. Produktcode unverändert. Manager/Registry/GUI-Session-Runner geprüft; bestehender registrierter Nicht-GUI-Quellvertrag, keine Inventar-/GUI-Falländerung erforderlich. Nächster Schritt: git pull --ff-only; pwsh -NoProfile -File tools/release/tests/Test-GuiDriver-Contract.ps1; bei Exitcode 0 manage.cmd --test in bisheriger erhöhter Konsole; vollständigen Bericht auswerten. Vorherige Etappe 5i Helper/Registry GREEN, Audit-SACL-Verlust ohne Privileg, Standardbenutzer-Owner-Fixtures und weitere Risiken offen. Keine Gap-ID geschlossen, Release NO-GO.**

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5i: automatisierter Owner-/Group-Gegenlauf und Test-Registry GREEN / Manager-Gesamtlauf ausstehend (AUD-PLUG …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L195) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5i: isolierter Owner-/Group-Gegenlauf GREEN, Automatisierung ergänzt (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-0 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L197) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5i: unprivilegierter Gegenlauf 10 PASS / 1 BLOCKED (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-0 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L199) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5i: elf Wiederholungsregressionen GREEN, unprivilegierter Gegenlauf weiterhin offen (AUD-PLUGIN-7Z-0001/0002 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L201) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5i Audit-SACL: Produktbuild und zwölf native Regressionen GREEN / unprivilegierter Gegenlauf offen (AUD-PLUG …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L203) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5i Audit-SACL Funktionstest GREEN / Produktbuild und Regressionen ausstehend (AUD-PLUGIN-7Z-0001/0002 / UP-0 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L205) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5i Audit-SACL RED präzisiert / initiale Handle-Rechte (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGM …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L207) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5i nach erstem Produktfix weiterhin RED / gezielte Produktdiagnose (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L209) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5i Audit-SACL RED bestätigt / Produktfix (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A3/A …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L211) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5h GREEN / Etappe 5i Audit-SACL RED-Vorbereitung (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L213) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5h Label-Policy Funktionstest GREEN / Produktbuild und Regressionen ausstehend (AUD-PLUGIN-7Z-0001/0002 / UP …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L215) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5g GREEN / Etappe 5h Label-Policy-Grenzfall (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L217) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5g Label-Entfernung Funktionstest GREEN / Produktbuild und Regressionen ausstehend (AUD-PLUGIN-7Z-0001/0002 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L219) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5f GREEN / Etappe 5g Label-Entfernung Grenzfallprüfung (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MG …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L221) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5f Mandatory Integrity Label Funktionstest GREEN / Produktbuild und Regressionen ausstehend (AUD-PLUGIN-7Z-0 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L223) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5f Mandatory Integrity Label RED bestätigt / Produktfix (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / M …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L225) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5f Test-Compilerfehler / Testkorrektur gemäß A8 (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L227) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5e GREEN / Etappe 5f Mandatory Integrity Label RED-Vorbereitung (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / Q …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L229) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5e Owner/Group Funktionstest GREEN / Produktbuild und Regressionen ausstehend (AUD-PLUGIN-7Z-0001/0002 / UP- …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L231) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5e Owner/Group RED bestätigt / Produktfix (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A3/ …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L233) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5d GREEN / Etappe 5e Owner/Group RED-Vorbereitung (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L235) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5d DACL-Funktionstest GREEN / Produktbuild und Regressionen ausstehend (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L237) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5d DACL RED präzisiert / Produktfix Native API (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L239) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5d Produktbuild GREEN / DACL weiterhin RED (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A3 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L241) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5d DACL RED bestätigt / Produktfix (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A3/A8/A10) …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L243) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5c GREEN / Etappe 5d DACL-RED-Vorbereitung (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A3 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L245) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5c nativ GREEN / Produktbuild RED, memcpy-Makrokollision (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L247) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5c ADS RED bestätigt / Produktfix (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A3/A8/A10). …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L249) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5b GREEN / Etappe 5c ADS-RED-Vorbereitung (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A3/ …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L251) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 5a GREEN / Etappe 5b Basis-Metadaten (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A3/A8/A1 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L253) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 4b Produktbuild GREEN / Etappe 5a echte Rollback- und Prozessabbruchprüfungen (AUD-PLUGIN-7Z-0001/0002 / UP- …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L255) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 4b nativ GREEN / Produktbuild RED, C++17-Projektstandard (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L257) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 4a native Regression GREEN / Etappe 4b Recovery-Konfliktprüfung (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / Q …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L259) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 05.12.2026 – 7-Zip-Mutationspublikation Etappe 4a Regression RED / Rename-kompatibles Parentketten-Pinning (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L261) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip-Mutationspublikation Etappe 3 Produktbuild GREEN / Etappe 4a Parentketten-Pinning (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGM …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L263) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip-Mutationspublikation Etappe 3 nativ GREEN, Produktbuild-Nachweis offen (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03). Nutz …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L265) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip-Mutationspublikation Etappe 3 BUILD RED / Namenskonflikt korrigiert (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A3/A8 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L267) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip-Mutationspublikation Etappe 2 nativ GREEN / Etappe 3 Original-Handle und Recovery (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGM …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L269) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip-Mutationspublikation Etappe 1 nativ GREEN / Etappe 2 Staging-Handle (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03). Nutzerk …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L271) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip-Mutationspräflight nativ GREEN / Mutationspublikation Etappe 1 (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03). Nutzerkonsol …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L273) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip-Mutationspräflight: nativer Test BUILD RED (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03). Nutzertranskript zum Test aus b6 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L275) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 4e Session Debug + Release GREEN / Beginn 7-Zip-Mutationspräflight (AUD-PLUGIN-7Z-0001/0002 / UP-03 / QA-01 / QA-03 / MGMT-03) …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L277) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 4e Session Debug GREEN (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03). Nutzer-results.json, gui-session-20261204-22530 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L279) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 4e Session Debug RED (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03). results.json: SourceHead 86d945ea8edd6d1027e570d0 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L281) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 4e Hostbuild GREEN (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03). Nutzertranskript manage-20261204-224315-829-fdeba9. …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L283) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Fortsetzungsauftrag: keine Wiederholung bereits grüner Matrizen, Recovery-Etappe 4e im Host (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L285) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip F5 nach Testtreiberkorrektur regulär Debug und Release GREEN (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/A8/A10). …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L287) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip F5 RED / isolierter Release UnicodePath GREEN / Testtreiberkorrektur (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/ …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L289) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappen 4c/4f Debug und Release GREEN (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/A8/A10). Nutzertranskript 22 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L291) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappen 4c/4f Release GREEN (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/A8/A10). Nutzerkonsole: Fast-Forward 4 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L293) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 4e GREEN / 4f explizite GUI-Record-Archivierung (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/A8/A10). Nu …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L295) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 4d GREEN / 4e Schutz archivierter Recovery-Namen (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03; A0/A1/A2/A4/A8/A10). Nutzerkonso …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L297) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 4d: native nichtdestruktive Record-Auflösung (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03; A0/A1/A2/A4/A8/A10). Nutzerauftrag: …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L299) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 4b Langpfad GREEN / 4c explizite GUI-Aktion implementiert (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/A …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L301) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 4a native GREEN / 4b Langpfad-Gegenlauf vorbereitet (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03; A0/A1/A2/A4/A8/A10). Nutzerko …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L303) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 3c Debug GREEN, Etappe 4a native explizite Rückverschiebung (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L305) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 3c: vollständige Release-7-Zip-Sitzungsregression GREEN (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/A8/ …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L307) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 3c GUI GREEN im direkten Release-Einzeltest (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/A8/A10). Nutzer …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L309) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 3c GUI RED: tatsächlicher OK-Control-ID-Vertrag (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/A8/A10). Nu …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L311) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – Recovery-Etappe 3c GUI RED / Bereitschaftsprüfung des Testtreibers (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/A8/A10). …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L313) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip Recovery-Etappe 3c: GUI-Negativtest mit bestehendem Record (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01 / QA-03 / MGMT-03; A0/A1/A2/A4/A8/A10). A …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L315) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip Recovery-Etappe 3b GREEN im Einzeltestumfang (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01; A0/A1/A2/A8/A10). Nutzer-Buildtranskript auf sauberem …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L317) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip Recovery-Etappe 3b: read-only Zustandsdiagnose beim erneuten Entpacken (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01; A0/A1/A2/A8/A10). Ausgangs-H …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L319) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip Recovery-Etappe 3a GREEN (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01; A0/A1/A2/A8/A10). Nutzerkonsole auf sauberem Source-HEAD 785594abba2b9f5cb …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L321) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip Recovery-Etappe 3a: persistente Originalzuordnung (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01; A0/A1/A2/A8/A10). Ausgangs-HEAD 0471fa33fa158847c …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L323) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip Recovery-Etappen 1 und 2 GREEN (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01; A0/A1/A2/A8/A10). Nutzerkonsole auf sauberem Source-HEAD 982cf9067cc …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L325) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip Recovery-Etappen 1 GREEN / 2 implementiert (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01; A0/A1/A2/A8/A10). Nutzer-Buildlog manage-20261204-195315 …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L327) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 04.12.2026 – 7-Zip-Entwicklung priorisiert; Recovery-Etappe 1 (AUD-PLUGIN-7Z-0002 / UP-03 / QA-01; A0/A1/A2/A8/A10). Nutzerentscheidung: zuerst alle 7-Zip- …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L329) — vollständigen Wortlaut bei Bezug lesen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1521](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1521).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1517](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1517).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1513](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1513).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1509](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1509).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1505](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1505).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1501](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1501).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1497](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1497).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1493](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1493).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1489](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1489).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1417](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1417).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1413](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1413).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1401](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1401).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1397](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1397).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1393](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1393).

**02.12.2026 – J-20261202-34.** Der vorbereitete manuelle Gegenlauf zeigt den Disk-F5-Dialog aus `TryUnicodeSingleFileTransfer`, nicht den Archivpfad. Laufzeitnachweis des 7-Zip-Überschreibfalls weiterhin offen; Details im Journal. Bestehende Zieldatei blieb in der Disk-Fixture unverändert. Kein Eingriff in Produkt oder Tests.

- [Historischer Eintrag: 02.12.2026 – J-20261202-32/-33. 7-Zip-Hostmatrix auf Produktstand 95d9e6c1 nach Delta-Build Debug und Release je 6/6 PASS, inklusive UnicodeDirectory. Näch …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L361) — vollständigen Wortlaut bei Bezug lesen.

- [Historischer Eintrag: 02.12.2026 – J-20261202-30. Der F5-W-Pfad übernimmt Verzeichnisauswahlen. Er prüft die erneute Archivliste unter einer Lesesperre, erzeugt neue Verzeichnis …](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L363) — vollständigen Wortlaut bei Bezug lesen.

> Historischer identischer Nachweis: [Originaljournal, Zeile 1203](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1203).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1199](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1199).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1195](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1195).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1191](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1191).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1187](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1187).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1183](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1183).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1179](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1179).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1175](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1175).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1171](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1171).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1167](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1167).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1163](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1163).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1159](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1159).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1155](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1155).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1151](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1151).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1147](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1147).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1143](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1143).

> Historischer identischer Nachweis: [Originaljournal, Zeile 1139](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Entwicklungsjournal.md?plain=1#L1139).

**CONFIRMED_STATIC · BLOCKED · P1 · hohes Identitätsrisiko · ADVANCED · A1/A2 · UP-02, UP-03.** Schätzung 2–5 Tage für den Lese-/Listingpfad. Gemeinsame Vorleistung wie bei ZIP und 7z-Charakterisierung aus AUD-TEST-PLUGIN-0001. Die lokale HRESULT-Korrektur aus AUD-PLUGIN-7Z-0001 kann unabhängig vorausgehen.

1. **Nachweis.** `C7zClient::AddFileDir` fordert `kpidPath` an und bildet sofort `GetAnsiString(propVariant.bstrVal)`. Dieser Wert wird im schmalen String in Pfad und Blatt zerlegt und nach `fd.Name` dupliziert. Der ursprüngliche Eintragsindex bleibt in `CItemData::Idx`. Fehlender Pfad bei einem Einzelstrom benutzt den Container-Basisnamen ohne letzte Erweiterung. Unterschiede in der ursprünglichen W-Schreibweise sind nach der Umwandlung abhängig von der Systemcodepage nicht mehr darstellbar. [7zclient.cpp 163–272](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/plugins/7zip/7zclient.cpp#L204)
2. **Umsetzung.** Vor Wiederverwendung von `propVariant` sowohl HRESULT als auch Typ von `kpidPath` prüfen. Bei einem gültigen BSTR dessen Inhalt unter Berücksichtigung der BSTR-Länge in einen eigenen W-String kopieren. Nicht repräsentierbare Komponenten getrennt vom lediglich fehlenden Pfad behandeln. Einzelstrom-Fallback für formateigenen fehlenden Namen erhalten und vom exakten Container-W-Pfad ableiten. Eintragsindex zusammen mit W-Pfad an den vereinbarten Archiv-Listingvertrag geben. Eigentum der PluginData und Fehlerfreigabe bei gescheiterter Übergabe wie bisher behandeln. Weder die interne Codec-Kodierung ändern noch die schmale SDK-VTable erweitern.
3. **Test und Rücknahme.** Eigenes Zwei-Eintragsarchiv mit verschiedenen CJK-Namen und unterschiedlichen Nutzbytes am Host öffnen. Assert auf Namen, IDs und ausgewählte Extraktion. Langpfad-Container, leerer Container, Einzelstrom ohne kpidPath und wirklicher Property-Fehler sind getrennte Fälle. Erwartetes RED auf CP1252 ist eine Differenz zur ursprünglichen UTF-16-Sequenz. Native Tests in Registry/Runner aufnehmen und danach neue 7z-Gruppe jeweils mit `--debug` und `--release` ausführen. Coverageschluss nur für geprüfte Operation und gebaute Architektur. Als lokaler Pluginadapter rücknehmbar. Aktualisieren, Löschen und Editieren erfordern weitere Prüfungen ihrer eigenen Callback-Pfade.

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L405; kanonische ID-Anker im Gruppenindex. -->

### Historische Fundstellen und Nachweise (bei Bedarf gezielt lesen)

Das vollständige historische Register ist im Original mit allen Linktexten und Zieladressen erhalten. [Fundstellenliste AUD-PLUGIN-7Z-0002](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L407-L541). Einschlägige Befunde bei Bedarf anhand der unten verlinkten Bereiche gezielt laden; nachfolgende nicht als Linklisten verfasste Aktualisierungen bleiben hier erhalten.

- [132 historische Fundstelle(n), Originalzeilen 409–540](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-7Z.md?plain=1#L409-L540).
