# OptiDrive security model

OptiDrive runs locally with the player’s account permissions. The game and optional launcher need access to selected data, settings and scores. Protect the player’s files, privacy and ability to continue a saved game.

## Boundaries

| Input or operation | What can go wrong | What to check |
| --- | --- | --- |
| DOS executable, archives, Amiga disk and compressed graphics | Truncated or inconsistent data can cause invalid reads, writes or excessive allocations. | Check file sizes, offsets, counts and decoded lengths before using them. Stop cleanly on malformed data. |
| Launcher settings, paths, command line and diagnostic environment variables | A path may select an unintended file or split into extra arguments. | Pass arguments individually, preserve spaces and Unicode, and check option ranges before indexing. Keep diagnostics opt-in. |
| Score, configuration and capture output | A failed write can corrupt an existing file or expose personal information. | Limit writes to intended destinations, handle errors and preserve existing data. Verify changes with disposable files. |
| Build dependencies, runtime libraries and packages | A package can ship unexpected code or include private or original data. | Use trusted sources, verify the intended versions and inspect the complete file list and notices before distribution. |

Use synthetic fixtures for automated checks. Never rely on the current working directory, a familiar filename or the launcher alone to establish that an input is safe. Treat external publishing as a separate operation requiring explicit approval.
