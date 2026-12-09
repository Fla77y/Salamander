# Unicode and long-path implementation strategy

> Historical strategy and execution record from 17–18 November 2026, not an active worktree description. [Byte-identical original](archiv/2026-12-09-ea52c776/Unicode-LongPath-Implementation.md); current status and exact next step: [handoff](Arbeitsstand-und-Uebergabe.md), [gap tracker](Testluecken-und-Abnahmeplan-5.2.md), [audit index](Code-Audit-und-Massnahmenkatalog-5.2.md). Use only the affected ID cards; validate against current HEAD. No product/test/build change or new runtime evidence.

## Scope and baseline

[Original scope and historical baseline](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L3-L17); its former worktree and authorization statements are historical only. A0–A12 and the current repository instructions govern present work.

## Architecture and order

1. **P1, identity and safety:** owned UTF-16 paths, checked dynamic module names,
   exact conversions at legacy boundaries; retain `CFileData` and virtual SDK ABI.
   Fix confirmed buffer defects before extending destructive operations.
2. **P2, core operations:** carry W identities into the existing asynchronous
   worker, retaining progress, cancellation, overwrite/retry and metadata policy.
   Do not remove the current synchronous-transfer size guard in isolation.
3. **P3, legacy Find:** convert existing root/options/worker/result/action chains
   together in tested slices. Preserve `IDD_FIND`, Advanced, masks, regex, grep,
   history/refinement/duplicates and keyboard behavior; no replacement UI.
4. **P4, plugins/archives:** negotiate compatible W services and identities.
   An ANSI archive name is not a filesystem identity. Extraction needs W target
   paths, collision handling, traversal confinement and existing overwrite UI.
5. **P5, integration:** x86/x64 Debug/Release, host GUI/plugin acceptance and clean
   Windows 11 VM qualification. Source checks and native helpers prove only their
   stated contracts. Mark unavailable checks explicitly.

## Migration matrix (17 November 2026)

[Historical migration matrix / execution detail in original](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L36-L66). Read this exact section when investigating its earlier contract or test result; do not adopt obsolete status or next steps as current.

## Execution record

[Historical migration matrix / execution detail in original](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L67-L68). Read this exact section when investigating its earlier contract or test result; do not adopt obsolete status or next steps as current.

### Implemented P1 correction

[Historical migration matrix / execution detail in original](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L69-L95). Read this exact section when investigating its earlier contract or test result; do not adopt obsolete status or next steps as current.

### RED and GREEN evidence

[Historical migration matrix / execution detail in original](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L96-L121). Read this exact section when investigating its earlier contract or test result; do not adopt obsolete status or next steps as current.

### Executed builds and checks

[Historical migration matrix / execution detail in original](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L122-L171). Read this exact section when investigating its earlier contract or test result; do not adopt obsolete status or next steps as current.

### Initial desktop dependency and next steps

[Historical migration matrix / execution detail in original](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L172-L205). Read this exact section when investigating its earlier contract or test result; do not adopt obsolete status or next steps as current.

### Requirements and honest completion state

[Historical migration matrix / execution detail in original](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L206-L222). Read this exact section when investigating its earlier contract or test result; do not adopt obsolete status or next steps as current.

### Follow-up: local GUI startup correction, 17 November 2026

[Historical migration matrix / execution detail in original](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L223-L288). Read this exact section when investigating its earlier contract or test result; do not adopt obsolete status or next steps as current.

### Follow-up: TEMP-independent MAX_PATH transition fixture

[Historical migration matrix / execution detail in original](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L289-L335). Read this exact section when investigating its earlier contract or test result; do not adopt obsolete status or next steps as current.

### Follow-up: background Unicode single-file copy, 18 November 2026

[Historical migration matrix / execution detail in original](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L336-L438). Read this exact section when investigating its earlier contract or test result; do not adopt obsolete status or next steps as current.

### Management integration and requested branch handoff

[Historical migration matrix / execution detail in original](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L439-L464). Read this exact section when investigating its earlier contract or test result; do not adopt obsolete status or next steps as current.

### Follow-up: Debug x86 startup and F2 driver safety (18 November 2026)

[Historical migration matrix / execution detail in original](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L465-L520). Read this exact section when investigating its earlier contract or test result; do not adopt obsolete status or next steps as current.

### SalMon retirement and WER migration (18 November 2026)

[Historical migration matrix / execution detail in original](https://github.com/Fla77y/Salamander/blob/ea52c776849d7b0ebe77faa4578ee34873badfc2/docs/maintenance/Unicode-LongPath-Implementation.md?plain=1#L521-L542). Read this exact section when investigating its earlier contract or test result; do not adopt obsolete status or next steps as current.

Current specialist references: [Find migration](Legacy-Find-UTF16-Migration.md), [UP cards](abnahme-details/UP.md), [Worker audit cards](audit-details/WORKER.md), [plugin inventory](Plugin-Inventar-und-Testmatrix-5.2.md), [WER local crash dumps](WER-Local-Crash-Dumps.md).
