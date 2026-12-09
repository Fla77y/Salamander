# Auditdetail – AUD-PLUGIN-PICTVIEW-0001

> Führender Status: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-pictview-0001); [Gruppenindex](PLUGIN-PICTVIEW.md#aud-plugin-pictview-0001); [Originalsektion](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L107-L120), [byteidentisches Archiv](../archiv/2026-12-09-ea52c776/audit-details/PLUGIN-PICTVIEW.md). Vor Bearbeitung relevante verlinkte historische Befunde/Restrisiken vollständig lesen und mit HEAD sowie jüngeren Nachweisen abgleichen. Historische Texte und Status nicht als aktuellen Testbeleg interpretieren.

<a id="aud-plugin-pictview-0001"></a>

## AUD-PLUGIN-PICTVIEW-0001 – Optionaler W-Export und Kopie des Pfads im Viewerthread

### Arbeitsstand und Restrisiko (09.12.2026)

- **Belegt / implementiert:** d0d8399b W-Export/Thread mit eigener WideName-Kopie integriert, cc0b8abf Unicode-F3 Debug/Release PASS. Ursprünglicher Neuimplementierungsauftrag SUPERSEDED. [Maßgeblicher Beleg](https://github.com/Fla77y/Salamander/blob/5bd95fa85b9c4891dfa3c316482a379ba3c6cf8e/docs/maintenance/audit-details/AUD-PLUGIN-PICTVIEW-0001.md?plain=1#L14).
- **Offen / nächster fachlicher Schritt:** Nicht erneut implementieren; x86-Host/SPL, alter/neuer Host, Cache-Lock-Besitz und einmalige Freigabe separat nachweisen. [Abnahmevertrag WIC-07](../abnahme-details/WIC-07.md#wic-07).
- Führender Rang/Zustand: [Auditindex](../Code-Audit-und-Massnahmenkatalog-5.2.md#aud-plugin-pictview-0001); keine Statusaufwertung. Historische Befund-/Aufwandstexte unten beschreiben ihren jeweiligen Quellstand, nicht zwingend einen heutigen Defekt. Vor Produktarbeit HEAD und jüngere Belege abgleichen; projektweite Reihenfolge gemäß [Übergabe](../Arbeitsstand-und-Uebergabe.md).

> Vollständige ursprüngliche Karte: [Zeilen 718–725](https://github.com/Fla77y/Salamander/blob/af4d0e1f0fabd4c2a6438e861c8f4d1a41941a7d/docs/maintenance/Code-Audit-und-Massnahmenkatalog-5.2.md?plain=1#L718-L725). Historische Zustände/Verifikationsgrenzen mit den jüngeren Fundstellen und HEAD abgleichen.

**P1 · ursprüngliche REQUIREMENT_GAP · SUPERSEDED · ADVANCED · A0/A1/A2/A7 · UP-02, WIC-07.** Der auf `20aeee71` formulierte Neuimplementierungsauftrag wurde durch die inzwischen integrierten Änderungen abgelöst. Geschätzter verbleibender Implementierungsaufwand für denselben Einstieg null. Offene x86-Laufzeit- und weitere Funktionsnachweise sind gesondert zu erheben.

1. `d0d8399b` führte den produktiven W-Export und Threadpfad ein. Die Moduldefinition nennt den exakten Exportnamen. Die Query prüft Ziel, Version und Kapazität und schreibt genau die V1-Tabelle. `StartPictViewViewer` errichtet einen Thread mit eigener `WideName`-Kopie. Der Thread ruft `RunNativeViewerW` und dann die gemeinsame WIC-Funktion auf. Der alte Einstieg ruft weiterhin den ANSI-Adapter auf. [Query](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/plugins/pictview/pictview.cpp#L1739) · [Threadbesitz](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/plugins/pictview/pictview.cpp#L1440) · [Adapter](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/plugins/pictview/WicNativeViewer.cpp#L542) · [Export](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/src/plugins/pictview/pictview.def#L5)
2. Der protokollierte Build auf `6c043a6b` enthielt die drei Exporte beider x64-SPLs. Der anschließende Debug-GUI-Test erreichte das WIC-Fenster, schlug aber beim leeren Fenstertitel fehl. Nach Korrektur der WM_NCCREATE-Behandlung auf `cc0b8abfc299e1d34ad0170d0412649da94940d4` meldeten `--test-plugin-pictview-unicode --debug` und `--release` jeweils PASS für den 399 Einheiten langen Dateipfad und Öffnen/Schließen. Logs `manage-20261124-235836-543-66a6f2.log` und `manage-20261124-235854-043-df6d0b.log`. Dieser Nachweis stammt aus dem Übergabeprotokoll, ein erneuter GUI-Lauf auf Audit-HEAD steht aus. [Beleg](https://github.com/Fla77y/Salamander/blob/8c136b618abe727e92243bd215941afb40bbdbb2/docs/maintenance/Arbeitsstand-und-Uebergabe.md#L122)
3. Für weitere Binärabnahme die echte x86-SPL mit x86-Host laden, altes Plugin/neuen Host sowie neues Plugin/alten Host prüfen, bei einer angeforderten Cache-Sperre Besitz und einmalige Freigabe verifizieren. Das bestehende WIC-/SDK-Verhalten ist die Referenz. Dokumentation, Abnahmeplan und Übergabe bei jedem neuen Nachweis gemeinsam pflegen.

---

<!-- Originalanker: https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/audit-details/PLUGIN-PICTVIEW.md?plain=1#L119; kanonische ID-Anker im Gruppenindex. -->
