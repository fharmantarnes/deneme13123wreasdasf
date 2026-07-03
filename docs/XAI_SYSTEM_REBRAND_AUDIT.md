# XAI-System identity audit

The only public product identity is `XAI-System`.

The release audit checks:

- approved repository roots and release naming;
- source, docs, configs, plugins, tests, and release tools;
- runtime module/plugin paths and practical binary strings;
- one public `xai` owner and one `xai-system` owner;
- hardcoded secret patterns;
- archive entries and extracted runtime layout;
- operator cleanup text isolation from runtime paths.

Build-only ABI directory identifiers remain internal to Core and do not appear
in package paths, public commands, release names, or runtime identity.

Release acceptance requires zero forbidden public identity findings, zero
unexpected runtime binaries/plugins, zero unscoped plugin roots, and zero
hardcoded API secrets. The authoritative result is produced by
`tools/audit-xai-system.ps1`; the latest gate result is recorded in
`FINAL_REPORT.md`.
