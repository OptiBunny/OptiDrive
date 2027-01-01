# OptiDrive security model

The game and launcher run locally with the player’s permissions. They read game files and settings and write scores, configuration and optional captures. Protect the player’s files, privacy and ability to continue a saved game.

## Reading files and options

Treat game files, settings and paths as input to check. A familiar filename, the working directory or a launcher check alone cannot establish that the contents are safe.

| Input | Risk | What to check |
| --- | --- | --- |
| DOS executable, archives, Amiga disk and compressed graphics | Incomplete or inconsistent data can cause invalid reads, writes or excessive allocations. | Validate sizes, offsets, counts and decoded lengths before use. Stop cleanly on malformed data. |
| Launcher settings, paths, command line and diagnostic variables | A path may select an unintended file or split into extra arguments. | Pass arguments individually. Preserve spaces and Unicode. Check option ranges before indexing and keep diagnostics opt-in. |

## Writing files

A failed write can corrupt a score table or configuration file. A capture can expose personal information. Write only to the intended destination, handle errors and preserve existing data. Verify changes with disposable files and use synthetic inputs for automated checks.

## Building and distributing

Use trusted sources for dependencies and runtime libraries. Check their versions, then inspect the complete package inventory and notices for unexpected code, private material or original game data. External publication requires separate approval.

The optional Windows CRT build combines hash-checked presets and shader sources with OptiDrive’s built-in signal stages. All presets must have colour lookup disabled. Reject unexpected texture bindings. Keep the third-party inputs outside the checkout. Use trusted build tools and treat an input mismatch as a failed build. Launcher settings and command-line arguments can select only built-in presets. They must never supply shader code, library names or texture paths.

Follow the [private reporting guidance](SECURITY.md) for sensitive findings.
