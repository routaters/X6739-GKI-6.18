# Security Policy

## Supported Versions

Only the current integration branch for the Infinix GT 10 Pro (`X6739`) GKI 6.18 rebase receives fixes:

| Branch | Supported |
| --- | --- |
| `main` | Yes (verified baseline) |
| `debug/gki-618` | Yes (active CI debugging) |
| Archived snapshots (`archive/`) | No |

## Reporting a Vulnerability

Please do not open a public issue for security bugs, privilege-escalation flaws, or leaked device/signing keys.

1. Use **Private vulnerability reporting** under the repository's **Security and quality** tab.
2. Include the affected file path or commit SHA, subsystem (`compat`, `dts`, `mediatek`, or `port_618`), and steps or logs to reproduce the issue.
3. Avoid attaching full raw partition dumps (`boot.img`, `vendor_boot.img`, or `nvram`/`persist` data) containing device-specific identifiers.
